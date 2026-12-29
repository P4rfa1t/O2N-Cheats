# O2NX-Cheats 架构与实现原理

[English](ARCHITECTURE.md) | 简体中文

本文档介绍 **O2NX-Cheats** 如何在不修改 Ounce2NX 运行时的前提下，为 Switch 1 上运行的 Switch 2 游戏提供离线 `patches.ini` 补丁管理与**零轮询的游戏内实时开关**。

---

## 1. 为什么传统大气层金手指在 Ounce2NX 下无法使用？

EdiZon / Breeze 与标准大气层 `.txt` 脚本在 Ounce2NX 下存在两个根本冲突：

1. **Build ID 不匹配**：大气层 `dmnt:cht` 读取的是进程主 NSO（即 Ounce2NX 引导器 `o2n-game.nso`）的 Build ID，而不是被加载的 Switch 2 游戏 `main`。
2. **`main` 基址错位**：Ounce2NX 将游戏各模块（`rtld`、`main`、`subsdk*`、`sdk`）映射在自管地址空间中，标准 `.txt` 脚本中的 `main+偏移` 指针链会落到错误地址。

`O2NX-Cheats` 将寻址留在游戏原生 AArch64 钩子内部（天然使用 `ADRP+ADD` 相对 `main` 寻址），并通过一块可被动态扫描定位的轻量 RW 控制块与侧边栏通信。

---

## 2. 四阶段完整工作流

1. **首次存盘（离线 / 区块模式）**：
   - `O2NX-Cheats` 读取 `/switch/ounce2nx/games/<游戏目录>/cheats.ini`。
   - 将共享启动钩子与所选默认档位写入游戏目录的 `patches.ini`，自动清理旧版区块。
2. **游戏启动（发布控制块）**：
   - 游戏入口 `nnMain`（`pacibsp` 之后）的初始化桩向 `main` 末尾零填充 BSS 页尾写入默认槽位值，并用 `stlr`（release 存储）原子发布 16 字节专属 `magic`，避免侧边栏读到半成品。
3. **游戏运行（事件驱动，零轮询）**：
   - 所有钩子仅挂在低频业务逻辑（扣血、扣 SP、经验/金钱结算、消耗道具、遇敌判定等），不挂每帧渲染循环。
   - 触发时通过 `ADRP+ADD` 读取对应 4 字节 `slots[i]`：默认档直接放行，开启档执行改写并做好整数/浮点溢出钳位。
4. **游戏内实时开关（`O2NX-Cheats.ovl`）**：
   - 唤出侧边栏后，通过大气层 `dmnt:cht`（`65003 ForceOpenCheatProcess`）附加当前游戏进程。
   - **第一阶段尾部快扫**：只查每个 `Perm_Rw` 映射的最后 4 KiB，毫秒级命中 BSS 页尾控制块；若内存区被内核合并，则自动回退到 256 KiB 分块扫描。
   - 按 `A` 切换档位时，重新校验 PID 与控制块头，仅写入 **4 字节**槽位值并回读确认，无需重启游戏立即生效。

---

## 3. 代码存放与 AArch64 跳转范围

AArch64 的 `B` / `BL` 指令跳转范围为 `±128 MiB`：

- **中小型游戏（`main` `.text` < ~100 MiB）**：钩子桩直接放在 Ounce2NX 原生 `cave+...` 区域（`code = cave+...` / `b:cave+...`），**Ounce2NX 0.1.8 及以上版本原生支持就近分配 cave，无需更换 NSP**。
- **超大型游戏（`main` > 128 MiB，如 UE4 游戏）**：《女神异闻录 3 Reload》将钩子桩放入 `main` 自身代码段末尾未使用的零填充 RX 页尾 `[text_size, min(rodata_off, align_up(text_size, 0x1000)))`。Ounce2NX 0.1.8 及以上版本原生支持向 RX 页尾写入零字补丁，也支持在分支跳转范围内就近分配 cave。内置配置可直接使用原版引导 NSP，引导 NSP 升级工具仅用于低于 0.1.8 的旧版 Ounce2NX。

---

## 4. 控制块二进制协议（ABI）

| 偏移 | 大小 | 字段 | 说明 |
| --- | --- | --- | --- |
| `0x00` | 16 B | `magic` | 8–15 位 ASCII（`[A-Za-z0-9_-]`），末尾补零；每个游戏唯一 |
| `0x10` | 4 B | `version` | ASCII `"O2N1"` |
| `0x14` | 4 B | `slot_count` | 小端 `uint32_t`（范围 `1..64`） |
| `0x18` | `4 * N` B | `slots[]` | 小端 `uint32_t` 槽位数组，游戏钩子读取、侧边栏实时改写 |

控制块需按 4 字节对齐且完整落在一个 `Perm_Rw` 映射内；放在 `main` BSS 末尾零填充页尾既不消耗额外内存，又能确保第一阶段尾部快扫毫秒命中。

---

## 5. `dmnt:cht` IPC 命令表（`live.c`）

| 命令号 | 接口名 | 用途 |
| --- | --- | --- |
| `65000` | `HasCheatProcess` | 查询是否已打开目标进程 |
| `65002` | `GetCheatProcessMetadata` | 获取进程 PID 与地址空间范围 |
| `65003` | `ForceOpenCheatProcess` | 在无 `.txt` 金手指时强制附加当前前台游戏 |
| `65102` | `ReadCheatProcessMemory` | 读取候选页并校验控制块头与当前槽值 |
| `65103` | `WriteCheatProcessMemory` | 写入 4 字节槽位新值 |
| `65104` | `QueryCheatProcessMemory` | 遍历 `Perm_Rw` 内存映射 |

---

## 6. Ounce2NX 0.1.8 独立补丁文件

更名为 O2NX-Cheats 后，仍保留 `O2N1` 控制块协议、各配置的 magic、O2N-CHEATS 旧区块标记及 `.o2n-cheats.bak` 备份后缀，以兼容已有安装。

- 插件优先读取 `patches.ini`。文件缺失时，从游戏或更新目录中找到的第一个旧区块恢复档位。补丁与配置不匹配时需先手动移除。
- 保存时，插件从包含 `exefs/main` 的最高数字版本更新中读取 NSO0 头部偏移 `0x40` 处的 Build ID。找不到时依次查找 `base/exefs/main` 和 `exefs/main`。插件会核对配置中指定的 `build_id`，并以小写十六进制写入 `module_id = main ...`。
- 启动补丁和条目分别用独立注释标记，文件末行是 `end`。每个文件最多包含 512 行补丁和 128 条代码分支，总大小上限为 256 KiB。每行代码最多 16 个字。
- 独立代码区从 `cave+0x0` 到 `cave+0x3fff`。插件逐字检查所选补丁的内部重叠，并将模块地址与游戏及更新目录中 `game.ini` 的补丁（含条件补丁）比对。
- 保存或移除时只清理有标记的旧区块，保留其余字节和换行符。插件通过同目录临时文件和 `fsync` 暂存修改，最后发布 `patches.ini`。发布失败时回滚旧区块的修改。若 SD 驱动不支持直接替换，则使用 `.o2n-cheats.bak` 备份恢复。
- 对于没有启动钩子的配置，关闭所有条目后保存会删除 `patches.ini`。选择**移除补丁**也会移除共享启动钩子。
