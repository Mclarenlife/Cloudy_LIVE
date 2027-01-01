# Cloudy LIVE

## Windows 和 macOS · Cloudy 内置「现场」

**Windows 10/11 x64**　从 [GitHub Actions](https://github.com/Mclarenlife/Cloudy_LIVE/actions/workflows/windows.yml?query=branch%3Amain) 最近一次成功的构建中下载 `Cloudy-Windows-x64`。完整解压后运行 `Cloudy.exe`，需要支持 Vulkan 的显卡驱动。详见 [Windows 使用和编译说明](cloudy-windows/README.md)。

**macOS 14+**　适用于 Apple Silicon，使用 Metal 渲染。详见 [macOS 构建说明](cloudy-mac/README.md)。下方实机截图来自 macOS。

在 [Cloudy](https://github.com/nya-owo/cloudy) 播放歌曲，展开播放页，在「分析」右边点「现场」，也可以按 Ctrl+4（Mac 上按 ⌘4）。原播放器负责播放、切歌和定位。Filament 在同一窗口里绘制演唱会，直接读取播放器的频谱和播放进度。无需单独启动服务、安装桥接模块或授权系统录音。

![中央银色机械雕塑、歌曲横幅与左右双语副屏，Metal 实机截图，歌词为排版样例](docs/concert-lyrics.png)

「现场设置 → 场景」可以在默认的「延伸舞台」与「环形舞台」之间切换，选择会随设置保存。要看下图的效果，切换到环形舞台，选择「机位 → 舞台正面」和「巨幕 → 金色光幕」，关闭「巨幕歌词」。倒锥屏上沿的环形横幅在四个方向显示歌名与歌手。内场和看台的观众都面向圆心，挥动的应援棒随音乐变色。

![环形舞台的倒锥巨幕、发光台座和悬挂音箱，Metal 实机截图](docs/concert-round.png)

切换到「机位 → 乐队近景」可以从斜上方看清乐手脚下的圆形地屏。地屏沿用巨幕的背景和配色，叠加旋转的光带和随鼓点向外扩散的光环。选择「金色光幕」时，地屏也会保持动态。

![乐队近景下的动态圆形地屏，Metal 实机截图](docs/concert-floor.png)

歌曲打开后，Cloudy 在本地后台分析整首已可读取的音频。在「现场设置 → 演出编排」查看估计的段落，点选可跳转。音频尚未全部就绪时先跟随实时频谱。

- 默认配色「跟随封面」，从当前歌曲的封面提取主色和辅助色。黑白封面用银灰，无图时回退至音频选色。
- 延伸舞台中央是一整块主屏，两侧各一块副屏。主屏上方的横幅显示歌名，两侧副屏上方显示歌手。横幅独立于歌词开关，随当前曲目更新。
- 延伸舞台主屏持续播放舞美，副屏默认显示同步歌词。在「歌词」页开启翻译后，左屏显示原文，右屏显示对应译文。翻译关闭或当前行缺少译文时，两侧显示原文。
- 延伸舞台没有同步歌词、进入歌词间隙或关闭「巨幕歌词」时，副屏显示经调色和柔化处理的封面，无图时显示抽象光影。「底部字幕」可单独开启。
- 延伸舞台顶部桁架装有八盏锥形扫灯，舒缓的曲目会照向观众区，快歌关闭。开场只亮部分射灯，灯组随伴奏逐步加入，副歌和高潮转为主题色。
- 「自动导播」在全场、侧翼、俯瞰、摇臂、乐队和单人特写之间切换。单人特写约 1 到 2 秒，随后回到更宽的画面。有同步歌词时也会切镜，可在「现场设置 → 机位」固定视角。
- 四位原创日摇乐手分布在主舞台上。左侧是右手拨弦的四弦贝斯手和 Aguilar 分体音箱，右侧是六弦吉他手和 Marshall 分体音箱，鼓手在中央后方的高台上。「现场设置 → 机位」新增贝斯近景、吉他近景、鼓手近景和主唱／键盘跟拍。
- 贝斯手与吉他手会点头、摇摆、换步，高潮时会甩头、起跳。主唱在歌词期间保持话筒贴近嘴边，空手随节奏互动。长间奏会放低话筒或向观众举麦。
- 明确标记为纯音乐的曲目会让主唱改弹中央的 61 键舞台电钢琴。无标记时可以在「现场设置 → 主唱」手动选「键盘手」。
- 轻柔段落突然转强时，延伸舞台的台沿和雕塑底座、环形舞台的外圈会喷出火柱，随后烟雾消散。「减弱闪光」可关闭这组特效。
- 在「现场设置 → 巨幕」可选十一种背景，包括激光琴弦、灯墙矩阵、交叉光翼和金色光幕。自动模式在伴奏复杂度平稳时保留当前背景。展开和收起播放页时舞台定格，音乐继续播放，展开完成后恢复到当前播放进度。切到其他标签后停止绘制。

![高潮时琴手起跳，主唱在主舞台上奔跑](docs/concert-band.png)

![纯音乐模式的中央键盘手与舞台电钢琴](docs/concert-keys.png)

## macOS 启动与构建

**启动**　需 Apple Silicon 和 macOS 14 或更高版本。先用 ⌘Q 退出原版，再打开本项目下的 `build/Cloudy.app`。应用标识与原版不同，可能共用 Cloudy 的设置和登录数据。请保留原版，避免同时运行。此构建使用本地签名，未经 Apple 公证。原版程序自动更新已关闭，插件更新保留。

**从源码构建**　安装 Xcode 命令行工具，首次需联网获取 Cloudy、Go、Filament 和依赖。双击 `start.command` 或在项目根目录执行以下命令。此版本仅面向 macOS。

```sh
bash cloudy-mac/build.sh
open build/Cloudy.app
```

[构建说明、验证方法和许可](cloudy-mac/README.md) · [上游基线](https://github.com/nya-owo/cloudy/tree/dbc108249d9fa4986c467bfce9d77cf30b5b0931)

---

## 旧版独立舞台和浏览器版

以下说明仅用于原有 WebGL 舞台。它的快捷键、房间和连接方式与上面的 Windows 和 macOS 内置版分开维护。

![旧版独立舞台](docs/stage.png)

### 旧版 macOS 独立应用

已有应用时，直接双击 `build/Cloudy LIVE.app`，也可以把它拖到「应用程序」。应用使用 Swift、AppKit 和系统 WebKit，内置舞台、试听曲和 Node.js 本机服务。日常播放无需终端或联网。

**从源码构建**　目标系统为 macOS 13 或更高版本。请准备 Xcode 命令行工具、[Node.js 官网](https://nodejs.org/) 的独立 macOS 安装包（22.12+ 或 24）和 pnpm 11。在终端运行以下命令。

```sh
git clone https://github.com/Mclarenlife/Cloudy_LIVE.git
cd Cloudy_LIVE
pnpm install --frozen-lockfile
pnpm run build:mac:standalone
open "build/Cloudy LIVE.app"
```

构建脚本按本机 Node.js 可执行文件包含的架构编译，通用版 Node.js 会生成 Apple Silicon 和 Intel 通用应用。首次构建需要联网获取依赖和匹配版本的 Node.js 许可。构建产物使用本地临时签名，未经过 Apple 公证。修改源码后请退出应用并重新执行 `pnpm run build:mac:standalone`。仓库仅跟踪源码，不提交生成的应用和依赖。

- **本地音乐**　按 ⌘O 多选文件，或拖入舞台。支持的格式由系统 WebKit 决定。⌘L 打开播放列表，⌘, 打开演出设置，⌘1 和 ⌘2 切换机位与配色面板。
- **系统音频**　按 ⌘I，选择「连接 Mac 系统音频」，按系统提示授权。若未能连接，请在「系统设置 → 隐私与安全性」检查屏幕与系统音频录制权限，再重新打开应用。应用通过 ScreenCaptureKit 仅订阅音频，使用 Accelerate 计算三段频谱，不保存录音或采集画面。点击播放栏中央的停止按钮即可断开。
- **一起听**　按 ⌘J 创建房间，用邀请链接在同一台 Mac 的浏览器里加入。应用只监听本机，关闭窗口会停止服务并结束房间。局域网玩法见下方「独立房间」。
- **Cloudy 直连**　仍需运行装有连接模块的独立 Cloudy 客户端。应用优先使用 4177 端口。如果端口被占用，会自动选择空闲端口，此时本地播放和房间仍可用。要恢复直连，请先释放 4177 再重启应用。

### Windows 和浏览器

Windows 本地项目可以双击 `start.cmd` 启动服务，进入 [本机舞台](http://127.0.0.1:4177)。点播放试听原创电子乐 **Afterglow**，或点「添加音乐」多选本地文件。浏览器能解码的格式均可尝试。推荐当前版本的 Edge 或 Chrome。

从 GitHub 克隆后，在 Node.js 22.12+ 或 24 和 pnpm 11 环境下执行以下命令。

```sh
git clone https://github.com/Mclarenlife/Cloudy_LIVE.git
cd Cloudy_LIVE
pnpm install --frozen-lockfile
pnpm run build
pnpm test
pnpm start
```

- **离线单人版**　构建后双击 `dist/Cloudy-LIVE.html`。此文件包含脚本、着色器、图标和试听曲，可以单独复制。房间与 Cloudy 数据连接需要通过服务打开。
- **开发调试**　`pnpm dev` 启动 Vite，供调试前端和本地音乐。需要 WebSocket 或桥接时使用构建后的 `pnpm start`。修改前端后重新构建，刷新浏览器。
- **系统音乐**　从「添加音乐」选择共享系统或标签页音频，在浏览器弹窗中勾选共享音频。浏览器需要授权屏幕共享，应用只分析音轨，不读取画面。支持范围依系统和浏览器而定。可在来源播放器或浏览器端停止共享。

## 观看和控制

| 操作 | 功能 |
| --- | --- |
| 点击右下角 BPM | 查看估算的音乐特征、能量波形和段落，点击段落跳转 |
| 左下角运镜菜单 | 自动导播或全景、左右摇臂、高空、前排、环绕六个机位 |
| 智能配色 | 自动跟随音色，或手动选定色相 |
| 齿轮 | 画质、帧率、观众密度、激光粒子、亮度脉冲和镜头震动 |
| 空格、左右方向键、M | 播放或暂停、前后跳 5 秒、静音 |
| F、H | 全屏、沉浸模式。点击画面可以恢复控制栏 |

WebGL 2 默认请求高性能渲染设备，实际使用的 GPU 由浏览器和操作系统决定。节能、标准、高画质分别最多绘制 1,200、4,400、10,000 名背景观众。画质同时影响分辨率与粒子数量。切到后台停止绘制，音频继续播放。WebGL 2 不可用时自动回退至二维画面。对闪光或镜头运动敏感时，可关闭亮度脉冲和激光，选择固定机位。

## 旧版独立舞台接入 Cloudy

当前适配 [Cloudy 源码版本 dbc1082](https://github.com/nya-owo/cloudy/tree/dbc108249d9fa4986c467bfce9d77cf30b5b0931)。上游的音源插件接口没有提供播放频谱订阅，因此这里提供可选的 Go 源码连接模块。安装模块要重新编译客户端。使用系统音频入口则无需修改 Cloudy。

1. 先打开旧版独立 Mac 应用或在 Windows 运行 `start.cmd`，确保 Live 在本机 4177 端口运行。
2. 在带连接模块的 Cloudy 客户端中设置 `CLOUDY_LIVE=1` 启动并播放音乐。Windows 本地已有编译版时可双击 `cloudy.cmd`。已启动的其他客户端不一定带有连接模块。只运行一个客户端以避免争用。
3. 在舞台点「添加音乐 → 连接 Cloudy 播放器」。此时在 Cloudy 控制播放，网页只读数据。若已加入 Cloudy 一起听房间，可从「一起听」或观众席名牌查看成员昵称和座位。点「从这个座位观看」切换视角。
4. 断开连接可回到独立播放。退出此客户端即可停止本地数据发送。普通启动未设置 `CLOUDY_LIVE=1` 时模块不工作。

### 自行编译可选 Windows 客户端

需要 Git、Node.js 和 Go 1.27.5。在本项目根目录的 PowerShell 中运行。下面的命令创建独立源码副本，不覆盖已安装的 Cloudy。脚本会检查插入点并拒绝覆盖同名模块。

```powershell
$root = (Get-Location).Path
$src = Join-Path (Split-Path $root) 'cloudy-live-upstream'
git clone https://github.com/nya-owo/cloudy.git $src
git -C $src checkout dbc108249d9fa4986c467bfce9d77cf30b5b0931
node bridge/install.mjs $src
New-Item -ItemType Directory -Force local-player
Copy-Item -Recurse -Force "$src/resources" local-player
Copy-Item "$src/LICENSE" local-player
Push-Location $src
go build -ldflags '-s -w -H=windowsgui' -o "$root/local-player/Cloudy-Live.exe" .
Pop-Location
.\cloudy.cmd
```

上游 Cloudy 使用 AGPL-3.0。客户端二进制和上游源码不提交到本仓库。连接模块在主线程读取当前曲名、曲目标识、播放状态、时间、时长、24 段频谱、可用的 BPM，以及一起听成员的 ID 和昵称。后台每秒最多向 `127.0.0.1:4177/cloudy` 发送 20 帧 JSON。服务只向本机同源的 `/feed` 连接转发。不发送账户凭据、文件路径或音频。请仅在可信电脑上启动此本机服务。

## 独立房间

1. 在服务版点「一起听」，填写昵称后创建房间。在同一台设备上可以打开另一个窗口，用邀请链接或 16 位房间码加入。
2. 在可信局域网内，关闭原服务，运行 `node server.js --lan`。所有人通过房主电脑的局域网地址和 4177 端口访问同一个服务。若房主使用回环地址，分享房间码给其他设备。Cloudy 私有数据入口仍限本机。
3. 房主控制播放与进度。其他成员需要在自己的设备上添加同名、大小相同的文件。内置试听曲可直接同步。每个房间最多 12 位成员，房主退出后由最早加入的剩余成员接管。
4. 点击舞台中的名牌查看昵称、角色与座位，或切换至该座位的视角。背景观众由客户端生成，无对应用户账户。

房间由服务在内存中维护。同步消息含昵称、房间成员标识、曲目文件名和字节数、播放状态与进度。音频留在各自设备上。当前使用 HTTP 和 WebSocket，适用于本机和可信局域网，请勿直接映射至公网。独立房间和 Cloudy 自带的一起听是两个入口。

## 演出如何生成

- `src/score.js` 和 `src/worker.js` 从 10 毫秒能量窗估算节拍、瞬态、低频比重与明亮度，再按相对能量变化标注蓄势、高潮等段落。低于 120 MiB 且不超过 15 分钟的可解码曲目优先整曲分析。较大文件、系统音频及 Cloudy 使用实时数据。
- `src/audio.js` 提取实时 FFT 三频段和突发低频，结合当前播放时间驱动镜头与灯光。房间成员的本地渲染受设备、网络和解码器影响，可能有少量偏差。
- `src/stage.js`、`src/visual.js` 与 `src/crowd.js` 实现程序化舞台、动态山景日落巨幕、光束、激光、雾、反射、粒子和实例化观众。用歌曲特征和播放位置计算灯组运动与机位。当前共用一个舞台模型。
- BPM、风格与段落是信号特征估计，可能出现倍速或半速误差。尚未实现语义曲风分类、音轨分离、真实账号主页或关注操作。

## 验证与素材

macOS 可用 `pnpm run test:mac:standalone` 离线验证三段频谱和静音，无需录音权限。

`pnpm run build` 后运行 `pnpm test`，覆盖速度估计、静音、段落与拖动一致性、音色差异、房间状态、桥接数据验证、媒体范围请求、Mac 服务端口冲突与退出清理。浏览器运行画面见上图。

舞台、封面与图标标志为程序绘制。试听曲 Afterglow 使用 OpenAI Sound 生成。渲染采用 Three.js，界面图标来自 Lucide，房间采用 ws。离线文件包含所打包的 Three.js 和 Lucide 许可声明。
