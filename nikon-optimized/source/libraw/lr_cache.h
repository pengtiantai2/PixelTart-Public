#pragma once
#include <windows.h>
#ifdef __cplusplus
extern "C" {
#endif
void lr_cache_bind(void* self, const wchar_t* path);
int  lr_cache_raw_get(void* self, int rw, int rh, void* dst);
void lr_cache_raw_put(void* self, int rw, int rh, const void* src);
unsigned long long lr_cache_params_hash(const void* params);
void lr_cache_set_ph(void* self, unsigned long long ph);
unsigned long long lr_cache_get_ph(void* self);
int  lr_cache_proc_get(void* self, unsigned long long ph, void** out_image,
                       int* iw, int* ih, int* sw, int* sh, int* flip,
                       void* curve_out, int* colors, unsigned int* flags);
void lr_cache_proc_put(void* self, unsigned long long ph, const void* image,
                       int iw, int ih, int sw, int sh, int flip,
                       const void* curve, int colors, unsigned int flags);
/* full libraw_processed_image_t (header + data) cache; returns malloc'd copy */
void* lr_cache_mem_get(void* self, unsigned long long ph);
void lr_cache_mem_put(void* self, unsigned long long ph, const void* img);
void lr_cache_set_params(const void* params);
void lr_cache_schedule_prefetch(const wchar_t* path);
void lr_cache_foreground_enter(void);
void lr_cache_foreground_leave(void);
void lr_cache_forget(void* self);
#ifdef __cplusplus
}
struct LrCacheForegroundScope {
    LrCacheForegroundScope() { lr_cache_foreground_enter(); }
    ~LrCacheForegroundScope() { lr_cache_foreground_leave(); }
    LrCacheForegroundScope(const LrCacheForegroundScope&) = delete;
    LrCacheForegroundScope& operator=(const LrCacheForegroundScope&) = delete;
};
#endif
