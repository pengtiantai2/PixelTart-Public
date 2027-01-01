# 像素蛋挞 PixelTart

**[↓ 点击下载最新版本](https://pengtiantai2.github.io/PixelTart-Public/#download)**　Windows 安装版、便携版与 Mac 预览版

像素蛋挞是一款面向人像、写真和 Cosplay 的桌面修图软件。可以在同一个工作区选片、调色、精修、二次打光和批量导出，并保存可继续编辑的 PXDT 工程。

[主页](https://pengtiantai2.github.io/PixelTart-Public/) · [1.0.2 发行说明](https://github.com/pengtiantai2/PixelTart-Public/releases/tag/v1.0.2) · [安装与校验](docs/DOWNLOADS.md) · [上手指南](docs/QUICK-START.md) · [开发记录](docs/DEVLOG.md) · [验证报告](docs/VALIDATION.md) · [技术概览](docs/ARCHITECTURE.md)

## 下载 1.0.2

| 平台 | 直接下载 | 使用说明 |
| --- | --- | --- |
| Windows x64 | [安装版 MSI](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.2/PixelTart-1.0.2-win-x64.msi) · [便携版 ZIP](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.2/PixelTart-1.0.2-win-x64.zip) | 日常使用推荐 MSI。便携包需要先完整解压 |
| Mac Apple Silicon | [预览版 DMG](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.2/PixelTart-1.0.2-macOS-arm64-preview.dmg) | macOS 15.5 或以上，暂未做真机启动和公证 |

下载后可核对 [SHA-256 清单](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.2/PixelTart-1.0.2-SHA256SUMS.txt)。Windows 版本尚未商业签名。旧工程请先保存副本。

## 换一种语言，接着修这张照片

打开主菜单的 **界面语言 / Language**，可直接选择 **简体中文、繁體中文、English、日本語、한국어**。也可以在「首选项」右上角选择后点「保存设置」。软件会记住选择。调整中的照片、参数和撤销历史都会保留。

[切换语言图解 · Language guide · 言語設定 · 언어 설정](docs/LANGUAGES.md)

- 在搜索框中输入当前界面语言或简体中文工具名，都能定位到对应功能。
- 公告里的「点击下载最新版本」会打开官方下载区，由你选择安装包。
- 本次沿用 1.0.1 的修图算法。五种语言下导出的同一份测试工程都与旧版 PNG 完全一致。[查看本轮验证](docs/VALIDATION.md)

## 上一版 1.0.1 的人像更新

- **祛碎发**　原生 RAW 下重新检查假发外的大束弧线、耳机后面的交叉亮丝和手臂旁的断丝。沿原片轮廓收尾，减少硬切和锯齿，同时保护主发束、肩带和衣物纹理。
- **画布放大**　修正发丝在 120%、150% 等倍率下出现的显示台阶。100% 保留原片采样，导出不受画布缩放影响。
- **眼部定位**　刘海挡住上眼睑时，会复查露出的虹膜和眼角。已修过的照片可选中漏检的一侧，点「重新识别这只眼」。保留另一只眼的定位和原有调整，支持撤销。
- **眼白**　分别判断内外眼角的亮度，避开虹膜、下眼睑和细发。强遮挡、极暗眼睛和衣料上的低反光细丝仍可能漏检，建议放大到 100% 对照。

**从旧工程升级**　建议先另存 PXDT。旧工程已经使用的去碎发参数会保留原有成片。到「人像 → 头发调整 → 祛碎发」点「应用新版」即可保留原来的强度并重新计算。新图点「一键净发」可以同时处理人物和背景，之后可分别调整。

![像素蛋挞工作台和社群联系窗口](docs/assets/workbench-preview.png)

## 修图工作流

- **选片与调色**　从文件夹导入，按评分筛选，调整白平衡、影调、曲线和 HSL。支持主体与背景局部调整，也可按参考图统一组照色彩。
- **人像与 Cosplay 精修**　调整肤质、面部形态和妆容，处理瑕疵、发色和碎发。自动分区支持手工加减，便于修正假发、头饰或浓妆带来的漏选。
- **创意与交付**　在精修底图上用图层和蒙版做二次打光，保存衍生图后可回到精修继续调整。支持按需选择格式、尺寸和 JPEG 大小，也可设定快捷导出。
- **原片对照**　放大到原尺寸检查唇缘、毛孔和发丝。按住画布右下角查看原片，松开回到当前效果。

## 开发者与反馈

像素蛋挞由 **pengtiantai2** 独立开发，重点是解决写真与 Cosplay 修图中常见的选区、皮肤质感与妆发问题，让调色、精修和交付能接在同一套工作流里。

B 站 [**ptt不是ppt_**](https://b23.tv/UcbwgR6) · [X / Twitter @Horshark_PTT](https://x.com/Horshark_PTT) · QQ **1139787663** · [GitHub](https://github.com/pengtiantai2) · [赞赏方式](https://github.com/pengtiantai2/PixelTart-Public/tree/main/remote/assets)

一个人把各类照片和灯光条件反复核对，并不轻松。想一起改进人像算法、桌面开发、实拍测试或文档，欢迎进 QQ 群打个招呼。分享体验或自愿赞赏也都是支持。希望你用得开心。[读开发者来信](docs/DEVELOPER.md) · [读开发手记](docs/FIELD-NOTES.md)

反馈时请附软件版本、系统版本、涉及工具和复现步骤。公开反馈请使用有权分享的截图或裁片，并去除不需要公开的信息。[提交或查看反馈](https://github.com/pengtiantai2/PixelTart-Public/issues)
