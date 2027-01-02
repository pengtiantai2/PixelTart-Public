# PixelTart 尼康优化版（nikon-optimized）

非官方修改版，基于 **PixelTart 1.0.2（Windows x64）** 制作。核心目标：让像素蛋挞原生直读尼康 **HE / HE★ 高效率压缩 NEF**，同时解决大尺寸 RAW 解码慢、切图卡顿、读取/识别期间窗口控制失效、任务栏自动隐藏时无法呼出任务栏等问题。

- 上游项目：[pengtiantai2/PixelTart-Public](https://github.com/pengtiantai2/PixelTart-Public)
- 本分支：[Drh-cloud/PixelTart-Public · nikon-optimized](https://github.com/Drh-cloud/PixelTart-Public/tree/nikon-optimized)
- 适用平台：Windows 10 / 11 x64
- 运行基线：PixelTart 1.0.2 + rawpy 0.28.0 + LibRaw Snapshot202611（0.23.0）

> 本分支是个人维护的第三方修改版，不是官方发行版。像素蛋挞软件本身由 pengtiantai2 独立开发，版权归原作者所有；LibRaw 采用 LGPL 2.1 / CDDL 1.0 双许可，rawpy 为 MIT 许可。

---

## 一、这个版本改了什么

### 1. 尼康 HE / HE★ 压缩 NEF 原生直读

- 官方 1.0.2 内置的 `_internal/rawpy/raw_r.dll` 来自 LibRaw 0.22.2，遇到尼康 Z 8 / Z 9 等机型的 HE / HE★ 压缩 NEF 会报错：
  「当前解码器无法读取尼康高效率 HE / HE★ 压缩。请用尼康 NX Studio 导出原尺寸 16 位 TIFF 后导入。」
- 本版用 **rawpy 0.28.0 + LibRaw Snapshot202611（0.23.0）** 重新编译了 `raw_r.dll` 与 `_rawpy.cp311-win_amd64.pyd`，启用其中的 `src/decoders/nikonhe.cpp` 解码路径，直接打开 HE / HE★ NEF，不再需要 Adobe DNG Converter 或 NX Studio 中转；同时也获得新版 LibRaw 新增的相机与格式支持。
- 实测样本：NIKON Z 8，8256×5504，固件 03.10，`DRH_0485.NEF` 直接打开成功，状态栏显示「RAW · 8256 × 5504」，精修界面与 AI 人像识别正常，无报错。
- 测试环境：Ryzen 7 5800H（8 核 16 线程）+ 42 GB 内存 + RTX 3060 Laptop，Windows 11（build 26300）。

### 2. OpenMP 多线程解码

- 原版 `raw_r.dll` 用单线程解码；新版在编译时加入 `-fopenmp -DLIBRAW_FORCE_OPENMP`（非 MSVC 工具链下，LibRaw 默认 `#undef LIBRAW_USE_OPENMP`，必须强制打开），并随包附带 `libgomp-1.dll`、`libwinpthread-1.dll`。
- 实测 `DRH_0485.NEF`（8280×5520，8 位输出）：

| 阶段 | 单线程 | 12 线程 |
| --- | ---: | ---: |
| open | 3 ms | 3 ms |
| unpack | 1088 ms | 223 ms |
| dcraw_process | 3069 ms | 853 ms |
| dcraw_make_mem_image | 130 ms | 110 ms |
| **合计** | **4290 ms** | **1189 ms** |

  约 **3.6 倍**提速，12 线程与 16 线程基本持平。
- 说明：LibRaw 本身没有 GPU（CUDA / OpenCL）RAW 解码路径，这里的加速全部来自 CPU 多线程；显卡不参与 RAW 解码。

### 3. 三级 LRU 缓存 + 后台预取（缓存命中时切图约 0.2–0.3 秒）

在 LibRaw 内部挂接运行时缓存（`source/libraw/src/utils/lr_cache.cpp`），不改动 rawpy 与 PixelTart 的调用接口：

- **raw 缓存**：`unpack()` 解出的 Bayer 原始数据，再次打开同一文件时直接跳过 `load_raw`。
- **处理结果缓存**：`dcraw_process()` 的结果（16 位图像、曲线、尺寸/翻转/颜色数/进度标志），按**输出参数哈希**区分，参数不同自动不命中。
- **mem 缓存**：`dcraw_make_mem_image()` 的完整 `libraw_processed_image_t` 输出。

实现要点：

- 缓存键 = 规范化路径 + 文件大小 + 修改时间；文件被改写后旧缓存自动失效。
- 按最近使用时间戳做 LRU 淘汰，同时受**条目数**与**总字节数**双重上限约束。
  - 条目数：环境变量 `PIXELTART_RAWCACHE`，默认 `3`，范围 `0–32`（`0` 完全关闭缓存）。
  - 总字节：环境变量 `PIXELTART_RAWCACHE_MB`，默认 `3072`（3 GB），`0` 表示不限制。
- 并发安全：只用一把临界区保护索引，所有大块内存的分配、拷贝、释放都在锁外完成，锁内不做百 MB 级拷贝。
- 后台预取：每次 `dcraw_process()` 落缓存后，唤醒一个 `THREAD_PRIORITY_IDLE` 优先级的后台线程，按文件名排序预取同目录**下一张** RAW；预取固定 4 个 OpenMP 线程，并带线程内防递归标记；前台正在解码（`LrCacheForegroundScope`）时预取线程会让出，避免抢占用户正在等待的切图。

### 4. 界面与窗口修复（对 `PixelTart.exe` 内嵌 PYZ 的字节码补丁）

- **切图加载时顶栏不再整体变灰**：`studio.ui.MainWindow._locking` 中 `self.top.setEnabled(not value)` 调用被 NOP（等长替换，不改变其它逻辑）。
- **「读取与识别中…」期间右上角三键可用**：
  - `studio.ui.MainWindow._select` 不再把 `self.top` 加入待禁用的 `_read_controls`，并把 `_read_controls` 的列表推导改为 `[w for w in xs if w is not None and w.isEnabled()]`；
  - `studio.ui.MainWindow.closeEvent` 跳过 `self.busy` 守卫，读取/识别期间点关闭会立即关闭窗口（仍保留未保存工程确认等后续逻辑）。
- **任务栏自动隐藏 + 窗口最大化时无法呼出任务栏**：
  - 根因：无边框最大化窗口客户区占满整屏，被 Windows 任务栏判为全屏窗口，`Shell_TrayWnd` 被降到其下方，底部 2px 热区被盖住；
  - 修复：在 `studio.ui_workspace.WindowTitle._fit_actions` 中调用 `SetPropW(hwnd, "NonRudeHWND", 1)`，在窗口首次显示前声明「绝非全屏窗口」。
- 验证（2560×1440、150% 缩放、系统任务栏自动隐藏）：
  - 切图加载中/识别中点击最小化 → 立即最小化；点击最大化/还原 → 在 2560×1440 与 2070×1313 间即时切换；点击关闭 → 窗口立即消失；
  - 最大化状态下鼠标移到屏幕底边任意位置均可呼出任务栏，移开后自动收回；
  - 普通任务栏（关闭自动隐藏）场景不受影响。

---

## 二、目录结构

```
nikon-optimized/
├── README.md                        本文件
├── binary/                          可直接覆盖的成品文件
│   ├── PixelTart.exe                已集成界面修复的 1.0.2 主程序
│   ├── SHA256SUMS.txt
│   └── _internal/rawpy/
│       ├── raw_r.dll                LibRaw 0.23.0 Snapshot202611 + OpenMP + LRU 缓存
│       ├── _rawpy.cp311-win_amd64.pyd
│       ├── libgomp-1.dll
│       └── libwinpthread-1.dll
├── source/
│   ├── libraw/                      相对 LibRaw Snapshot202611 的覆盖式源码
│   │   ├── LibRaw-Snapshot202611.tar.gz   上游原始源码包
│   │   ├── OVERLAY.md               覆盖清单与差异说明
│   │   ├── lr_cache.h / lr_trace.h
│   │   ├── internal/lr_cache.h / internal/lr_trace.h
│   │   └── src/...                  6 个被修改的 LibRaw 源文件 + 新增 lr_cache.cpp
│   └── rawpy-build/                 raw_r.dll / _rawpy.pyd 构建脚本与说明
└── tools/                           PixelTart.exe 界面补丁脚本与说明
    ├── patch_nop.py
    ├── apply_nonrude.py
    ├── src_final.py
    ├── patch_controls.py
    └── README.md
```

---

## 三、安装与回滚

### 安装（在官方 1.0.2 基础上覆盖，仅 5 个文件）

1. 安装官方 **PixelTart 1.0.2 Windows x64**（MSI 或便携 ZIP 均可），并完全退出 PixelTart（含托盘图标）。
2. 进入 `binary/`，把 `PixelTart.exe` 复制到 PixelTart 安装目录（默认 `%LOCALAPPDATA%\Programs\PixelTart\`），覆盖原文件。
3. 把 `binary/_internal/rawpy/` 下的 4 个文件复制到安装目录的 `_internal\rawpy\`，覆盖同名文件。
4. 重新启动 PixelTart，标题栏版本仍显示「像素蛋挞 · 1.0.2」，但解码与界面行为已是优化版。

> 覆盖前建议先把原 `PixelTart.exe`、`_internal\rawpy\raw_r.dll`、`_internal\rawpy\_rawpy.cp311-win_amd64.pyd` 备份到别处。
> 本版不会修改 `_internal` 下的其它文件，不写注册表，也不改动用户配置与工程文件。

### 回滚

把备份的原文件覆盖回去即可；或重新安装官方 1.0.2 MSI。删除新增的 `libgomp-1.dll`、`libwinpthread-1.dll` 不影响原版运行。

### 快速自检

- 打开一张尼康 HE / HE★ 压缩的 `.NEF`，应不再出现「当前解码器无法读取尼康高效率 HE / HE★ 压缩」弹窗。
- 在编辑页切换多张照片：第二次切回已缓存的照片应明显变快；「读取与识别中…」时右上角最小化/最大化/关闭均可点击。
- 文件哈希与本仓库 `binary/SHA256SUMS.txt` 一致。

---

## 四、从源码复现

### 1. LibRaw（`raw_r.dll`）

1. 解压 `source/libraw/LibRaw-Snapshot202611.tar.gz` 得到 `LibRaw-master/`。
2. 用 `source/libraw/` 下的同名文件覆盖（清单见 `source/libraw/OVERLAY.md`）。
3. 按 `source/rawpy-build/build_omp.py` 的命令用 MinGW-w64 GCC 16.2（UCRT64）编译：
   - `-O2 -shared -fopenmp -DLIBRAW_FORCE_OPENMP -D_USE_MATH_DEFINES -static-libgcc -static-libstdc++ -std=c++11`
   - 编译 `src/` 下除 `*_ph.cpp` 以外的全部 `.cpp`，链接 `-lws2_32`
   - 脚本顶部的 `B`（构建根目录）、`TC`（工具链 bin 目录）为作者本机路径，复现时改成自己的路径即可。

### 2. rawpy（`_rawpy.cp311-win_amd64.pyd`）

- 使用 rawpy 0.28.0 源码，Cython 重新生成 `_rawpy.cpp`，`compile_time_env={'UNAME_SYSNAME': 'Windows'}`。
- 链接 `raw_r.dll` 与 PixelTart 自带的 `_internal/python311.dll`（Python 3.11.9 头文件），编译参数 `-O2 -shared -std=c++11 -DWIN32 -DMS_WIN64`，见 `source/rawpy-build/build_pyd.py`。
- rawpy 上游源码未做修改；`_rawpy.pyx` 保持原样。

### 3. 界面字节码补丁（`PixelTart.exe`）

需要与目标 exe 一致的 **Python 3.11** 来编译/序列化 code object。按顺序在官方 1.0.2 原版 exe 上执行（脚本默认读取安装目录路径，详见 `tools/README.md`）：

1. `python tools/patch_nop.py` —— NOP 掉 `_locking` 中禁用顶栏的调用（原地修改，首次运行会生成 `PixelTart.exe.bak_nop`）。
2. `python tools/apply_nonrude.py tools/src_final.py` —— 替换 `WindowTitle._fit_actions`，加入 `NonRudeHWND` 属性设置（原地修改）。
3. `python tools/patch_controls.py PixelTart_patched.exe` —— 生成最终 exe（含 `_select` / `closeEvent` 修复），再覆盖回安装目录的 `PixelTart.exe`。

---

## 五、验证记录

| 项目 | 结果 |
| --- | --- |
| 尼康 Z 8 HE/HE★ NEF 直读（DRH_0485.NEF） | 成功，RAW 8256×5504，编辑、AI 识别正常 |
| 多线程解码（DRH_0485.NEF 8 位） | 单线程 4290 ms → 12 线程 1189 ms（≈3.6×） |
| 缓存命中切图 | 约 0.2–0.3 s |
| 读取/识别中三键 | 最小化立即生效、最大化/还原即时切换、关闭立即销毁窗口 |
| 任务栏自动隐藏 + 最大化 | 底边悬停可呼出任务栏，窗口不遮挡任务栏；还原/最大化/最小化/关闭流程正常 |
| 普通任务栏 | 不受影响 |
| 损坏 NEF | 正常弹出「打开失败·尼康 RAW 文件不完整或已损坏」对话框，不崩溃 |

文件指纹（与 `binary/SHA256SUMS.txt` 一致）：

- 官方 1.0.2 原始 `PixelTart.exe`：MD5 `7243e1e298d2c5fcbbb3d0250d811d40`
- 本版 `PixelTart.exe`：MD5 `d21feda7231256e34a428e07ed126952`，SHA-256 `b8a55c49d81a8f3e6e0e7d5e6eee1e3aa9c911a3bb987b51e4bcdadf310ecc06`
- `raw_r.dll`：SHA-256 `13a823398b824bd14d4370ca5c7c24021802e05ab03fbe30c6f6e499e7df92b8`
- `_rawpy.cp311-win_amd64.pyd`：SHA-256 `69b64ec21df030b3f5d9c003f2d14c7b2a72c22fada0488ff9b54e62a6b74229`

---

## 六、已知限制与注意事项

- 仅适用于 **Windows x64 的 PixelTart 1.0.2**。界面补丁依赖 1.0.2 的具体字节码偏移与 code object 结构，官方升级版本后不能直接套用。
- 在 AI 识别线程仍在运行（TFLite 人像检测耗时约 7–18 秒）时点击关闭：窗口会立即消失，但进程需等后台检测线程收尾后才完全退出（实测最长约 17 秒，期间无窗口、无残留界面）。
- 缓存默认仅保留约 3 张照片；大文件夹中连续翻未缓存的照片时仍按正常解码耗时（多线程约 1.2 秒/张）。可用 `PIXELTART_RAWCACHE` / `PIXELTART_RAWCACHE_MB` 调整。
- LibRaw 无 GPU 解码路径，本版未使用显卡加速 RAW 解码。
- 以下为原版 1.0.2 即存在、本版未改动的行为：系统关闭任务栏自动隐藏时，自绘标题栏的还原/最大化按钮原本可能无响应；任务栏自动隐藏开启时，经还原后再点最大化会出现「占满全屏但 Win32 `IsZoomed=False`」的状态。
- `PixelTart.exe` 未做商业代码签名，SmartScreen 可能仍会提示未知发布者。
- 本分支仅为技术交流与个人备份用途，请勿用于商业分发；若原作者或相关权利方有异议，请删除本分支内容。
