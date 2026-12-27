# 显影天台 · Shutter Rooftops

一只黑猫、九格底片、一条通往暗房的路。每一跳只有一次快门。太早，光会在落脚前消失。太迟，脚已经穿过屋面。

![第三关，最后一次显影](evidence/relay.png)

**Unreal Engine 5.9.0 · Windows x64 · C++ · 单人平台跳跃 · 困难**  
[看一遍通关](evidence/walkthrough.mp4) · [原始题面](docs/BRIEF.md) · [环境与构建](docs/BUILD.md) · [验收和评分](docs/QA.md) · [窗口试玩与音效](docs/FIELD.md) · [实测与改版](docs/NOTES.md) · [来源](docs/SOURCES.md) · [许可](LICENSE.md)

## 先选用途

- **给开发 Agent 出题**　只发 `starter/`、`docs/BRIEF.md`、`docs/BUILD.md`、来源和许可。起始目录是独立 UE 工程。请保留原目录层级。可以另附 `tools/Run.ps1` 并用 Starter 动作。其他文件含解答或回放。
- **试玩**　先按[环境说明](docs/BUILD.md)装好工具。双击 `Play.cmd` 编译并启动。双击 `Demo.cmd` 观看跑法，中途按 R 接管当前关。首次构建和着色器准备可能较久。
- **复核**　双击 `Test.cmd` 跑参考解逻辑回归。要同时验证起始工程、控制器、离屏画面，运行下方 All 命令。每次以本次日志和新输出判断，仓库中的证据仅供对照。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\Run.ps1 -Action All
```

正常 All 结束时应出现 `NightFilm All OK` 并返回 0。[干净构建结果](evidence/clean.txt) · [按键回归](evidence/regression.txt) · [窗口控制](evidence/controls.txt) · [截图检查](evidence/pictures.txt)。音效单独使用 `-Action Sound`。

## 第一跳

按 Enter 进入，按 C 开启半速。先同时按住 **D 和空格**，别拍照，观察猫穿过虚线。复位后重试，下降时看到 **X NOW** 就点一下 X。落地后松开 D 和空格，看剩余格数归零，再从平台中央向下一个屋顶起跳。到最右端亮门按 Enter 换关。

| 键 | 功能 |
|---|---|
| A / D 或左右方向键 | 地面移动、空中修正，松开即停止横移 |
| 空格 | 点按短跳，按住高跳。标题页的空格只用于开始 |
| X / 鼠标左键 | 空中拍一次，下一跳前松开 |
| C / P / M | 半速练习 / 暂停 / 音效开关 |
| R / Enter / Esc | 重试本关 / 开始、下一关或新一轮 / 退出 |

金色屋面常亮，青色虚线需拍照，金箭头显示屋面即将移动的方向，换向时可短暂变成十字。落稳后脚下这块会继续托住猫。走到平台中心拿底片，收集数量不限制通关。界面为英文，说明和题面为中文。逻辑时间不含暂停和结算，半速下显示的秒数按游戏内时间计算。

## 文件与证据

| 位置 | 内容 |
|---|---|
| `starter/` | 预览三套夜景、原始图、动画分件、输入、屋面配置。无参考物理与测试解 |
| `reference/` | 可玩的完整工程。Run.h 管理状态，NightHUD.cpp 负责表现和控制，Checks.h 负责断言与按键谱 |
| `tools/` | PowerShell 入口和可选的原始像素画生成器 |
| `evidence/` | 真实引擎截图、输入录像、3,660 行轨迹、470 组时机变体、精简日志 |
| `docs/` | 题面、构建、评分、设计沿革、AI 开发记录及来源 |

采用 Editor 目标加 `-game`。两个工程独立打开。未附引擎、第三方 SDK、打包版 exe 或联网服务。


