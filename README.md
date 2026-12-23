# O2N-Cheats

English | [中文说明](#中文说明)

**O2N-Cheats** is a standalone, multi-game cheat manager for **Ounce2NX** on Nintendo Switch. It works without modifying the Ounce2NX runtime and provides two interfaces from one codebase:

- **`O2N-Cheats.ovl`** — Ultrahand / Tesla overlay supporting **in-game live toggling** (via a lightweight RW control block + Atmosphère `dmnt:cht`) as well as offline `game.ini` block management.
- **`O2N-Cheats.nro`** — Standalone Homebrew Menu app for offline `game.ini` block management.

## Installation & Quick Start

1. Copy `O2N-Cheats.ovl` to `sdmc:/switch/.overlays/` (and optionally `O2N-Cheats.nro` to `sdmc:/switch/`).
2. Place each game's `cheats.ini` at `sdmc:/switch/ounce2nx/games/<game-folder>/cheats.ini` (or `sdmc:/switch/ounce2nx/cheats/<game-folder>.ini`).
3. **First-time setup (live mode)**: Open `O2N-Cheats` from Ultrahand on the HOME screen, select your game, open **Next-boot settings**, and save the block once. This writes the shared hooks into `# BEGIN O2N-CHEATS ... # END O2N-CHEATS` inside `game.ini` (and `updates/*/game.ini`).
4. **In-game live toggling**: Launch the game and open Ultrahand → `O2N-Cheats`. Once the header shows live mode, press `A` on any cheat to toggle or cycle levels immediately without restarting.

## Included Game Examples

- [Persona 3 Reload (v262144)](examples/persona-3-reload/cheats.ini) — 11 live cheats: God Mode, One-Hit Kill, Damage Multiplier (`2x`/`4x`/`8x`), Infinite SP, Infinite Theurgy, Battle EXP Multiplier (`2x`/`4x`/`8x`/`MAX`), Money Multiplier (`2x`/`4x`/`8x`/`MAX`), Money Protection, Unlimited Battle Items, 100% Shuffle Time, and No Random Encounters.
- [Donkey Kong Bananza (3.2.0)](examples/donkey-kong-bananza/cheats.ini) — 23 multi-level entries covering 27 offline cheats.

## How Live Mode Works

- Standard Atmosphère `.txt` cheats cannot run directly under Ounce2NX because `dmnt:cht` sees Ounce2NX's launcher Build ID and `main` base instead of the guest game's `main`.
- `O2N-Cheats` installs tiny native AArch64 event hooks at boot and publishes a 4-byte-aligned RW control block (`16B magic` + `"O2N1"` + `uint32_t slot_count` + `uint32_t slots[]`) in the module's zeroed BSS tail.
- When you open the overlay, `O2N-Cheats.ovl` locates the control block in milliseconds via 4 KiB tail-page probing and writes only the 4-byte slot value on toggle — zero per-frame polling overhead.
- See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the full technical design (control block ABI, `dmnt:cht` IPC, tail-page probing, and conflict-safe storage) and [AGENTS.md](AGENTS.md) for quick guides on adding new games.

## Building from Source

Requires **devkitA64 / libnx** (e.g. `devkitpro/devkita64:latest` Docker image) and [`WerWolv/libtesla`](https://github.com/WerWolv/libtesla) checked out at `external/libtesla`:

```sh
git clone --depth 1 https://github.com/WerWolv/libtesla external/libtesla
make          # builds build/O2N-Cheats.nro
make ovl      # builds build/O2N-Cheats.ovl
```

## Host Unit Tests

```sh
make test
```

## License

[MIT](LICENSE)

---

## 中文说明

**O2N-Cheats** 是面向 **Ounce2NX** 的通用多游戏金手指工具，无需修改 Ounce2NX 运行时本体，提供两种形态：

- **`O2N-Cheats.ovl`**：Ultrahand / Tesla 侧边栏插件，支持**游戏内实时开关**（基于轻量 RW 控制块 + 大气层 `dmnt:cht`）与离线 `game.ini` 区块管理。
- **`O2N-Cheats.nro`**：相册 Homebrew 独立版（离线 `game.ini` 区块管理）。

### 安装与使用

1. 将 `O2N-Cheats.ovl` 放到 SD 卡 `/switch/.overlays/`（`O2N-Cheats.nro` 可选放到 `/switch/`）。
2. 将对应游戏的 `cheats.ini` 放到 `/switch/ounce2nx/games/<游戏目录>/cheats.ini`（或 `/switch/ounce2nx/cheats/<游戏目录>.ini`）。
3. **首次启用实时金手指**：在主界面唤出 Ultrahand → `O2N-Cheats` → 选择游戏 → 进入「设置下次启动时的档位」→ **保存区块**（将共享钩子写入 `game.ini` 及 `updates/*/game.ini` 的 `# BEGIN O2N-CHEATS ... # END O2N-CHEATS` 区块）。
4. **游戏内实时切换**：进游戏后随时唤出 `O2N-Cheats`，顶部变为**实时模式**后按 `A` 即可立即生效，无需重启游戏。

### 内置示例

- [Persona 3 Reload (v262144)](examples/persona-3-reload/cheats.ini)：11 项实时金手指（无敌、秒杀、伤害倍率、无限 SP/神通法、经验倍率含最大、金钱倍率含最大、扣钱保护、战斗消耗品不减、100% 抽卡、不遇敌）。
- [Donkey Kong Bananza (3.2.0)](examples/donkey-kong-bananza/cheats.ini)：23 组 / 27 项离线金手指。

### 构建与测试

```sh
git clone --depth 1 https://github.com/WerWolv/libtesla external/libtesla
make test     # 运行 C11 宿主单元测试
make          # 生成 build/O2N-Cheats.nro
make ovl      # 生成 build/O2N-Cheats.ovl
```

详细技术实现与控制块协议见 [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)；新增游戏金手指的快捷制作流程见 [AGENTS.md](AGENTS.md)。
