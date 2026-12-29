# O2NX-Cheats

[English](README.md) | 简体中文

**O2NX-Cheats** 是面向 **Ounce2NX** 的通用多游戏金手指工具，无需修改 Ounce2NX 运行时本体，提供：

- **`O2NX-Cheats.ovl`**：Ultrahand / Tesla 侧边栏插件，支持**游戏内实时开关**（基于轻量 RW 控制块 + 大气层 `dmnt:cht`）与离线 `patches.ini` 补丁管理。

## 安装方法

1. 从 [Releases](https://github.com/P4rfa1t/O2NX-Cheats/releases) 下载 `O2NX-Cheats-v*.zip`，将压缩包内 `SD-Root/` 合并复制到 Switch SD 卡根目录；或手动放置：
   - `O2NX-Cheats.ovl` → `sdmc:/switch/.overlays/O2NX-Cheats.ovl`
   - *（可选中文界面）* `lang/O2NX-Cheats/zh-Hans.ini` → `sdmc:/switch/.overlays/lang/O2NX-Cheats/zh-Hans.ini`
   - 各游戏 `cheats.ini` → `sdmc:/switch/ounce2nx/games/<游戏目录>/cheats.ini`（备选路径：`sdmc:/switch/ounce2nx/cheats/<游戏目录>.ini`）。
2. 请确保 `<游戏目录>` 与 SD 卡上 Ounce2NX 实际的游戏目录名一致（即包含 `game.ini` 的目录，例如 `persona-3-reload`、`fire-emblem-fortune-s-weave`、`bananza` 或 `donkey-kong-bananza`）。

Ounce2NX 0.1.8 在游戏启动时读取 `/switch/ounce2nx/games/<游戏目录>/patches.ini`。所有补丁都匹配时才会一起生效。此文件拥有独立的 16 KiB 代码区，从 `cave+0x0` 开始。

保存时，插件从最高版本更新的 `exefs/main` 自动读取 Build ID 并写入 `module_id = main ...`。找不到更新模块时依次查找 `base/exefs/main` 和 `exefs/main`。若配置指定了 `build_id`，插件会先核对版本。

插件优先读取 `patches.ini`，缺失时从旧版 `game.ini` 区块恢复档位。保存或移除补丁会自动清理 `game.ini` 和 `updates/*/game.ini` 中的旧版 O2N-Cheats 区块。没有旧区块的文件保持原样。

## 从旧版 O2N-Cheats 升级注意事项

1. **删除旧版插件。** 从 SD 卡删除 `/switch/.overlays/O2N-Cheats.ovl`，避免 Ultrahand 同时显示新旧两个入口。也可删除旧语言文件 `/switch/.overlays/lang/O2N-Cheats/zh-Hans.ini`，新版插件仍支持回退读取此路径。
2. **需要 Ounce2NX 0.1.8 或更高版本。** O2NX-Cheats 将独立补丁文件 `patches.ini` 保存在 `game.ini` 同级目录。
3. **自动清理旧区块。** 在新版插件中执行一次**保存补丁 (+)** 即可将原有档位迁移至 `patches.ini`，也可选择**移除补丁**关闭金手指。两种操作都会自动清理 `game.ini` 和 `updates/*/game.ini` 中残留的 `# BEGIN O2N-CHEATS ... # END O2N-CHEATS` 区块，无需手动编辑配置。
4. **兼容现有配置。** 不需要修改各游戏原有的 `cheats.ini` 文件，实时控制块及其协议也保持兼容。

## 使用教程

唤出 Ultrahand / Tesla（默认快捷键 `L + 十字键下 + 右摇杆按下`），打开 **`O2NX-Cheats`**。在 **选择游戏** 列表页中：
- 右侧显示 **`<数量> · 实时`** 的游戏支持游戏内实时切换（如《女神异闻录 3 Reload》、《火焰纹章：万缕千丝》）。
- 右侧仅显示 **`<数量>`** 的游戏属于**启动时生效的离线金手指**（如《大金刚 Bananza》），点进去会直接打开开关列表。

### 模式 A：离线 / 启动时生效金手指（如《大金刚 Bananza》）

离线金手指在 Ounce2NX 启动游戏时注入补丁，因此修改后需**重启游戏**生效：

1. 在 `O2NX-Cheats` 中选择游戏（自动直达 **下次启动设置** 页面）。
2. 按 **`A`** 切换任意金手指的开关或档位，状态栏会变为 **`尚未保存`**。
3. 通过以下任意方式写入配置：
   - 直接按 **`+`** 键一键保存，**或**
   - 选中列表顶部的 **`保存补丁 (+)`** 并按 **`A`**。
4. 确认状态栏显示 **`已保存 · 请重启游戏`**。
   - *（防误丢提示）* 若有未保存改动直接按 **`B`**，第一次会提示 **`未保存 · +保存 / B放弃`**，按 **`+`** 立即保存，再按一次 **`B`** 则放弃修改。
5. **彻底关闭并重新启动游戏**，金手指即生效。
6. 如需关闭全部金手指并删除 `patches.ini`，翻至底部选择 **`移除补丁`** 后重启游戏即可。

### 模式 B：游戏内实时金手指（如《女神异闻录 3 Reload》、《火焰纹章：万缕千丝》）

1. **首次初始化（进游戏前在主界面操作一次即可）**：
   - 唤出 `O2NX-Cheats` → 选择游戏 → 进入 **`下次启动设置`** → 按 **`+`**（或点击 **`保存补丁 (+)`**）。
   - 插件会将共用启动钩子与默认档位写入 `patches.ini`。
2. **启动游戏**，进游戏后随时唤出 `O2NX-Cheats` → 选择该游戏。
3. 等待状态栏显示 **`已连接 · 控制块已找到`**（若游戏稍晚才初始化控制块，可点 **`重新扫描控制块`**）。
4. 在 **O2NX-Cheats 实时开关** 下方按 **`A`** 即可**立即生效**，无需重启游戏。
5. *（可选）* 调好实时组合后，点 **`保存当前实时档位为启动默认`** 即可一键写回 `patches.ini`，下次启动自动保持当前状态。

### 常见状态提示排查

| 状态栏提示 | 原因与解决方法 |
| --- | --- |
| **`冲突: <条目名>`** | 该条目与另一条补丁地址重叠，或其模块地址与 `game.ini` 中的补丁冲突。请更新到最新版 `cheats.ini`，或清理 `game.ini` / `updates/*/game.ini` 中残留的重复社区金手指补丁。 |
| **`补丁不匹配 · 请先移除`** | 现有 `patches.ini` 或旧区块与当前 `cheats.ini` 不匹配。先点一次 **`移除补丁`**，再重新勾选并保存即可。 |
| **`配置或版本不匹配`** | SD 卡上游戏更新版本的 `exefs/main` Build ID 与 `cheats.ini` 中的 `build_id` 不一致，或 `cheats.ini` 存在语法错误。 |
| **`实时模式不可用`** | 游戏未运行、尚未在「下次启动设置」保存过启动补丁，或 `dmnt:cht` 未挂载。先保存一次补丁并重启游戏即可。 |
| **主列表下方列出跳过目录** | 对应目录内的 `cheats.ini` 校验失败，请替换为有效的 UTF-8 配置文件。 |

## 插件语言

插件内置英文。简体和繁体中文系统均可将 `lang/O2NX-Cheats/zh-Hans.ini` 复制到 SD 卡的 `/switch/.overlays/lang/O2NX-Cheats/zh-Hans.ini`，使用简体中文界面。插件优先读取新语言文件，读取失败时回退到旧路径。缺失的翻译项使用英文。运行 `make stage-overlay` 可将插件和语言文件放入 `dist/SD-Root/`。

在金手指条目中，将可选翻译写在对应默认字段之后、第一个 `level` 之前。档位数量及顺序须一致。旧配置没有翻译字段时仍显示原文。

```ini
name = God Mode
name.zh-Hans = 无敌模式
levels = Off / On
levels.zh-Hans = 关闭 / 开启
```

## 兼容性：需要更换游戏 NSP 吗？

**Ounce2NX 0.1.8 及以上版本原生支持就近分配 cave 和 RX 页尾补丁。** 包括《女神异闻录 3 Reload》在内的所有内置示例均可使用原版引导 NSP，只需安装 `cheats.ini` 和 `O2NX-Cheats.ovl`：

| 游戏 `main` 体积 | 钩子存放位置 | 是否需要更新引导 NSP？ | 代表游戏 |
| --- | --- | --- | --- |
| **中小型游戏（`< ~100 MiB`）** | Ounce2NX 原生 `cave+...` 区域（`b:cave+...` 在 `±128 MiB` 跳转范围内） | **不需要** — Ounce2NX 0.1.8 及以上版本 | 《大金刚 Bananza》、《火焰纹章：万缕千丝》 |
| **超大型游戏（`> 128 MiB`）** | `main` 模块末尾零填充 RX 页尾（`[text_size, align_up(text_size, 0x1000))`） | **不需要** — Ounce2NX 0.1.8 及以上版本原生支持 RX 页尾补丁和就近分配 cave | 《女神异闻录 3 Reload》（`main` 151 MiB） |

### 引导 NSP 一键升级包装工具（`tools/o2n_nsp_upgrade.py`）

仅针对低于 0.1.8 的旧版 Ounce2NX，可使用 [tools/o2n_nsp_upgrade.py](tools/o2n_nsp_upgrade.py)（支持命令行与图形界面），直接读取现有 `game.ini` 的 `title_id`，将引导 NSP 换芯为支持 RX 页尾补丁的新版 `o2n-game.nso`（仅 ~2.8 MB，无需原版游戏本体，也不影响存档与 SD 卡数据）：

```sh
python3 tools/o2n_nsp_upgrade.py --game-ini game.ini --nso o2n-game.nso --keys prod.keys --out Upgraded.nsp
# 或直接打开图形界面：
python3 tools/o2n_nsp_upgrade.py --gui
```

## 内置示例配置

- [Persona 3 Reload (v262144)](examples/persona-3-reload/cheats.ini)：11 项实时金手指（无敌、秒杀、伤害倍率、无限 SP/神通法、经验倍率含最大、金钱倍率含最大、扣钱保护、战斗消耗品不减、100% 抽卡、不遇敌）。
- [Fire Emblem: Fortune's Weave (v131072)](examples/fire-emblem-fortune-s-weave/cheats.ini)：4 项实时金手指（9,999,999 金币、队伍全属性拉满、满级与满经验（实验性）、满武器与职业经验（实验性））。
- [Donkey Kong Bananza (3.2.0)](examples/donkey-kong-bananza/cheats.ini)：23 组 / 27 项离线金手指。

## 实时模式原理

- 传统大气层 `.txt` 金手指无法在 Ounce2NX 下直接使用，因为 `dmnt:cht` 看到的 Build ID 与 `main` 基址属于 Ounce2NX 引导器而非游戏本体。
- `O2NX-Cheats` 在启动时挂载轻量原生 AArch64 事件钩子，并在 `main` 末尾零填充 BSS 页尾发布 4 字节对齐的 RW 控制块（`16B magic` + `"O2N1"` + 槽位数 + 槽位数组）。
- 唤出侧边栏时，`O2NX-Cheats.ovl` 通过 4 KiB 尾部快扫毫秒级定位控制块，切换开关只写入 4 字节槽位值，全程零每帧轮询开销。
- 详细技术实现与控制块协议见 [docs/ARCHITECTURE.zh-CN.md](docs/ARCHITECTURE.zh-CN.md)；新增游戏金手指的快捷制作流程见 [AGENTS.md](AGENTS.md)。

## 从源码构建

需要 **devkitA64 / libnx**（可使用 `devkitpro/devkita64:latest` Docker 镜像）并将 [`WerWolv/libtesla`](https://github.com/WerWolv/libtesla) 克隆至 `external/libtesla`：

```sh
git clone --depth 1 https://github.com/WerWolv/libtesla external/libtesla
make ovl      # 生成 build/O2NX-Cheats.ovl
```

## 宿主单元测试

```sh
make test
```

## 许可证

[MIT](LICENSE)
