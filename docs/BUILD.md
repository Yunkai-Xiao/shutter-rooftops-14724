# 复现环境与故障定位

## 已验证组合

- Windows x64。Unreal Engine **5.9.0**，CL 61469031，已安装 Win64 Editor，带 UnrealBuildTool、引擎内置 .NET 10、Enhanced Input 和内置地图 `/Engine/Maps/Entry`。使用 Editor Development，不需要第三方项目插件。
- Visual Studio 2022 Build Tools，C++ 游戏或桌面开发工作负载，MSVC v143 x64，编译器工具链 14.44.35226。Windows 10/11 SDK 10.0.26100.0。
- 另装 **.NET Framework SDK**。在 VS Installer 的单个组件中安装 NETFXSDK 4.8 或 4.8.1，确保 UBT 能找到 mscoree.h 和 x64 库。本次实测是本地已有 4.6.2 SDK，按 UE_SDKS_ROOT 的 HostWin64/Win64/Windows Kits/NETFXSDK/4.6.2 布局提供。仅装 .NET Runtime 或引擎自带 dotnet 不提供这些头文件。已正常安装 SDK 的电脑无需设置 UE_SDKS_ROOT。
- Windows PowerShell 5.1。画面、游戏和控制器测试要求支持 D3D11 的显卡及图形会话，建议 1280×720 或更大。纯逻辑回归走 NullRHI。运行不需要 Python、联网服务或商城包。
- 预先在本机安装并授权使用引擎和工具链。工程路径建议短，本次也在含空格的副本验证。两个工程的模块名相同，应分别编译、启动，不要合并到同一个 Source。先关闭正在运行的相应 Editor，再重编译。

## 一键入口

在仓库根目录打开 PowerShell。脚本先看 UE_ROOT，再查注册表和常见安装路径。非默认目录设为包含 Engine 文件夹的上一级，或传 `-Engine`。

```powershell
$env:UE_ROOT = 'D:\Epic Games\UE_5.9'
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\Run.ps1 -Action All
$LASTEXITCODE
```

| Action | 目标与输出 |
|---|---|
| Starter | 启动起始预览。只分发起始材料时也可单独运行此动作 |
| Play / Demo | 手动游戏 / 自动演示。按 R 接管 |
| Build | 只编译两个 Editor 目标 |
| Test | 默认。参考工程无画面回归，生成 reference/Saved/regression.txt、Trace.csv 和 Timing.csv |
| Controls | 参考工程离屏，按键经 APlayerController 输入，生成 controls.txt |
| Gallery | 同一工程先拍 1024×768（Saved/Classic），再拍 1280×720（Saved），检查黑图、重复和尺寸，结果在 pictures.txt |
| Sound | 单独运行离线混音，先关闭再恢复游戏声音，检查录制文件非空且有信号。输出 reference/Saved/BouncedWavFiles/NightFilm.wav |
| All | 起始编译、smoke 和截图，再做参考编译、Test、Controls 与截图 |

每次默认调用 Build.bat。已有同版本产物时可加 `-NoBuild`。脚本只对当前 powershell.exe 进程指定执行策略。退出 0 代表所选流程通过。构建、路径或文件异常返回非零，游戏断言失败或缺少通过标志返回 2。可用下列**预期失败**命令测试上层判定，输出应含 intentional-negative FAIL 和 NIGHTFILM TEST FAIL。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\Run.ps1 -Action Test -NegativeControl
$LASTEXITCODE
```

## 不通过脚本启动

```powershell
$ue = $env:UE_ROOT
$project = (Resolve-Path '.\reference\NightFilm.uproject').Path
& "$ue\Engine\Build\BatchFiles\Build.bat" NightFilmEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE) { throw 'Build failed' }
& "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -game -windowed -ResX=1280 -ResY=720 -ForceRes -d3d11 -nosplash -NoScreenMessages
```

将路径的 reference 换为 starter 可独立启动起点。GameDefaultMap 和 EditorStartupMap 均为引擎 Entry，GlobalDefaultGameMode 为 /Script/NightFilm.NightFilmMode。所有可玩内容由 C++ 在运行时生成，打开空白地图后要进入游戏。原始 PNG 按项目 Content/Art 相对路径加载。仅验证 Editor 的 -game 运行方式，未配置另外的打包与资源暂存流程。

若 UBT 提示 NETFXSDK 缺失，检查上述独立 SDK。若标题没有出现，查看对应 Saved 日志是否有 Missing art，并核对六个 PNG。若图形会话不可用，先运行 Test，再到有 D3D11 的机器上跑 Controls 和 Gallery。检查日志时使用本次唯一文件名，勿沿用之前 Saved 中的成功结果。


## 声音与录像

在参考工程构建后执行下列命令。Sound 独立于 All，采用非实时音频输出，不采集麦克风。试听时开头应有一段静音，重试后有起跳、快门、收集和到门音效。该测试不会调整系统音量。交互游玩时请让游戏窗口位于前台。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\Run.ps1 -Action Sound -NoBuild
```

若要导出实录帧，复用前面的 $ue 与 $project，先为输出准备空目录。相同数字文件名会被覆盖。

```powershell
New-Item -ItemType Directory -Force .\reference\Saved\Frames | Out-Null
& "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -game -windowed -ResX=1280 -ResY=720 -ForceRes -d3d11 -nosplash -NoScreenMessages -RenderOffscreen -InputTest -FilmFrames -nosound
```

帧位于 reference/Saved/Frames。录制使用普通 Controls 的输入，按 30 fps 播放第 8 至 758 帧，帧 10、14、17、75、325、552、758 各自总共展示 48、15、21、24、33、33、65 帧。视频为无声预览。
