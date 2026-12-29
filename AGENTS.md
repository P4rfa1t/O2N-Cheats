# O2NX-Cheats Development Guidelines

## Repository Layout

`O2NX-Cheats` is a standalone, multi-game cheat manager for **Ounce2NX** on Nintendo Switch. It builds the Ultrahand / Tesla overlay (O2NX-Cheats.ovl) from one portable C11/C++20 codebase without modifying the Ounce2NX runtime:

| File / Directory | Purpose |
| --- | --- |
| `catalog.c` / `catalog.h` | Parses `cheats.ini` profiles, formats and loads `patches.ini` and legacy blocks, validates control block headers |
| `cheats_ini.c` / `cheats_ini.h` | Preserves BOM/newlines, edits bounded cheat blocks, checks address conflicts against existing `game.ini` patches/code |
| `storage.c` / `storage.h` | Discovers `/switch/ounce2nx/games/*/cheats.ini` (and `/switch/ounce2nx/cheats/*.ini`), atomic write with `.o2n-cheats.bak` rollback |
| `live.c` / `live.h` | Atmosphère `dmnt:cht` IPC client (`65000`/`65002`/`65003`/`65102`/`65103`/`65104`), 4 KiB tail-page fast probe + chunk fallback scan |
| `overlay.cpp` | Ultrahand / Tesla `.ovl` UI (`O2NX-Cheats.ovl`), live slot toggling + disk patch management, Simplified Chinese shared font |
| `test_cheats_ini.c` | Strict C11 host unit tests covering profile parsing, conflict detection, atomic storage, and round-trips |
| `examples/` | Verified per-game `cheats.ini` examples (no copyrighted binaries or keys) |
| `Makefile` | Builds `build/O2NX-Cheats.ovl`, and runs `make test` |

## Build & Verification

- **Format**: UTF-8 without BOM, LF line endings, final newline, no trailing whitespace.
- **Host unit tests** (Linux / Docker):
  ```sh
  make test
  ```
- **Switch binaries** (Docker `devkitpro/devkita64:latest` with `WerWolv/libtesla` in `external/libtesla`):
  ```sh
  git clone --depth 1 https://github.com/WerWolv/libtesla external/libtesla
  make ovl      # build/O2NX-Cheats.ovl
  ```
- **Limits** (`catalog.h`):
  - `O2N_CHEATS_ENTRIES = 24` max entries per game (group closely related cheats into multi-level entries if a game has >24 items).
  - `O2N_CHEATS_LEVELS = 8` max levels per entry (`levels = 关闭 / 档位1 / ...`, separated by `/`).
  - Section headers must be `[identifier]` using only `[A-Za-z0-9_-]` (no dots `.`).
  - `O2N_CHEATS_SLOTS = 64` max live `uint32_t` slots in the control block.
  - **Ounce2NX 0.1.8** reads `/switch/ounce2nx/games/<folder>/patches.ini` at startup. Use its independent cave from `cave+0x0` through `cave+0x3fff`. Run `tools/check_examples.py` to check overlaps and the 512 patch and 128 code branch limits. The file limit is 256 KiB.
  - The overlay detects `module_id = main ...` from the NSO0 header at offset `0x40` in the highest update containing `exefs/main`, then `base/exefs/main` or `exefs/main`. It verifies any profile `build_id`.
  - Save and Remove automatically strip legacy O2N-Cheats blocks from `game.ini` and `updates/*/game.ini`. Keep clean files untouched. Check module addresses against those files and check all selected addresses internally.
  - Keep the existing `O2N1` protocol, profile magic strings, `# BEGIN O2N-CHEATS` / `# END O2N-CHEATS` and startup/entry markers, and `.o2n-cheats.bak` suffix compatible with previous versions.

## Quick Guide: Adding Cheats for a New Game

Choose the fastest path based on what source material is available:

