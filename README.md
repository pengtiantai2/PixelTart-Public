# 像素蛋挞 PixelTart

像素蛋挞是一款面向人像、写真和 Cosplay 的桌面修图软件。可以在同一个工作区选片、调色、精修、二次打光和批量导出，并保存可继续编辑的 PXDT 工程。

[主页](https://pengtiantai2.github.io/PixelTart-Public/) · [1.0.0 发行说明](https://github.com/pengtiantai2/PixelTart-Public/releases/tag/v1.0.0) · [安装与校验](docs/DOWNLOADS.md) · [上手指南](docs/QUICK-START.md) · [开发记录](docs/DEVLOG.md) · [验证报告](docs/VALIDATION.md) · [技术概览](docs/ARCHITECTURE.md)

## 下载 1.0.0

| 平台 | 直接下载 | 使用说明 |
| --- | --- | --- |
| Windows x64 | [安装版 MSI](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.0/PixelTart-1.0.0-win-x64.msi) · [便携版 ZIP](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.0/PixelTart-1.0.0-win-x64.zip) | 日常使用推荐 MSI。便携包需要先完整解压 |
| Mac Apple Silicon | [预览版 DMG](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.0/PixelTart-1.0.0-macOS-arm64-preview.dmg) | macOS 15.5 或以上，暂未做真机启动和公证 |

下载后可核对 [SHA-256 清单](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.0/PixelTart-1.0.0-SHA256SUMS.txt)。Windows 版本尚未商业签名。旧工程请先保存副本。

## 这次重点改了什么

- 改善假发外缘、耳机后方和手臂旁的细丝清理，避免人物和背景对同一个像素重复修复。补强衣服印花保护。本机测了 22 张实拍，人物和背景分别计算，合计耗时的中位数从 0.8.64 的 2.99 秒降至 1.17 秒，不含导入、识别和导出。
- 处理嘴角小瑕疵时沿唇缘找过渡，同时区分唇内高光和皮肤反光。对远侧眼睛、局部遮挡、眉毛和下睫毛分别判断，减少眼妆和头发互相影响。
- 优化脸颈亮度衔接、小窗口下的滑块定位和拖动灯位后的等待。可用 [逐项查询](https://pengtiantai2.github.io/PixelTart-Public/verification.html) 查看本机参数响应、功能对照和已知缺项。

![像素蛋挞工作台和社群联系窗口](docs/assets/workbench-preview.png)

## 修图工作流

- **选片与调色**　从文件夹导入，按评分筛选，调整白平衡、影调、曲线和 HSL。支持主体与背景局部调整，也可按参考图统一组照色彩。
- **人像与 Cosplay 精修**　调整肤质、面部形态和妆容，处理瑕疵、发色和碎发。自动分区支持手工加减，便于修正假发、头饰或浓妆带来的漏选。
- **创意与交付**　在精修底图上用图层和蒙版做二次打光，保存衍生图后可回到精修继续调整。支持按需选择格式、尺寸和 JPEG 大小，也可设定快捷导出。
- **原片对照**　放大到原尺寸检查唇缘、毛孔和发丝。按住画布右下角查看原片，松开回到当前效果。

## 开发者与反馈

像素蛋挞由 **pengtiantai2** 独立开发，重点是解决写真与 Cosplay 修图中常见的选区、皮肤质感与妆发问题，让调色、精修和交付能接在同一套工作流里。

B 站 [**ptt不是ppt_**](https://b23.tv/UcbwgR6) · QQ **1139787663** · [GitHub](https://github.com/pengtiantai2) · [赞赏方式](https://github.com/pengtiantai2/PixelTart-Public/tree/main/remote/assets)

一个人把各类照片和灯光条件反复核对，并不轻松。想一起改进人像算法、桌面开发、实拍测试或文档，欢迎进 QQ 群打个招呼。分享体验或自愿赞赏也都是支持。希望你用得开心。[读开发者来信](docs/DEVELOPER.md) · [读开发手记](docs/FIELD-NOTES.md)

反馈时请附软件版本、系统版本、涉及工具和复现步骤。公开反馈请使用有权分享的截图或裁片，并去除不需要公开的信息。[提交或查看反馈](https://github.com/pengtiantai2/PixelTart-Public/issues)
