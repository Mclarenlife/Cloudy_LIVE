# Cloudy 现场 · macOS

本目录在 [Cloudy dbc1082](https://github.com/nya-owo/cloudy/tree/dbc108249d9fa4986c467bfce9d77cf30b5b0931) 上构建修改版播放器，与原版使用相同的单实例名称。退出原版后，打开构建出的 Cloudy，播放一首歌，在播放页按 ⌘4。播客沿用原有标签。

## 构建和测试

在原生 arm64 终端、macOS 14 及以上版本和 Xcode 命令行工具环境下，从仓库根目录运行以下命令。

```sh
bash cloudy-mac/build.sh --test
open build/Cloudy.app
```

脚本把依赖放在 `build/cloudy-tools`，按提交号读取上游源码，再在临时目录应用补丁。它检查 Go 1.27.5 和 Filament 1.82.0 的下载摘要。可将 `CLOUDY_SOURCE` 设为包含基线提交的本地上游 Git 仓库绝对路径，将 `FILAMENT_SDK` 设为已解压的相同版本 SDK 绝对路径。脚本只读取该提交的文件。Go 模块依赖由 go.sum 校验。

加上 `--test` 会执行 `go vet ./internal/...` 并重复运行播放页相关测试。测试覆盖键盘切换、两种窗口尺寸、深浅外观、现场设置和回到原曲。日常重新构建可省略该参数。应用采用临时签名，未公证。构建脚本仅替换项目中的 `build/Cloudy.app`。手动检查更新会打开本目录，避免上游二进制文件覆盖改动。

## 现场如何工作

- `cloudy.patch` 在原生播放页插入标签，并复用底栏、播放队列和音频分析。与原版可能共用设置和账户数据。安装包用独立的 Bundle ID，未注册原版的 cloudy 链接。
- `overlay/ui_concert_darwin.go` 将播放器时间、频段、拍点和波形变化传给本地动态库。节拍估计不足时使用 108 BPM 推动镜头。自动导播每 16 拍换景，可手动选择舞台正面、内场前排、高空摇臂、俯瞰全场或环绕中心台。系统减少动态效果或应用动效设置可能限制镜头移动。
- `native/Stage.mm` 以 NSView 和 CAMetalLayer 承载 Filament。切出现场后停止绘制，约三秒后释放引擎。节能、标准、精细档的渲染长边上限分别为 1280、1600、2160 像素，目标帧率为 24、30、30。
- `native/Arena.hpp` 生成看台、观众、舞台和金属雕塑。`native/Show.hpp` 负责镜头和灯组。`stage.mat` 与 `air.mat` 由 matc 编译，采用面向镜头的光束、雾片和泛光模拟空气散射。观众为程序生成的简化模型。未包含参考视频、音乐或 UE5 资产。

## 许可

Cloudy 上游及本目录的修改版按 [GNU AGPL v3](LICENSE) 发布。构建所用的 [Filament 1.82.0](https://github.com/google/filament/releases/tag/v1.82.0) 采用 Apache 2.0 许可。应用资源目录包含两份许可及来源说明。
