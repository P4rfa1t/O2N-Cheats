# O2N-Cheats

English | [简体中文](README.zh-CN.md)

**O2N-Cheats** is a standalone, multi-game cheat manager for **Ounce2NX** on Nintendo Switch. It works without modifying the Ounce2NX runtime and provides:

- **`O2N-Cheats.ovl`** — Ultrahand / Tesla overlay supporting **in-game live toggling** (via a lightweight RW control block + Atmosphère `dmnt:cht`) as well as offline `game.ini` block management.
- **`O2N-Cheats.nro`** — Standalone Homebrew Menu app for offline `game.ini` block management.

## Installation & Quick Start

1. Copy `O2N-Cheats.ovl` to `sdmc:/switch/.overlays/` (and optionally `O2N-Cheats.nro` to `sdmc:/switch/`).
2. Place each game's `cheats.ini` at `sdmc:/switch/ounce2nx/games/<game-folder>/cheats.ini` (or `sdmc:/switch/ounce2nx/cheats/<game-folder>.ini`).
3. **First-time setup (live mode)**: Open `O2N-Cheats` from Ultrahand on the HOME screen, select your game, open **Next-boot settings**, and save the block once. This writes the shared hooks into `# BEGIN O2N-CHEATS ... # END O2N-CHEATS` inside `game.ini` (and `updates/*/game.ini`).
4. **In-game live toggling**: Launch the game and open Ultrahand → `O2N-Cheats`. Once Status shows **Connected · Live Ready**, press `A` on any cheat to toggle or cycle levels immediately without restarting.

## Overlay language

English is built in. For either Chinese system setting, copy `lang/O2N-Cheats/zh-Hans.ini` to `/switch/.overlays/lang/O2N-Cheats/zh-Hans.ini` on the SD card. Both use Simplified Chinese. Missing files or individual UI keys fall back to English. Run `make stage-overlay` to stage the overlay and translation under `dist/SD-Root/`.

In a cheat section, put optional translations after their defaults and before the first `level`. Keep the same number and order of levels. Existing profiles without translations keep their original labels.

```ini
name = God Mode
name.zh-Hans = 无敌模式
levels = Off / On
levels.zh-Hans = 关闭 / 开启
```

## Compatibility: Do You Need a Custom NSP?

**Most games do NOT require replacing or rebuilding their NSP** — they work out of the box with any stock Ounce2NX build (just add `cheats.ini` and `O2N-Cheats.ovl`):

| Game `main` Size | Hook Placement | Custom / Updated NSP Needed? | Examples |
| --- | --- | --- | --- |
| **Small / Medium (`< ~100 MiB`)** | Ounce2NX standard `cave+...` (`b:cave+...` within `±128 MiB`) | **No** — works with any existing Ounce2NX NSP (`game.ini` + `cheats.ini` only) | *Donkey Kong Bananza*, *Fire Emblem: Fortune's Weave* |
| **Very Large (`> 128 MiB`)** | Module's zero-filled RX page tail (`[text_size, align_up(text_size, 0x1000))`) | **Yes (launcher NSP only, ~2.8 MB)** — needs an Ounce2NX runtime build that allows zero-word `patch =` writes in the RX page tail (because `cave` after `sdk` exceeds AArch64's `±128 MiB` branch reach) | *Persona 3 Reload* (151 MiB `main`) |

### Launcher NSP Upgrader (	ools/o2n_nsp_upgrade.py)

For > 128 MiB games, use [tools/o2n_nsp_upgrade.py](tools/o2n_nsp_upgrade.py) (CLI or GUI) to rebuild a ~2.8 MiB launcher NSP with an updated o2n-game.nso while preserving the exact 	itle_id from game.ini (no game dump, shader rebuild, or save migration required):

```sh
python3 tools/o2n_nsp_upgrade.py --game-ini game.ini --nso o2n-game.nso --keys prod.keys --out Upgraded.nsp
# Or launch the GUI:
python3 tools/o2n_nsp_upgrade.py --gui
```

## Included Game Examples

- [Persona 3 Reload (v262144)](examples/persona-3-reload/cheats.ini) — 11 live cheats: God Mode, One-Hit Kill, Damage Multiplier (`2x`/`4x`/`8x`), Infinite SP, Infinite Theurgy, Battle EXP Multiplier (`2x`/`4x`/`8x`/`MAX`), Money Multiplier (`2x`/`4x`/`8x`/`MAX`), Money Protection, Unlimited Battle Items, 100% Shuffle Time, and No Random Encounters.
- [Donkey Kong Bananza (3.2.0)](examples/donkey-kong-bananza/cheats.ini) — 23 multi-level entries covering 27 offline cheats.

## How Live Mode Works

- Standard Atmosphère `.txt` cheats cannot run directly under Ounce2NX because `dmnt:cht` sees Ounce2NX's launcher Build ID and `main` base instead of the guest game's `main`.
- `O2N-Cheats` installs tiny native AArch64 event hooks at boot and publishes a 4-byte-aligned RW control block (`16B magic` + `"O2N1"` + `uint32_t slot_count` + `uint32_t slots[]`) in the module's zeroed BSS tail.
- When you open the overlay, `O2N-Cheats.ovl` locates the control block in milliseconds via 4 KiB tail-page probing and writes only the 4-byte slot value on toggle — zero per-frame polling overhead.
- See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the full technical design and [AGENTS.md](AGENTS.md) for quick guides on adding new games.

## Building from Source

Requires **devkitA64 / libnx** (e.g. `devkitpro/devkita64:latest` Docker image) and [`WerWolv/libtesla`](https://github.com/WerWolv/libtesla) checked out at `external/libtesla`:

```sh
git clone --depth 1 https://github.com/WerWolv/libtesla external/libtesla
make ovl      # builds build/O2N-Cheats.ovl
```

## Host Unit Tests

```sh
make test
```

## License

[MIT](LICENSE)
