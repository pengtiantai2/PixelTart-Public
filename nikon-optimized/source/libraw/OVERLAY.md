# LibRaw 覆盖源码（相对 Snapshot202611 / 0.23.0）

本目录只包含相对上游 LibRaw 的**修改与新增文件**，按原相对路径摆放。解压 `LibRaw-Snapshot202611.tar.gz` 后，把本目录（除本说明与压缩包外）的文件覆盖到 `LibRaw-master/` 即可得到编译 `raw_r.dll` 所用的完整源码。

- 上游版本：LibRaw Snapshot202611，`libraw_version.h` 报告 `0.23.0`
- 许可：LGPL 2.1 / CDDL 1.0（沿用上游）
- 注意：上游原始文件为 CRLF，本目录修改后的文件为 LF；直接 `diff` 会有整文件换行差异，比较时请忽略行尾（如 `git diff --ignore-cr-at-eol` 或 `diff --strip-trailing-cr`）。

## 新增文件

| 文件 | 说明 |
| --- | --- |
| `lr_cache.h`、`internal/lr_cache.h` | 缓存对外接口（两份内容相同，供不同相对路径的 include 使用） |
| `lr_trace.h`、`internal/lr_trace.h` | 调试计时桩（`LrTrace`），当前源码未实例化，不产生运行时行为 |
| `src/utils/lr_cache.cpp` | 三级 LRU 缓存 + 后台预取实现（约 460 行） |

## 修改文件与挂接点

| 文件 | 修改内容 |
| --- | --- |
| `src/utils/open.cpp` | `open_file` 成功后调用 `lr_cache_bind(this, fname)`，记录 `LibRaw` 实例与规范化路径的绑定 |
| `src/utils/init_close_utils.cpp` | `recycle()` 中调用 `lr_cache_forget(this)`，清理实例绑定的路径与参数哈希 |
| `src/decoders/unpack.cpp` | 加 `LrCacheForegroundScope`；在 `load_raw` 前后调用 `lr_cache_raw_get` / `lr_cache_raw_put`，命中时跳过 `load_raw` |
| `src/postprocessing/dcraw_process.cpp` | 计算输出参数哈希 `lr_cache_params_hash` 并登记；开头查 `lr_cache_proc_get`，命中直接恢复图像与元数据；加 `LrCacheForegroundScope` |
| `src/postprocessing/mem_image.cpp` | `dcraw_make_mem_image` 查/写 `lr_cache_mem_get` / `lr_cache_mem_put`，并在结束时 `lr_cache_proc_put` 存入处理结果、触发后台预取 |
| `src/decoders/unpack_thumb.cpp` | 仅新增 `#include "lr_trace.h"`（调试桩，无功能改动） |

## 缓存行为摘要

- 键：规范化路径 + 文件大小 + 文件修改时间；文件变化后旧条目自动不再命中。
- 三级缓存：unpack 后的 raw 数据、`dcraw_process` 结果（附带参数哈希）、`dcraw_make_mem_image` 完整输出。
- 容量：条目数由环境变量 `PIXELTART_RAWCACHE` 控制（默认 3，范围 0–32，0 关闭）；总字节由 `PIXELTART_RAWCACHE_MB` 控制（默认 3072 MB）。
- 锁：仅索引用临界区保护；分配/拷贝/销毁都在锁外执行。
- 预取：`dcraw_process` 结果写入后调度后台线程预取同目录按文件名排序的下一张 RAW（4 个 OpenMP 线程、IDLE 优先级，前台解码期间让出）。

## 编译

见 `../rawpy-build/README.md` 与 `build_omp.py`。