### Path A — Convert from a Community `game.ini` with `option =` Cheats (Fastest, ~2 min)
When a game already has community `option = <id> off ...` + `patch = @<id> ...` (and optional `code = cave+...`) lines inside `game.ini`:
1. Remove the community cheat block from `game.ini` (and `updates/*/game.ini`) to prevent duplicate-patch conflicts.
2. Convert each `option` into a `[<id>]` section in `cheats.ini` (`levels = 关 / 开`, `level = 1`, strip the `@<id>` prefix from `patch =` lines, keep any `code = cave+...` lines under the matching `level`).
3. If there are more than 24 items, merge related pairs/triples into 4–5 level entries (`关 / 仅A / 仅B / 全开`) so every original cheat stays independently toggleable within `O2N_CHEATS_ENTRIES = 24`.
4. Verify with `o2n_cheats_parse` + `o2n_cheats_format_patches` (all enabled) + `o2n_cheats_load_patches` round-trip.

### Path B — Convert from Atmosphère / EdiZon / Breeze Cheat Scripts (`.txt`)
Standard Atmosphère `.txt` cheats (`580F0000 <offset>`, `640F0000 ...`) do **not** work directly under Ounce2NX because `dmnt:cht` sees Ounce2NX's launcher Build ID and `main` base instead of the guest game's `main`.
1. Verify the guest game's `exefs/main` Build ID matches the `.txt` script's `build <ID>` header (decompress Switch 2 ZBIC NSOs with Ounce2NX's `o2n_zbic.py` if needed).
2. Translate the script's pointer chain (`*(main + off1) + off2 ...`) into a small AArch64 stub placed in unused `cave` space (or module RX page tail) hooked onto a safe per-frame game function (e.g. next to the renderer/present hook, avoiding conflicts with existing `game.ini` patches).
3. Gate each cheat behind a `uint32_t` slot in a 4-byte-aligned RW control block (`16B magic + "O2N1" + u32 slot_count + u32 slots[]`) placed in the module's zeroed RW BSS tail so `O2NX-Cheats.ovl` finds it in milliseconds via Pass 1 tail-page probing.

### Path C — Reverse-Engineer Live Cheats Directly from `exefs/main` (Best UX & Zero Polling)
For full in-game live toggling (like Persona 3 Reload):
1. **Check module reach**:
   - If `main` `.text` is `< ~100 MiB`: place stubs in unused `cave+...` (`b:cave+...` works on stock Ounce2NX 0.1.8, no NSP change needed).
   - If `main` `.text` is `> 128 MiB` (e.g. UE4 titles): place stubs in `main`'s zeroed RX page tail `[text_size, align_up(text_size, 0x1000))` (requires an Ounce2NX runtime with RX tail-page patching support).
2. **Place the live control block**:
   - Locate `[bss_end, align_up(data+bss, 0x1000))` in `main` (from `MOD0` header). Reserve the last `24 + 4 * N` bytes as the RW control block with a unique 8–15 char ASCII `magic`.
   - Hook `nnMain` (right after `pacibsp`) to write default slot values and publish the magic with `stlr` on boot (note: Switch `rtld` uses `.init_array`, not legacy `DT_INIT`).
3. **Hook event sites, never per-frame busy loops**:
   - Hook low-frequency game logic (`AddUnitHP`/`SetUnitHP`, SP/MP spend, EXP/Money settlement, item consume, encounter trigger) so runtime overhead is negligible (< 0.01%).
   - Always check exact width (`ldrh` vs `ldr` for 16-bit team/type IDs), preserve NZCV flags when hooking near branches, and guard against signed overflow (`smaddl` + clamp for multipliers, `fcvtzs` for floats).
4. **Verify before hardware testing**:
   - Byte-check every original instruction word against the actual `exefs/main`.
   - Emulate every stub with Unicorn AArch64 (covering off/on/multipliers, healing/passthrough, edge cases).
   - Run `make test` and check UTF-8/LF cleanliness.

## Public Tree & Safety Rules

- Never commit game binaries (`exefs/main`, NSPs), encryption keys, copyrighted game assets/GLSL, game `title_id` hex literals outside example docs, or machine-specific local paths.
- Keep `live.c` `dmnt:cht` IPC IDs accurate: `65000` (`HasCheatProcess`), `65002` (`GetCheatProcessMetadata`), `65003` (`ForceOpenCheatProcess`), `65102` (`Read`), `65103` (`Write`), `65104` (`Query`).
