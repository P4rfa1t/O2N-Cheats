# O2NX-Cheats Architecture & Implementation

English | [简体中文](ARCHITECTURE.zh-CN.md)

This document explains how **O2NX-Cheats** provides both offline `patches.ini` cheat management and **zero-polling, in-game live toggling** for Switch 2 titles running under **Ounce2NX** on Switch 1.

---

## 1. Why Standard Atmosphère Cheats Do Not Work Under Ounce2NX

Traditional Switch cheat overlays (EdiZon, Breeze, `dmnt:cht` `.txt` scripts) fail on Ounce2NX titles for two reasons:

1. **Launcher Build ID mismatch**: Atmosphère `dmnt:cht` inspects the process's primary NSO, which is Ounce2NX's launcher (`o2n-game.nso`) rather than the guest game's `main`.
2. **`main` base offset mismatch**: Ounce2NX maps the guest game's modules (`rtld`, `main`, `subsdk*`, `sdk`) into its own managed address space, so `main+offset` pointers in standard `.txt` cheat scripts resolve to the wrong region.

`O2NX-Cheats` solves both problems **without modifying Ounce2NX's runtime** by keeping game-relative addressing inside native AArch64 hooks and exposing a tiny, self-describing RW control block that `O2NX-Cheats.ovl` discovers dynamically.

---

## 2. End-to-End Architecture

```text
+-----------------------------------------------------------------------+
| 1. Offline / First-Time Save (O2NX-Cheats.ovl)                          |
|    Reads /switch/ounce2nx/games/<game>/cheats.ini                     |
|    Writes patches.ini beside game.ini and removes legacy blocks      |
|    from base and updates (with conflict checks and atomic rollback)   |
+-----------------------------------+-----------------------------------+
                                    |
                                    v
+-----------------------------------------------------------------------+
| 2. Game Boot (Ounce2NX applies patches.ini patches)                      |
|    - Shared event hooks patched into guest `main`                     |
|    - `nnMain` init stub writes 136B+ RW control block in BSS tail:    |
|        [0x00..0x0F] 16-byte unique ASCII magic (zero-padded)          |
|        [0x10..0x13] "O2N1" protocol version                           |
|        [0x14..0x17] uint32_t slot_count (1..64)                       |
|        [0x18..    ] uint32_t slots[slot_count] (default values)       |
|      Published with `stlr` (release store) after defaults are ready   |
+-----------------------------------+-----------------------------------+
                                    |
                                    v
+-----------------------------------------------------------------------+
| 3. In-Game Execution (Zero Polling Overhead)                          |
|    Hooks run only when target events fire (damage, SP, EXP, money...) |
|    Each hook loads its 4-byte `slots[i]` directly via ADRP+ADD:       |
|      - Default value -> pass through untouched                        |
|      - Active value  -> apply switch/multiplier with overflow clamp   |
+-----------------------------------+-----------------------------------+
                                    |
                                    v
+-----------------------------------------------------------------------+
| 4. Live Toggling (O2NX-Cheats.ovl via Atmosphère `dmnt:cht`)           |
|    - ForceOpenCheatProcess (IPC 65003) + GetCheatProcessMetadata      |
|    - Pass 1 fast probe: scans only the last 4 KiB of each Perm_Rw map |
|      -> locates the BSS-tail control block in milliseconds            |
|    - Pass 2 fallback: 256 KiB chunk scan if mappings were coalesced   |
|    - On user toggle: WriteCheatProcessMemory (4 bytes) + read-back    |
+-----------------------------------------------------------------------+
```

---

## 3. Code Placement & AArch64 Branch Reach

AArch64 `B` / `BL` instructions have a `±128 MiB` range:

