# O2NX-Cheats

English | [简体中文](README.zh-CN.md)

**O2NX-Cheats** is a standalone, multi-game cheat manager for **Ounce2NX** on Nintendo Switch. It works without modifying the Ounce2NX runtime and provides:

- **`O2NX-Cheats.ovl`** — Ultrahand / Tesla overlay supporting **in-game live toggling** (via a lightweight RW control block + Atmosphère `dmnt:cht`) as well as offline `patches.ini` management.

## Installation

1. Download `O2NX-Cheats-v*.zip` from [Releases](https://github.com/P4rfa1t/O2NX-Cheats/releases) and extract `SD-Root/` onto the root of your Switch SD card, **or** copy files manually:
   - `O2NX-Cheats.ovl` → `sdmc:/switch/.overlays/O2NX-Cheats.ovl`
   - *(Optional Chinese UI)* `lang/O2NX-Cheats/zh-Hans.ini` → `sdmc:/switch/.overlays/lang/O2NX-Cheats/zh-Hans.ini`
   - Each game's `cheats.ini` → `sdmc:/switch/ounce2nx/games/<game-folder>/cheats.ini` (fallback: `sdmc:/switch/ounce2nx/cheats/<game-folder>.ini`).
2. Make sure `<game-folder>` matches your actual Ounce2NX game folder name on the SD card (the folder that contains `game.ini`, e.g. `persona-3-reload`, `fire-emblem-fortune-s-weave`, `bananza` or `donkey-kong-bananza`).

Ounce2NX 0.1.8 reads `/switch/ounce2nx/games/<folder>/patches.ini` at startup. It applies the entire file only if every patch matches. The file has its own 16 KiB code area starting at `cave+0x0`.

On save, the overlay automatically detects `module_id = main ...` from the highest update with an `exefs/main`, falling back to `base/exefs/main` and then `exefs/main`. It verifies any `build_id` specified in the profile.

The overlay loads `patches.ini` first and falls back to a legacy block when the file is absent. Saving or removing patches automatically cleans up old O2N-Cheats blocks in `game.ini` and `updates/*/game.ini`. Files without a managed block are left untouched.

## Upgrading from O2N-Cheats (v1.x)

1. **Delete the old overlay.** Remove `/switch/.overlays/O2N-Cheats.ovl` from your SD card so Ultrahand shows only the new O2NX-Cheats entry. You may also remove `/switch/.overlays/lang/O2N-Cheats/zh-Hans.ini`; the new overlay supports this legacy language path as a fallback.
2. **Requires Ounce2NX 0.1.8+.** O2NX-Cheats saves standalone `patches.ini` next to `game.ini`.
3. **Automatic legacy cleanup.** Use **Save Patches (+)** once to migrate your existing selection to `patches.ini`, or **Remove Patches** to disable it. Both actions automatically strip leftover `# BEGIN O2N-CHEATS ... # END O2N-CHEATS` blocks from `game.ini` and `updates/*/game.ini`. No manual INI editing is needed.
4. **Existing profiles stay compatible.** Keep your existing per-game `cheats.ini` files. Live control blocks and their protocol remain compatible.

## Step-by-Step Usage Guide

Open Ultrahand / Tesla (`L + D-Pad Down + Right Stick` by default) and launch **`O2NX-Cheats`**. On the **Select Game** screen:
- Games showing **`<N> · Live`** support real-time in-game toggling (e.g. *Persona 3 Reload*, *Fire Emblem: Fortune's Weave*).
- Games showing only **`<N>`** are **boot-time (offline) cheats** (e.g. *Donkey Kong Bananza*) and open directly into the cheat toggle list.

### Mode A — Boot-Time (Offline) Cheats (e.g. *Donkey Kong Bananza*)

Boot-time cheats patch the game when Ounce2NX launches it, so changes apply **after restarting the game**:

1. Select the game in `O2NX-Cheats` (it opens **Next-Boot Settings** directly).
2. Press **`A`** on any cheat to toggle it On/Off or cycle through its levels. Status changes to **`Unsaved Changes`**.
3. Save your selection in either of two ways:
   - Press **`+`** anywhere on the screen, **or**
   - Select **`Save Patches (+)`** at the top of the list and press **`A`**.
4. Confirm Status shows **`Saved · Restart Game`**.
   - *(Safety guard)* If you press **`B`** with unsaved changes, the first press warns **`Unsaved · + Save / B Discard`**; press **`+`** to save or **`B`** again to discard.
5. **Close and relaunch the game** for the saved cheats to take effect.
6. To disable all cheats and delete `patches.ini`, scroll to the bottom and select **`Remove Patches`**, then restart the game.

### Mode B — In-Game Live Cheats (e.g. *Persona 3 Reload*, *Fire Emblem: Fortune's Weave*)

1. **One-time initial setup (on the HOME screen before launching the game)**:
   - Open `O2NX-Cheats` → select your game → select **`Next-Boot Settings`** → press **`+`** (or select **`Save Patches (+)`**).
   - This writes the shared startup hooks and default levels to `patches.ini`.
2. **Launch the game**, then open `O2NX-Cheats` → select your game.
3. Wait a moment for Status to show **`Connected · Live Ready`** (if the game loads its control block later, select **`Rescan Control Block`**).
4. Press **`A`** on any cheat under **O2NX-Cheats Live Toggles** to toggle or cycle levels **immediately in-game** without restarting.
5. *(Optional)* To keep your current live settings across future restarts, select **`Save Live as Boot Default`** while connected.

### Troubleshooting Status Messages

| Status Message | Cause & Solution |
| --- | --- |
| **`Conflict: <Cheat Name>`** | The cheat overlaps another selected patch or a module address in `game.ini`. Update to the latest `cheats.ini`, or remove duplicate community cheat lines from `game.ini` / `updates/*/game.ini`. |
| **`Stale Patches · Remove First`** | The existing `patches.ini` or legacy block differs from the current `cheats.ini`. Select **`Remove Patches`** first, then re-save your cheats. |
| **`Invalid Config or Build`** | The installed game update's `exefs/main` Build ID does not match the `build_id` in `cheats.ini`, or `cheats.ini` has invalid syntax. |
| **`Live Unavailable`** | The game is not running, the startup patches has not been saved yet, or `dmnt:cht` cannot attach. Save the patches once in **Next-Boot Settings** and restart the game. |
| **Skipped folders listed on Select Game** | Those folders contain an invalid `cheats.ini` and were skipped; replace them with a valid UTF-8 `cheats.ini`. |

## Overlay Language

English is built in. For either Chinese system setting, copy `lang/O2NX-Cheats/zh-Hans.ini` to `/switch/.overlays/lang/O2NX-Cheats/zh-Hans.ini` on the SD card. Both use Simplified Chinese. The overlay tries the new language path first, then the legacy path if loading fails. Missing translations fall back to English. Run `make stage-overlay` to stage the overlay and translation under `dist/SD-Root/`.

In a cheat section, put optional translations after their defaults and before the first `level`. Keep the same number and order of levels. Existing profiles without translations keep their original labels.

```ini
name = God Mode
name.zh-Hans = 无敌模式
levels = Off / On
levels.zh-Hans = 关闭 / 开启
```

## Compatibility: Do You Need a Custom NSP?

**Stock Ounce2NX 0.1.8+ supports both nearby cave placement and RX page-tail patching.** The bundled profiles, including Persona 3 Reload, work with the stock launcher NSP. Install `cheats.ini` and `O2NX-Cheats.ovl`:

| Game `main` Size | Hook Placement | Custom / Updated NSP Needed? | Examples |
| --- | --- | --- | --- |
| **Small / Medium (`< ~100 MiB`)** | Ounce2NX standard `cave+...` (`b:cave+...` within `±128 MiB`) | **No** — stock Ounce2NX 0.1.8+ | *Donkey Kong Bananza*, *Fire Emblem: Fortune's Weave* |
| **Very Large (`> 128 MiB`)** | Module's zero-filled RX page tail (`[text_size, align_up(text_size, 0x1000))`) | **No** — stock Ounce2NX 0.1.8+ supports RX page-tail patches and nearby caves | *Persona 3 Reload* (151 MiB `main`) |

### Launcher NSP Upgrader (`tools/o2n_nsp_upgrade.py`)

For older Ounce2NX builds (< 0.1.8) only, use [tools/o2n_nsp_upgrade.py](tools/o2n_nsp_upgrade.py) (CLI or GUI) to rebuild a ~2.8 MiB launcher NSP with an updated `o2n-game.nso` while preserving the exact `title_id` from `game.ini` (no game dump, shader rebuild, or save migration required):

```sh
python3 tools/o2n_nsp_upgrade.py --game-ini game.ini --nso o2n-game.nso --keys prod.keys --out Upgraded.nsp
# Or launch the GUI:
python3 tools/o2n_nsp_upgrade.py --gui
```

## Included Game Examples

- [Persona 3 Reload (v262144)](examples/persona-3-reload/cheats.ini) — 11 live cheats: God Mode, One-Hit Kill, Damage Multiplier (`2x`/`4x`/`8x`), Infinite SP, Infinite Theurgy, Battle EXP Multiplier (`2x`/`4x`/`8x`/`MAX`), Money Multiplier (`2x`/`4x`/`8x`/`MAX`), Money Protection, Unlimited Battle Items, 100% Shuffle Time, and No Random Encounters.
- [Fire Emblem: Fortune's Weave (v131072)](examples/fire-emblem-fortune-s-weave/cheats.ini) — 4 live cheats: 9,999,999 Gold, Party Max Stats, Max Level & EXP (Experimental), and Max Weapon & Class EXP (Experimental).
- [Donkey Kong Bananza (3.2.0)](examples/donkey-kong-bananza/cheats.ini) — 23 multi-level entries covering 27 offline cheats.

## How Live Mode Works

- Standard Atmosphère `.txt` cheats cannot run directly under Ounce2NX because `dmnt:cht` sees Ounce2NX's launcher Build ID and `main` base instead of the guest game's `main`.
- `O2NX-Cheats` installs tiny native AArch64 event hooks at boot and publishes a 4-byte-aligned RW control block (`16B magic` + `"O2N1"` + `uint32_t slot_count` + `uint32_t slots[]`) in the module's zeroed BSS tail.
- When you open the overlay, `O2NX-Cheats.ovl` locates the control block in milliseconds via 4 KiB tail-page probing and writes only the 4-byte slot value on toggle — zero per-frame polling overhead.
- See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the full technical design and [AGENTS.md](AGENTS.md) for quick guides on adding new games.

## Building from Source

Requires **devkitA64 / libnx** (e.g. `devkitpro/devkita64:latest` Docker image) and [`WerWolv/libtesla`](https://github.com/WerWolv/libtesla) checked out at `external/libtesla`:

```sh
git clone --depth 1 https://github.com/WerWolv/libtesla external/libtesla
make ovl      # builds build/O2NX-Cheats.ovl
```

## Host Unit Tests

```sh
make test
```

## License

[MIT](LICENSE)
