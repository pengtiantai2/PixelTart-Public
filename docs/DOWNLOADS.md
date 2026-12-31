# 下载、安装与校验

[0.8.63 V1 预发布页](https://github.com/pengtiantai2/PixelTart-Public/releases/tag/v0.8.63) · [全部版本](https://github.com/pengtiantai2/PixelTart-Public/releases) · [官方主页](https://pengtiantai2.github.io/PixelTart-Public/)

## 0.8.63 文件

| 系统 | 文件 | 用法 |
| --- | --- | --- |
| Windows x64 | `PixelTart-0.8.63-win-x64.msi` | 下载后按安装向导操作 |
| Windows x64 | `PixelTart-0.8.63-win-x64.zip` | 完整解压到一个文件夹，再运行其中的 PixelTart |
| macOS 15.5+，Apple Silicon | `PixelTart-0.8.63-macOS-arm64-preview.dmg` | 下载后打开 DMG，将应用拖到「应用程序」。此版本为预览，实机启动与公证待完成 |
| SHA-256 | `PixelTart-0.8.63-SHA256SUMS.txt` | 从同一发布页下载，与安装包的散列值核对 |

在发布页展开 **Assets**，点击相应的文件名下载。各平台的包体、签名和实机验证状态以该页的发布说明为准。

## 核对文件

在下载目录运行对应命令，把输出的散列值与同名文件在 SHA-256 清单里的记录逐字对照。

Windows PowerShell

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath '.\PixelTart-0.8.63-win-x64.msi'
```

macOS 终端

```sh
shasum -a 256 PixelTart-0.8.63-macOS-arm64-preview.dmg
```

建议保留原片和工程副本，用少量照片试用预览版。安装后可以先导入一张照片，拖动一个常用滑块，再导出一份新文件检查预览与成片。需要继续修改时，记得保存 PXDT 工程。

[使用中的问题与建议](https://github.com/pengtiantai2/PixelTart-Public/issues) · [验证报告](VALIDATION.md)