- **Small / medium titles (`main` `.text` < ~100 MiB)**: Stubs are placed in Ounce2NX's standard `cave+...` area (`code = cave+...` / `b:cave+...`). Stock Ounce2NX 0.1.8+ supports nearby cave placement with no NSP changes.
- **Very large titles (`main` > 128 MiB, e.g. Unreal Engine 4 games)**: Persona 3 Reload uses `main`'s unused zero-filled RX page tail `[text_size, min(rodata_off, align_up(text_size, 0x1000)))`. Stock Ounce2NX 0.1.8+ permits zero-word `patch =` writes in that tail and also supports nearby cave placement within branch reach. The bundled profile works with the stock NSP. The launcher NSP upgrader is only needed for older Ounce2NX builds (< 0.1.8).

---

## 4. Control Block Binary ABI

| Offset | Size | Field | Description |
| --- | --- | --- | --- |
| `0x00` | 16 B | `magic` | 8–15 ASCII chars (`[A-Za-z0-9_-]`), zero-padded. Unique per game profile. |
| `0x10` | 4 B | `version` | ASCII `"O2N1"` |
| `0x14` | 4 B | `slot_count` | Little-endian `uint32_t` (`1..64`) |
| `0x18` | `4 * N` B | `slots[]` | Little-endian `uint32_t` array read by game hooks and written by `O2NX-Cheats.ovl` |

**Invariants**:
- Must be 4-byte aligned and reside completely inside a single `Perm_Rw` mapping.
- Placing it at the end of `main`'s BSS mapping (`[bss_end, align_up(data+bss, 0x1000))`) uses zero extra memory and guarantees Pass 1 tail-page discovery in milliseconds.
- The `nnMain` init stub must write all default slot values **before** publishing the first 8 bytes of `magic` with `stlr`, preventing partial reads by the overlay.

---

## 5. `dmnt:cht` Live Client (`live.c`)

`O2NX-Cheats.ovl` uses Atmosphère's public `dmnt:cht` IPC commands directly:

| Command ID | Name | Role |
| --- | --- | --- |
| `65000` | `HasCheatProcess` | Check if a cheat process handle is already open |
| `65002` | `GetCheatProcessMetadata` | Read PID and full address space extents |
| `65003` | `ForceOpenCheatProcess` | Attach to the active application process even without `.txt` cheats |
| `65102` | `ReadCheatProcessMemory` | Read candidate pages and verify control block header/values |
| `65103` | `WriteCheatProcessMemory` | Write 4-byte `uint32_t` slot value on toggle |
| `65104` | `QueryCheatProcessMemory` | Walk `Perm_Rw` memory mappings safely |

Before writing, `o2n_cheats_live_write()` re-verifies the PID and control block header, writes the 4-byte value, and reads it back to confirm the live write succeeded.

---

## 6. Standalone patches on Ounce2NX 0.1.8

The O2NX-Cheats rename retains the `O2N1` control-block version, profile magic strings, O2N-CHEATS legacy markers, and `.o2n-cheats.bak` suffix for compatibility with existing installations.

- The overlay reads `patches.ini` first. If it is missing, the first legacy block in the base or update configurations supplies the selection. A stale file requires explicit removal.
- Saving reads the NSO0 Build ID at offset `0x40` from the highest numeric update containing `exefs/main`, then falls back to `base/exefs/main` and `exefs/main`. The overlay verifies an explicit `build_id` and writes `module_id = main ...` in lowercase hex.
- The formatter emits standalone startup and entry comments followed by their patch lines. The last line is `end`. Limits are 512 patches, 128 code branches, 16 words per code line and 256 KiB per file.
- The independent cave spans `cave+0x0` through `cave+0x3fff`. All selected words are checked for internal overlap. Module writes are also checked against base and update `game.ini` files, including option-bound patches.
- Saving and removing strip only marked legacy blocks, preserving other bytes and line endings. The overlay stages changes with temporary files and `fsync`, then publishes `patches.ini` last. A failed publish triggers rollback of legacy edits. The `.o2n-cheats.bak` fallback supports recovery on SD drivers that reject replacement by rename.
- Turning every level off deletes `patches.ini` for profiles without startup hooks. **Remove Patches** also removes shared hooks.
