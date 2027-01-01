# 下载、安装与校验

[1.0.2 发布页](https://github.com/pengtiantai2/PixelTart-Public/releases/tag/v1.0.2) · [上手指南](QUICK-START.md) · [全部版本](https://github.com/pengtiantai2/PixelTart-Public/releases) · [官方主页](https://pengtiantai2.github.io/PixelTart-Public/)

## 1.0.2 文件

| 系统 | 文件 | 用法 |
| --- | --- | --- |
| Windows x64 | [PixelTart-1.0.2-win-x64.msi](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.2/PixelTart-1.0.2-win-x64.msi) | 下载后按安装向导操作 |
| Windows x64 | [PixelTart-1.0.2-win-x64.zip](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.2/PixelTart-1.0.2-win-x64.zip) | 完整解压到一个文件夹，再运行其中的 PixelTart |
| macOS 15.5+，Apple Silicon | [PixelTart-1.0.2-macOS-arm64-preview.dmg](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.2/PixelTart-1.0.2-macOS-arm64-preview.dmg) | 下载后打开 DMG，将应用拖到「应用程序」。此版本为预览，实机启动与公证待完成 |
| SHA-256 | [PixelTart-1.0.2-SHA256SUMS.txt](https://github.com/pengtiantai2/PixelTart-Public/releases/download/v1.0.2/PixelTart-1.0.2-SHA256SUMS.txt) | 从同一发布页下载，与安装包的散列值核对 |

在发布页展开 **Assets**，点击相应的文件名下载。各平台的包体、签名和实机验证状态以该页的发布说明为准。

## 安装后切换语言

打开主菜单的 **界面语言 / Language**，或进入「首选项」右上角选择语言并保存。首次使用默认简体中文。[五种语言的操作路径和截图](LANGUAGES.md)

1.0.2 的公告中有「点击下载最新版本」按钮。旧版如没有该按钮，可使用[官方下载区](https://pengtiantai2.github.io/PixelTart-Public/#download)。不要把 GitHub 自动生成的 Source code 当作安装包。

## 开始编辑

**从旧工程升级**　建议先另存 PXDT。旧工程已经使用的去碎发参数会保留原有成片。到「人像 → 头发调整 → 祛碎发」点「应用新版」即可保留原来的强度并重新计算。新图点「一键净发」可以同时处理人物和背景，之后可分别调整。

从文件夹导入几张照片，给留片加星，进入精修。先看人脸定位、皮肤和头发选区，再拉动需要的滑块。按住右下角的原图按钮可以检查变化，松开恢复。需要在下次继续调整时，请另外保存 PXDT 工程。

- 祛痘分项需要先调高「祛斑祛痘」总量。嘴角附近可分别检查祛斑祛痘和祛痣，避免把自然阴影全部抹掉。
- 身体磨皮需要有效的身体皮肤选区。若提示识别不足，用选区工具补画。被遮挡的小腿或瞳孔不一定可以调整。
- 祛碎发可以分开调人物和背景。先观察发束高光与服装缝线，必要时修正选区。染色程度在选定发色后可调。
- 白棚均匀需要能识别的浅色棚纸。关掉白棚后，同一区域的其他调色仍会保留。可用小眼睛逐组暂时隐藏效果。
- 创意里的二次打光会创建工作副本。拖动灯位、结束调整，再保存为新 PNG 回精修。原图和已有工程仍可继续编辑。

## 核对文件

在下载目录运行对应命令，把输出的散列值与同名文件在 SHA-256 清单里的记录逐字对照。

Windows PowerShell

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath '.\PixelTart-1.0.2-win-x64.msi'
```

macOS 终端

```sh
shasum -a 256 PixelTart-1.0.2-macOS-arm64-preview.dmg
```

建议保留原片和工程副本，先用少量照片检查工作流。安装后可以先导入一张照片，拖动一个常用滑块，再导出一份新文件检查预览与成片。需要继续修改时，记得保存 PXDT 工程。

[使用中的问题与建议](https://github.com/pengtiantai2/PixelTart-Public/issues) · [验证报告](VALIDATION.md)
