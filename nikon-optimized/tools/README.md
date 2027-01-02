# PixelTart.exe 界面字节码补丁脚本

这组脚本直接修改官方 PixelTart 1.0.2 `PixelTart.exe` 内嵌 PYZ 中 `studio.ui` / `studio.ui_workspace` 模块的 code object，用于让读取/识别期间窗口三键可用，并修复任务栏自动隐藏时最大化窗口无法呼出任务栏的问题。

> **仅适用于官方 PixelTart 1.0.2（Windows x64）原始 `PixelTart.exe`**（MD5 `7243e1e298d2c5fcbbb3d0250d811d40`）。脚本带有字节码偏移与 code object 断言校验，其他版本 exe 会断言失败而不是写出损坏文件。
>
> 运行环境需为 **Python 3.11.x**（与 exe 内嵌的 Python 3.11 字节码版本、marshal 格式一致，作者使用的是 3.11.9）。

## 执行顺序

脚本中的 `EXE` / `SRC_EXE` 默认写死为作者本机安装路径 `C:/Users/Administrator/AppData/Local/Programs/PixelTart/PixelTart.exe`，使用前改成自己的安装路径；每次操作前先自行备份原 exe。

1. **`patch_nop.py`**（原地修改已安装的 `PixelTart.exe`）
   - 在 `studio.ui.MainWindow._locking` 中找到 `self.top.setEnabled(not value)` 的字节码序列，等长替换为 `NOP`。
   - 作用：切图加载禁用界面时不再把整个自绘标题栏（含最小化/最大化/关闭）一起禁用。
   - 首次运行会在同目录生成 `PixelTart.exe.bak_nop` 备份；已打过补丁的 exe 再次运行会因找不到原始序列而失败。

2. **`apply_nonrude.py`**（原地修改已安装的 `PixelTart.exe`）
   - 用法：`python apply_nonrude.py src_final.py`
   - 用 `src_final.py` 中 `WindowTitle._fit_actions` 的源码重新编译并替换 `studio.ui_workspace` 中的同名方法；新方法保留原按钮宽度与排布逻辑，并在末尾追加：
     ```python
     _u.SetPropW(ctypes.c_void_p(int(self.win.winId())), 'NonRudeHWND', ctypes.c_void_p(1))
     ```
   - 作用：在窗口首次显示前声明「绝非全屏窗口」，使任务栏自动隐藏 + 窗口最大化时仍可通过屏幕底边呼出任务栏。
   - 该函数位于 `WindowTitle.__init__` 末尾、`win.showMaximized()` 之前，能保证在窗口显示前写入属性。
   - 替换后 PYZ 会重新压缩并更新 TOC 偏移（仍在原 PYZ 槽位长度内）。

3. **`patch_controls.py`**（读取已安装的 `PixelTart.exe`，写出新 exe）
   - 用法：`python patch_controls.py <输出路径.exe>`
   - 在 `studio.ui.MainWindow._select` 中：
     - 把 `controls` 元组里首个 `self.top` 改为 `None`（字节偏移 954 处 `LOAD_CONST None` + 后续 NOP）；
     - 把 `_read_controls` 的 `<listcomp>` 替换为 `[w for w in xs if w is not None and w.isEnabled()]`，使 `None` 不会进入 `_read_controls`。
   - 在 `studio.ui.MainWindow.closeEvent` 中：
     - 把偏移 162 处的 `POP_JUMP_FORWARD_IF_FALSE 43` 改为 `JUMP_FORWARD 43`，跳过 `self.busy` 守卫，使读取/识别期间点击关闭立即关闭窗口（后续未保存确认等逻辑保持不变）。
   - 脚本内置校验：替换后重新反汇编确认 `_select`、`<listcomp>`、`closeEvent` 的修改生效，再重建 PYZ 写入输出文件。
   - 运行完成后把输出文件覆盖回安装目录的 `PixelTart.exe`。

## 结果校验

最终 `PixelTart.exe`（三步全部完成后）：

- 大小：7,578,793 字节
- MD5：`d21feda7231256e34a428e07ed126952`
- SHA-256：`b8a55c49d81a8f3e6e0e7d5e6eee1e3aa9c911a3bb987b51e4bcdadf310ecc06`

注意：由于脚本依赖 zlib 压缩结果，不同 Python/zlib 构建可能产生不同压缩字节，因而 MD5 可能不同；功能校验以脚本内断言与运行表现为准。若需与仓库成品逐字节一致，请使用 `binary/PixelTart.exe`。
