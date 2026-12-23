# O2N-Cheats Architecture & Implementation

English | [简体中文](ARCHITECTURE.zh-CN.md)

This document explains how **O2N-Cheats** provides both offline `game.ini` cheat management and **zero-polling, in-game live toggling** for Switch 2 titles running under **Ounce2NX** on Switch 1.

---

## 1. Why Standard Atmosphère Cheats Do Not Work Under Ounce2NX

Traditional Switch cheat overlays (EdiZon, Breeze, `dmnt:cht` `.txt` scripts) fail on Ounce2NX titles for two reasons:

1. **Launcher Build ID mismatch**: Atmosphère `dmnt:cht` inspects the process's primary NSO, which is Ounce2NX's launcher (`o2n-game.nso`) rather than the guest game's `main`.
2. **`main` base offset mismatch**: Ounce2NX maps the guest game's modules (`rtld`, `main`, `subsdk*`, `sdk`) into its own managed address space, so `main+offset` pointers in standard `.txt` cheat scripts resolve to the wrong region.

`O2N-Cheats` solves both problems **without modifying Ounce2NX's runtime** by keeping game-relative addressing inside native AArch64 hooks and exposing a tiny, self-describing RW control block that `O2N-Cheats.ovl` discovers dynamically.

---

## 2. End-to-End Architecture

```text
+-----------------------------------------------------------------------+
| 1. Offline / First-Time Save (O2N-Cheats.ovl or O2N-Cheats.nro)       |
|    Reads /switch/ounce2nx/games/<game>/cheats.ini                     |
|    Writes # BEGIN O2N-CHEATS ... # END O2N-CHEATS into game.ini       |
|    and updates/*/game.ini (with conflict check + atomic rollback)     |
+-----------------------------------+-----------------------------------+
                                    |
                                    v
+-----------------------------------------------------------------------+
| 2. Game Boot (Ounce2NX applies game.ini patches)                      |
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
| 4. Live Toggling (O2N-Cheats.ovl via Atmosphère `dmnt:cht`)           |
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

- **Small / medium titles (`main` `.text` < ~100 MiB)**: Stubs are placed in Ounce2NX's standard `cave+...` area (`code = cave+...` / `b:cave+...`). This works on **every** version of Ounce2NX with no NSP changes.
- **Very large titles (`main` > 128 MiB, e.g. Unreal Engine 4 games)**: `cave` is mapped after `sdk`, exceeding `±128 MiB` from hooks in `main`. Stubs are instead placed in `main`'s unused zero-filled RX page tail `[text_size, min(rodata_off, align_up(text_size, 0x1000)))`, which requires an Ounce2NX runtime build that permits zero-word `patch =` writes in the RX page tail.

---

## 4. Control Block Binary ABI

| Offset | Size | Field | Description |
| --- | --- | --- | --- |
| `0x00` | 16 B | `magic` | 8–15 ASCII chars (`[A-Za-z0-9_-]`), zero-padded. Unique per game profile. |
| `0x10` | 4 B | `version` | ASCII `"O2N1"` |
| `0x14` | 4 B | `slot_count` | Little-endian `uint32_t` (`1..64`) |
| `0x18` | `4 * N` B | `slots[]` | Little-endian `uint32_t` array read by game hooks and written by `O2N-Cheats.ovl` |

**Invariants**:
- Must be 4-byte aligned and reside completely inside a single `Perm_Rw` mapping.
- Placing it at the end of `main`'s BSS mapping (`[bss_end, align_up(data+bss, 0x1000))`) uses zero extra memory and guarantees Pass 1 tail-page discovery in milliseconds.
- The `nnMain` init stub must write all default slot values **before** publishing the first 8 bytes of `magic` with `stlr`, preventing partial reads by the overlay.

---

## 5. `dmnt:cht` Live Client (`live.c`)

`O2N-Cheats.ovl` uses Atmosphère's public `dmnt:cht` IPC commands directly:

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

## 6. Safe `game.ini` Editing (`cheats_ini.c` & `storage.c`)

- Only the region between `# BEGIN O2N-CHEATS` and `# END O2N-CHEATS` is modified; all other bytes, UTF-8 BOM, and line endings are preserved.
- Before saving, `o2n_cheats_conflict()` checks every `patch =` / `code =` word against existing `game.ini` patches (including `@option`-gated patches) and refuses to overwrite conflicting addresses.
- Both base `game.ini` and all `updates/*/game.ini` files are updated via temporary files + `fsync` + atomic replace with `.o2n-cheats.bak` rollback recovery if interrupted.
