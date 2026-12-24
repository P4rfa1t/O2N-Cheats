# O2N-Cheats

[English](README.md) | 简体中文

**O2N-Cheats** 是面向 **Ounce2NX** 的通用多游戏金手指工具，无需修改 Ounce2NX 运行时本体，提供：

- **`O2N-Cheats.ovl`**：Ultrahand / Tesla 侧边栏插件，支持**游戏内实时开关**（基于轻量 RW 控制块 + 大气层 `dmnt:cht`）与离线 `game.ini` 区块管理。
- **`O2N-Cheats.nro`**：相册 Homebrew 独立版（离线 `game.ini` 区块管理）。

## 安装与使用

1. 将 `O2N-Cheats.ovl` 放到 SD 卡 `/switch/.overlays/`（`O2N-Cheats.nro` 可选放到 `/switch/`）。
2. 将对应游戏的 `cheats.ini` 放到 `/switch/ounce2nx/games/<游戏目录>/cheats.ini`（或 `/switch/ounce2nx/cheats/<游戏目录>.ini`）。
3. **首次启用实时金手指**：在主界面唤出 Ultrahand → `O2N-Cheats` → 选择游戏 → 进入「下次启动设置」→ **保存区块**（将共享钩子写入 `game.ini` 及 `updates/*/game.ini` 的 `# BEGIN O2N-CHEATS ... # END O2N-CHEATS` 区块）。
4. **游戏内实时切换**：进游戏后随时唤出 `O2N-Cheats`，状态变为**已连接 · 控制块已找到**后按 `A` 即可立即生效，无需重启游戏。

## 插件语言

插件内置英文。简体和繁体中文系统均可将 `lang/O2N-Cheats/zh-Hans.ini` 复制到 SD 卡的 `/switch/.overlays/lang/O2N-Cheats/zh-Hans.ini`，使用简体中文界面。文件或界面翻译项缺失时回退到英文。运行 `make stage-overlay` 可将插件和语言文件放入 `dist/SD-Root/`。

在金手指条目中，将可选翻译写在对应默认字段之后、第一个 `level` 之前。档位数量及顺序须一致。旧配置没有翻译字段时仍显示原文。

```ini
name = God Mode
name.zh-Hans = 无敌模式
levels = Off / On
levels.zh-Hans = 关闭 / 开启
```

## 兼容性：需要更换游戏 NSP 吗？

**大多数中小型游戏完全不需要更换或重新打包 NSP**，兼容任何已有版本的 Ounce2NX（只需放 `cheats.ini` 和 `O2N-Cheats.ovl` 即可）：

| 游戏 `main` 体积 | 钩子存放位置 | 是否需要更新引导 NSP？ | 代表游戏 |
| --- | --- | --- | --- |
| **中小型游戏（`< ~100 MiB`）** | Ounce2NX 原生 `cave+...` 区域（`b:cave+...` 在 `±128 MiB` 跳转范围内） | **不需要** — 任意版本 Ounce2NX 均可直接使用（仅靠 `game.ini` + `cheats.ini`） | 《大金刚 Bananza》、《火焰纹章：万缕千丝》 |
| **超大型游戏（`> 128 MiB`）** | `main` 模块末尾零填充 RX 页尾（`[text_size, align_up(text_size, 0x1000))`） | **需要（仅覆盖 ~2.8 MB 引导 NSP，不动游戏数据与存档）** — 因 `sdk` 后的 `cave` 超出 AArch64 `±128 MiB` 跳转上限，需运行时支持往 RX 页尾写入补丁 | 《女神异闻录 3 Reload》（`main` 151 MiB） |

### 引导 NSP 一键升级包装工具（	ools/o2n_nsp_upgrade.py）

针对 > 128 MiB 超大型游戏，可使用 [tools/o2n_nsp_upgrade.py](tools/o2n_nsp_upgrade.py)（支持命令行与图形界面），直接读取现有 game.ini 的 	itle_id，将引导 NSP 换芯为支持 RX 页尾补丁的新版 o2n-game.nso（仅 ~2.8 MB，无需原版游戏本体，也不影响存档与 SD 卡数据）：

```sh
python3 tools/o2n_nsp_upgrade.py --game-ini game.ini --nso o2n-game.nso --keys prod.keys --out Upgraded.nsp
# 或直接打开图形界面：
python3 tools/o2n_nsp_upgrade.py --gui
```

## 内置示例配置

- [Persona 3 Reload (v262144)](examples/persona-3-reload/cheats.ini)：11 项实时金手指（无敌、秒杀、伤害倍率、无限 SP/神通法、经验倍率含最大、金钱倍率含最大、扣钱保护、战斗消耗品不减、100% 抽卡、不遇敌）。
- [Donkey Kong Bananza (3.2.0)](examples/donkey-kong-bananza/cheats.ini)：23 组 / 27 项离线金手指。

## 实时模式原理

- 传统大气层 `.txt` 金手指无法在 Ounce2NX 下直接使用，因为 `dmnt:cht` 看到的 Build ID 与 `main` 基址属于 Ounce2NX 引导器而非游戏本体。
- `O2N-Cheats` 在启动时挂载轻量原生 AArch64 事件钩子，并在 `main` 末尾零填充 BSS 页尾发布 4 字节对齐的 RW 控制块（`16B magic` + `"O2N1"` + 槽位数 + 槽位数组）。
- 唤出侧边栏时，`O2N-Cheats.ovl` 通过 4 KiB 尾部快扫毫秒级定位控制块，切换开关只写入 4 字节槽位值，全程零每帧轮询开销。
- 详细技术实现与控制块协议见 [docs/ARCHITECTURE.zh-CN.md](docs/ARCHITECTURE.zh-CN.md)；新增游戏金手指的快捷制作流程见 [AGENTS.md](AGENTS.md)。

## 从源码构建

需要 **devkitA64 / libnx**（可使用 `devkitpro/devkita64:latest` Docker 镜像）并将 [`WerWolv/libtesla`](https://github.com/WerWolv/libtesla) 克隆至 `external/libtesla`：

```sh
git clone --depth 1 https://github.com/WerWolv/libtesla external/libtesla
make ovl      # 生成 build/O2N-Cheats.ovl
```

## 宿主单元测试

```sh
make test
```

## 许可证

[MIT](LICENSE)
