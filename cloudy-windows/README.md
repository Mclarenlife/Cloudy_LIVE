# Cloudy 现场 · Windows x64

打开 [Windows 构建记录](https://github.com/Mclarenlife/Cloudy_LIVE/actions/workflows/windows.yml?query=branch%3Amain)，选择成功的构建，在页面下方的 Artifacts 下载 `Cloudy-Windows-x64`。下载构建产物需要登录 GitHub。完整解压后启动 `Cloudy.exe`。请把 `LiveStage.dll` 和 `resources` 保留在播放器旁边。首次运行前请从托盘退出其他 Cloudy 实例，避免已运行的程序接管启动。

目标环境为 Windows 10/11 x64，显卡驱动需支持 Vulkan，并安装 Microsoft Visual C++ x64 运行库。此便携构建未签名。它可能与原版共用账户和设置，已关闭原版程序自动更新，保留插件更新。

播放歌曲，展开播放页，点「分析」右侧的「现场」。通过「现场设置 → 场景」在延伸舞台和环形舞台之间切换。选「舞台正面」查看环绕歌名和歌手横幅，选「乐队近景」查看随音乐变化的圆形地屏。在「歌词」页开启翻译后，有译文的同步歌词会分左右显示。

- Windows 使用 Filament Vulkan 离屏渲染，结果由 MyGo 合成到播放页，保留原有菜单、播放控制和收起动画。切走时停止提交画面，约三秒后释放渲染引擎。
- 渲染线程每次读取最新的整帧状态。画面经过内存回读，性能取决于显卡及驱动。标准档长边上限 1600 像素，精细档 2160 像素，两档目标 30 帧。负载较高时可以选择「节能」，长边上限 1280 像素，目标 24 帧。
- 如提示加载失败，请先确认整个压缩包已经解压、驱动支持 Vulkan 且运行库齐全。Windows 使用系统字体，横幅和歌词的排版会与 macOS 略有不同。
- 仓库根目录的 `start.cmd` 和 `cloudy.cmd` 属于旧版浏览器舞台。新版直接运行包内的 `Cloudy.exe`。

## 从源码构建

安装 Git、Python 3.11 或更高版本、Go 1.27.5，以及 Visual Studio C++ 桌面工具与 Windows SDK。在仓库根目录的 **x64 Native Tools Command Prompt** 运行以下命令。

```bat
python -B cloudy-windows\build.py
build\Cloudy-Windows-x64\Cloudy.exe
```

脚本从 [Cloudy dbc1082](https://github.com/nya-owo/cloudy/tree/dbc108249d9fa4986c467bfce9d77cf30b5b0931) 提取固定版本，在临时目录应用补丁并复制共享逻辑。首次构建下载 [Filament 1.82.0](https://github.com/google/filament/releases/tag/v1.82.0) 并校验 SHA-256。已有依赖可设置 `CLOUDY_SOURCE` 指向包含该提交的 Git 仓库，`FILAMENT_SDK` 指向包含 `bin\matc.exe`、`include` 与 `lib\x86_64\md` 的官方 SDK 目录。

构建会运行 C++ 场景和字体测试、Go 静态检查、播放页和整曲编排测试，并在输出目录实际加载 DLL。设置 `CLOUDY_RENDER_TEST=1` 后重新构建，还会调用 Vulkan 渲染两座舞台和地屏近景，在 `build\windows-captures` 中保存检查图。CI 在提供 SwiftShader 的 Windows 主机上可用软件 Vulkan 执行此项检查。

## 源码与许可

- [播放器补丁](../cloudy-mac/cloudy.patch)、[编排与界面](../cloudy-mac/overlay)、[模型、镜头和材质](../cloudy-mac/native)由两个桌面平台共用。准备脚本排除 Mac 专用的 `surface_darwin.go`，仅在临时目录调整共享 Go 文件的平台后缀。
- `surface_windows.go` 管理窗口缩放、帧队列和渲染线程。`Stage.cpp` 承载 Filament 并将图像交给播放器，`WindowsText.hpp` 使用 GDI 生成歌词、横幅和音箱标识。
- Cloudy 和此修改版使用 [GNU AGPL v3](../cloudy-mac/LICENSE)。Filament 使用 [Apache 2.0](Filament-LICENSE)。
