# O2N-Cheats

面向 **Ounce2NX** 的通用多游戏金手指工具，提供：
- **`O2N-Cheats.ovl`**：Ultrahand / Tesla 侧边栏插件，支持游戏内**实时开关**（基于控制块 + `dmnt:cht`）与离线 `game.ini` 区块管理。
- **`O2N-Cheats.nro`**：相册 Homebrew 独立版（离线 `game.ini` 区块管理）。

## 安装与使用

1. 将 `O2N-Cheats.ovl` 放到 Switch SD 卡 `/switch/.overlays/`（`O2N-Cheats.nro` 放到 `/switch/`）。
2. 将对应游戏的 `cheats.ini` 放到 `/switch/ounce2nx/games/<游戏目录>/cheats.ini`（或 `/switch/ounce2nx/cheats/<游戏目录>.ini`）。
3. 首次启用实时金手指前，在桌面唤出 `O2N-Cheats` → 选择游戏 → 进入「设置下次启动时的档位」→ **保存区块**（将共享钩子写入 `game.ini` 的 `# BEGIN O2N-CHEATS ... # END O2N-CHEATS` 区块）。
4. 启动游戏后随时唤出 Ultrahand → `O2N-Cheats`，顶部变为**实时模式**后即可即时切换开关/倍率，无需重启游戏。

## 内置示例配置

- [Persona 3 Reload v262144](examples/persona-3-reload/cheats.ini)：11 项实时金手指（无敌、秒杀、伤害倍率、无限 SP/神通法、经验倍率含最大、金钱倍率含最大、扣钱保护、战斗消耗品不减、100% 抽卡、不遇敌）。
- [Donkey Kong Bananza 3.2.0](examples/donkey-kong-bananza/cheats.ini)：23 组 / 27 项离线金手指。

## 构建

需要 devkitA64 / libnx（可使用 `devkitpro/devkita64` Docker 镜像）以及 `WerWolv/libtesla` 放到 `external/libtesla`：

```sh
git clone --depth 1 https://github.com/WerWolv/libtesla external/libtesla
make          # 生成 build/O2N-Cheats.nro
make ovl      # 生成 build/O2N-Cheats.ovl
```

## 宿主单元测试

```sh
gcc -std=c11 -Wall -Wextra -Werror test_cheats_ini.c cheats_ini.c catalog.c storage.c -o .build/test_cheats_ini
./.build/test_cheats_ini
```
