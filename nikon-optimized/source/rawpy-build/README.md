# raw_r.dll / _rawpy.pyd 构建说明

`build_omp.py` 与 `build_pyd.py` 是从作者本机直接归档的构建脚本，脚本顶部的 `B`（构建根目录）与 `TC`（工具链 bin 目录）是绝对路径，复现前请改成自己的目录布局：

```
<BUILD>/
├── LibRaw-master/        # 解压 LibRaw-Snapshot202611.tar.gz 并覆盖 ../libraw 下的文件
├── rawpy-0.28.0/         # rawpy 0.28.0 源码（PyPI sdist，未修改）
├── py311/                # Python 3.11.9 头文件（Include/、PC/）
├── toolchain/ucrt64/bin/ # MinGW-w64 GCC 16.2（UCRT64）
└── out/                  # 输出目录
```

## 1. `build_omp.py` → `out/omp/raw_r.dll`

- 调用 Cython 把 `rawpy/_rawpy.pyx` 编译为 `_rawpy.cpp`：
  - Cython `CompilationOptions(cplus=True, language_level=3, compile_time_env={'UNAME_SYSNAME': 'Windows'})`
- 用 g++ 编译 `LibRaw-master/src/` 下除 `*_ph.cpp` 外的全部 `.cpp` 并链接为 `raw_r.dll`：
  - `-O2 -shared -fopenmp -DLIBRAW_FORCE_OPENMP -D_USE_MATH_DEFINES -Wno-macro-redefined -static-libgcc -static-libstdc++ -std=c++11`
  - `-I. -Ilibraw -Wl,--export-all-symbols -Wl,--out-implib,libraw_r.dll.a -lws2_32`
- 环境变量 `PATH` 前置工具链 `bin`，确保 `g++` 与 `libgomp` 等 DLL 来自 UCRT64 工具链。
- 运行前需确保 `Cython` 与 `numpy` 已安装在当前 Python 3.11 环境中。

## 2. `build_pyd.py` → `out/_rawpy.cp311-win_amd64.pyd`

- 用同一套 g++ 与 Python 3.11 头文件编译 `_rawpy.cpp`，链接 `out/raw_r.dll` 与 PixelTart 自带的 `_internal/python311.dll`：
  - `-O2 -shared -std=c++11 -DWIN32 -DMS_WIN64 -I<py311>/Include -I<py311>/PC -I<LibRaw> -I<LibRaw>/libraw -I<rawpy> -I<numpy>`
  - `-static-libgcc -static-libstdc++`

## 3. 部署到 PixelTart

把以下 4 个文件复制到 `PixelTart/_internal/rawpy/`：

- `raw_r.dll`（实际生成的最终 DLL；本仓库 `binary/_internal/rawpy/raw_r.dll` 为已部署版本）
- `_rawpy.cp311-win_amd64.pyd`（`out/_rawpy.cp311-win_amd64.pyd`）
- `libgomp-1.dll`、`libwinpthread-1.dll`（来自 UCRT64 工具链）

## 许可

- LibRaw：LGPL 2.1 / CDDL 1.0
- rawpy：MIT
- 本目录脚本为构建辅助脚本，随本分支一并提供，无额外担保。
