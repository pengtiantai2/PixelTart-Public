// Multi-threaded RAW decode cache + background prefetch for PixelTart (LibRaw runtime hook).
// Design notes:
//  - One critical section protects only the index (O(1) lookups/inserts). All large memcpy/
//    allocation/free operations happen OUTSIDE the lock using shared_ptr snapshots, so the
//    lock is never held across multi-hundred-MB copies.
//  - Prefetch runs on a dedicated low-priority thread, yields while a foreground decode is
//    active (LrCacheForegroundScope), and never recurses into scheduling itself (tid check).
//  - Cache is bounded by entry count and total bytes (LRU eviction, freed outside the lock).
#include "../../internal/lr_cache.h"
#include "libraw/libraw_types.h"
#include "libraw/libraw.h"
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>
#include <cwchar>
#include <algorithm>
#include <memory>
#include <omp.h>

namespace {

struct Entry {
    std::wstring path;
    unsigned long long fsize = 0, fmtime = 0;
    bool has_raw = false;
    int rw = 0, rh = 0;
    std::shared_ptr<std::vector<unsigned char>> raw;

    bool has_proc = false;
    unsigned long long ph = 0;
    int iw = 0, ih = 0, sw = 0, sh = 0, flip = 0, colors = 0;
    unsigned int flags = 0;
    std::shared_ptr<std::vector<unsigned char>> image;
    std::shared_ptr<std::vector<unsigned char>> curve;

    std::shared_ptr<std::vector<unsigned char>> mem; // libraw_processed_image_t header + data

    unsigned long long stamp = 0;

    size_t bytes() const {
        size_t b = 0;
        if (raw) b += raw->capacity();
        if (image) b += image->capacity();
        if (curve) b += curve->capacity();
        if (mem) b += mem->capacity();
        return b;
    }
};

CRITICAL_SECTION g_cs;
INIT_ONCE g_once = INIT_ONCE_STATIC_INIT;
BOOL CALLBACK cs_init_cb(PINIT_ONCE, PVOID, PVOID*) {
    InitializeCriticalSection(&g_cs);
    return TRUE;
}
inline void ensure_init() {
    InitOnceExecuteOnce(&g_once, cs_init_cb, nullptr, nullptr);
}
struct Guard {
    Guard() { ensure_init(); EnterCriticalSection(&g_cs); }
    ~Guard() { LeaveCriticalSection(&g_cs); }
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;
};

std::vector<Entry> g_entries;
std::vector<std::pair<void*, std::wstring>> g_bind;
std::vector<std::pair<void*, unsigned long long>> g_ph;
unsigned long long g_clock = 0;

// foreground-decode depth (non-zero while main thread unpack/dcraw_process is running)
volatile LONG g_fg = 0;

int read_env_int(const wchar_t* name, int def, int lo, int hi) {
    wchar_t buf[32];
    DWORD n = GetEnvironmentVariableW(name, buf, 31);
    if (n > 0) {
        int v = _wtoi(buf);
        if (v >= lo && v <= hi) return v;
    }
    return def;
}
int max_entries() {
    static int cached = -1;
    if (cached < 0) cached = read_env_int(L"PIXELTART_RAWCACHE", 3, 0, 32);
    return cached;
}
size_t max_bytes() {
    static size_t cached = 0;
    if (cached == 0) {
        int mb = read_env_int(L"PIXELTART_RAWCACHE_MB", 0, 0, 65536);
        cached = mb > 0 ? (size_t)mb << 20 : (size_t)3 << 30; // default 3 GB budget
    }
    return cached;
}

std::wstring norm_path(const std::wstring& in) {
    std::wstring s = in;
    for (auto& c : s) if (c == L'/') c = L'\\';
    return s;
}
std::wstring path_of_locked(void* self) {
    for (auto& kv : g_bind) if (kv.first == self) return kv.second;
    return std::wstring();
}
std::wstring get_bound_path(void* self) {
    Guard g;
    return path_of_locked(self);
}
bool stat_file(const std::wstring& p, unsigned long long* size, unsigned long long* mtime) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d)) return false;
    *size = ((unsigned long long)d.nFileSizeHigh << 32) | d.nFileSizeLow;
    ULARGE_INTEGER u; u.LowPart = d.ftLastWriteTime.dwLowDateTime; u.HighPart = d.ftLastWriteTime.dwHighDateTime;
    *mtime = u.QuadPart;
    return true;
}
Entry* find_entry_locked(const std::wstring& p, unsigned long long sz, unsigned long long mt) {
    for (auto& e : g_entries) if (e.path == p && e.fsize == sz && e.fmtime == mt) return &e;
    return nullptr;
}
Entry& push_entry_locked(const std::wstring& p, unsigned long long sz, unsigned long long mt) {
    Entry ne; ne.path = p; ne.fsize = sz; ne.fmtime = mt; ne.stamp = ++g_clock;
    g_entries.push_back(std::move(ne));
    return g_entries.back();
}
// caller holds lock; moves surplus entries into `trash` (destroyed by caller outside the lock)
void trim_locked(std::vector<Entry>& trash) {
    int cap = max_entries();
    size_t budget = max_bytes();
    while (g_entries.size() > 1) {
        size_t total = 0;
        for (auto& e : g_entries) total += e.bytes();
        bool over = (cap > 0 && (int)g_entries.size() > cap) || (budget > 0 && total > budget);
        if (!over) break;
        size_t oldest = 0;
        for (size_t i = 1; i < g_entries.size(); ++i)
            if (g_entries[i].stamp < g_entries[oldest].stamp) oldest = i;
        trash.push_back(std::move(g_entries[oldest]));
        g_entries.erase(g_entries.begin() + oldest);
    }
}

} // namespace

extern "C" {

void lr_cache_bind(void* self, const wchar_t* path) {
    if (!self || !path) return;
    std::wstring p = norm_path(std::wstring(path));
    Guard g;
    for (auto& kv : g_bind) if (kv.first == self) { kv.second = p; return; }
    g_bind.push_back({self, p});
}

int lr_cache_raw_get(void* self, int rw, int rh, void* dst) {
    if (!self || !dst || rw <= 0 || rh <= 0) return 0;
    if (max_entries() == 0) return 0;
    std::wstring p = get_bound_path(self);
    if (p.empty()) return 0;
    unsigned long long sz, mt;
    if (!stat_file(p, &sz, &mt)) return 0;
    size_t n = (size_t)rw * (size_t)(rh + 8) * 2;
    std::shared_ptr<std::vector<unsigned char>> sp;
    {
        Guard g;
        Entry* e = find_entry_locked(p, sz, mt);
        if (!e || !e->has_raw || e->rw != rw || e->rh != rh || !e->raw) return 0;
        if (e->raw->size() < n) return 0;
        sp = e->raw;
        e->stamp = ++g_clock;
    }
    memcpy(dst, sp->data(), n);
    return 1;
}

void lr_cache_raw_put(void* self, int rw, int rh, const void* src) {
    if (!self || !src || rw <= 0 || rh <= 0) return;
    if (max_entries() == 0) return;
    std::wstring p = get_bound_path(self);
    if (p.empty()) return;
    unsigned long long sz, mt;
    if (!stat_file(p, &sz, &mt)) return;
    size_t n = (size_t)rw * (size_t)(rh + 8) * 2;
    auto sp = std::make_shared<std::vector<unsigned char>>(n);
    memcpy(sp->data(), src, n);
    std::vector<Entry> trash;
    {
        Guard g;
        Entry* e = find_entry_locked(p, sz, mt);
        if (!e) e = &push_entry_locked(p, sz, mt);
        e->raw = sp; e->rw = rw; e->rh = rh; e->has_raw = true; e->stamp = ++g_clock;
        trim_locked(trash);
    }
}

unsigned long long lr_cache_params_hash(const void* params) {
    if (!params) return 0;
    libraw_output_params_t tmp;
    memcpy(&tmp, params, sizeof(tmp));
    tmp.output_profile = nullptr;
    tmp.camera_profile = nullptr;
    tmp.bad_pixels = nullptr;
    tmp.dark_frame = nullptr;
    const unsigned char* b = (const unsigned char*)&tmp;
    unsigned long long h = 1469598103934665603ULL;
    for (size_t i = 0; i < sizeof(tmp); ++i) { h ^= b[i]; h *= 1099511628211ULL; }
    return h;
}

void lr_cache_set_ph(void* self, unsigned long long ph) {
    if (!self) return;
    Guard g;
    for (auto& kv : g_ph) if (kv.first == self) { kv.second = ph; return; }
    g_ph.push_back({self, ph});
}
unsigned long long lr_cache_get_ph(void* self) {
    if (!self) return 0;
    Guard g;
    for (auto& kv : g_ph) if (kv.first == self) return kv.second;
    return 0;
}

int lr_cache_proc_get(void* self, unsigned long long ph, void** out_image,
                      int* iw, int* ih, int* sw, int* sh, int* flip,
                      void* curve_out, int* colors, unsigned int* flags) {
    if (!self || !out_image) return 0;
    if (max_entries() == 0) return 0;
    std::wstring p = get_bound_path(self);
    if (p.empty()) return 0;
    unsigned long long sz, mt;
    if (!stat_file(p, &sz, &mt)) return 0;
    std::shared_ptr<std::vector<unsigned char>> img, cv;
    int liw = 0, lih = 0, lsw = 0, lsh = 0, lflip = 0, lcolors = 0;
    unsigned int lflags = 0;
    {
        Guard g;
        Entry* e = find_entry_locked(p, sz, mt);
        if (!e || !e->has_proc || e->ph != ph || !e->image || !e->curve) return 0;
        size_t n = (size_t)e->iw * (size_t)e->ih * 8;
        if (e->image->size() < n || e->curve->size() < 0x20000) return 0;
        liw = e->iw; lih = e->ih; lsw = e->sw; lsh = e->sh; lflip = e->flip;
        lcolors = e->colors; lflags = e->flags;
        img = e->image; cv = e->curve;
        e->stamp = ++g_clock;
    }
    size_t n = (size_t)liw * (size_t)lih * 8;
    void* mem = malloc(n); // full overwrite below; no need to zero
    if (!mem) return 0;
    memcpy(mem, img->data(), n);
    if (curve_out) memcpy(curve_out, cv->data(), 0x20000);
    *out_image = mem;
    if (iw) *iw = liw; if (ih) *ih = lih;
    if (sw) *sw = lsw; if (sh) *sh = lsh;
    if (flip) *flip = lflip;
    if (colors) *colors = lcolors;
    if (flags) *flags = lflags;
    return 1;
}

void lr_cache_proc_put(void* self, unsigned long long ph, const void* image,
                       int iw, int ih, int sw, int sh, int flip,
                       const void* curve, int colors, unsigned int flags) {
    if (!self || !image || !curve || iw <= 0 || ih <= 0) return;
    if (max_entries() == 0) return;
    std::wstring p = get_bound_path(self);
    if (p.empty()) return;
    unsigned long long sz, mt;
    if (!stat_file(p, &sz, &mt)) return;
    size_t n = (size_t)iw * (size_t)ih * 8;
    auto img = std::make_shared<std::vector<unsigned char>>(n);
    memcpy(img->data(), image, n);
    auto cv = std::make_shared<std::vector<unsigned char>>(0x20000);
    memcpy(cv->data(), curve, 0x20000);
    std::vector<Entry> trash;
    {
        Guard g;
        Entry* e = find_entry_locked(p, sz, mt);
        if (!e) e = &push_entry_locked(p, sz, mt);
        e->image = img; e->curve = cv;
        e->iw = iw; e->ih = ih; e->sw = sw; e->sh = sh; e->flip = flip;
        e->colors = colors; e->flags = flags; e->ph = ph; e->has_proc = true;
        e->stamp = ++g_clock;
        trim_locked(trash);
    }
    lr_cache_schedule_prefetch(p.c_str());
}

void* lr_cache_mem_get(void* self, unsigned long long ph) {
    if (!self) return nullptr;
    if (max_entries() == 0) return nullptr;
    std::wstring p = get_bound_path(self);
    if (p.empty()) return nullptr;
    unsigned long long sz, mt;
    if (!stat_file(p, &sz, &mt)) return nullptr;
    std::shared_ptr<std::vector<unsigned char>> sp;
    {
        Guard g;
        Entry* e = find_entry_locked(p, sz, mt);
        if (!e || !e->mem || e->ph != ph) return nullptr;
        sp = e->mem;
        e->stamp = ++g_clock;
    }
    void* out = malloc(sp->size());
    if (!out) return nullptr;
    memcpy(out, sp->data(), sp->size());
    return out;
}

void lr_cache_mem_put(void* self, unsigned long long ph, const void* img) {
    if (!self || !img) return;
    if (max_entries() == 0) return;
    const libraw_processed_image_t* im = (const libraw_processed_image_t*)img;
    if (im->data_size == 0) return;
    size_t total = sizeof(libraw_processed_image_t) + (size_t)im->data_size;
    std::wstring p = get_bound_path(self);
    if (p.empty()) return;
    unsigned long long sz, mt;
    if (!stat_file(p, &sz, &mt)) return;
    auto sp = std::make_shared<std::vector<unsigned char>>(total);
    memcpy(sp->data(), img, total);
    std::vector<Entry> trash;
    {
        Guard g;
        Entry* e = find_entry_locked(p, sz, mt);
        if (!e) e = &push_entry_locked(p, sz, mt);
        e->mem = sp;
        e->ph = ph;
        e->stamp = ++g_clock;
        trim_locked(trash);
    }
}

void lr_cache_forget(void* self) {
    if (!self) return;
    Guard g;
    for (size_t i = 0; i < g_bind.size(); ++i) if (g_bind[i].first == self) { g_bind.erase(g_bind.begin() + i); break; }
    for (size_t i = 0; i < g_ph.size(); ++i) if (g_ph[i].first == self) { g_ph.erase(g_ph.begin() + i); break; }
}

void lr_cache_foreground_enter(void) {
    InterlockedIncrement(&g_fg);
}
void lr_cache_foreground_leave(void) {
    InterlockedDecrement(&g_fg);
}

// ---------------- background prefetch ----------------
libraw_output_params_t g_last_params;
volatile LONG g_has_params = 0;
std::wstring g_pf_path;
HANDLE g_pf_evt = nullptr;
volatile LONG g_pf_started = 0;
volatile DWORD g_pf_tid = 0;

std::wstring pf_dirname(const std::wstring& p) {
    size_t i = p.find_last_of(L"\\/");
    return i == std::wstring::npos ? L"." : p.substr(0, i);
}
std::wstring pf_basename(const std::wstring& p) {
    size_t i = p.find_last_of(L"\\/");
    return i == std::wstring::npos ? p : p.substr(i + 1);
}
bool is_raw_ext(const std::wstring& p) {
    size_t i = p.find_last_of(L'.');
    if (i == std::wstring::npos) return false;
    std::wstring e = p.substr(i);
    for (auto& c : e) c = towlower(c);
    static const wchar_t* exts[] = {L".nef", L".cr2", L".cr3", L".arw", L".raf", L".dng", L".orf", L".rw2", L".pef", L".srw", L".3fr", L".iiq", L".x3f", L".nrw", L".raw", L".sr2"};
    for (auto e2 : exts) if (e == e2) return true;
    return false;
}
bool cache_has_proc(const std::wstring& p) {
    unsigned long long sz, mt;
    if (!stat_file(p, &sz, &mt)) return false;
    Guard g;
    Entry* e = find_entry_locked(p, sz, mt);
    return e && e->has_proc;
}
void pf_decode(const std::wstring& p) {
    if (cache_has_proc(p)) return;
    libraw_output_params_t params;
    {
        Guard g;
        if (!g_has_params) return;
        params = g_last_params;
    }
    params.output_profile = nullptr;
    params.camera_profile = nullptr;
    params.bad_pixels = nullptr;
    params.dark_frame = nullptr;
    try {
        LibRaw tmp;
        memcpy(&tmp.imgdata.params, &params, sizeof(params));
        if (tmp.open_file(p.c_str()) != 0) return;
        if (tmp.unpack() != 0) return;
        if (tmp.dcraw_process() != 0) return;
        int e = 0;
        libraw_processed_image_t* img = tmp.dcraw_make_mem_image(&e);
        if (img) LibRaw::dcraw_clear_mem(img);
    } catch (...) {
    }
}
DWORD WINAPI pf_worker(LPVOID) {
    g_pf_tid = GetCurrentThreadId();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_IDLE);
    while (true) {
        WaitForSingleObject(g_pf_evt, INFINITE);
        std::wstring cur;
        { Guard g; cur = g_pf_path; }
        if (cur.empty() || !is_raw_ext(cur)) continue;
        // yield while a foreground decode is active, so UI-facing work keeps full CPU
        for (int w = 0; w < 200 && g_fg > 0; ++w) Sleep(25);
        if (g_fg > 0) continue;
        std::wstring ncur = norm_path(cur);
        std::wstring dir = norm_path(pf_dirname(ncur)), base = pf_basename(ncur);
        std::wstring pattern = dir + L"\\*";
        std::vector<std::wstring> sibs;
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                    std::wstring n(fd.cFileName);
                    if (is_raw_ext(n)) sibs.push_back(n);
                }
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        std::sort(sibs.begin(), sibs.end());
        size_t idx = sibs.size();
        for (size_t i = 0; i < sibs.size(); ++i) if (sibs[i] == base) { idx = i; break; }
        if (idx < sibs.size() && idx + 1 < sibs.size()) {
            int prev_threads = omp_get_max_threads();
            omp_set_num_threads(4);
            pf_decode(dir + L"\\" + sibs[idx + 1]);
            omp_set_num_threads(prev_threads);
        }
    }
    return 0;
}

void lr_cache_set_params(const void* params) {
    if (!params) return;
    Guard g;
    memcpy(&g_last_params, params, sizeof(g_last_params));
    InterlockedExchange(&g_has_params, 1);
}

void lr_cache_schedule_prefetch(const wchar_t* path) {
    if (!path || max_entries() == 0) return;
    if (g_pf_tid != 0 && GetCurrentThreadId() == g_pf_tid) return; // never chain from prefetch thread
    if (!g_pf_evt) {
        Guard g;
        if (!g_pf_evt) g_pf_evt = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!g_pf_started) {
            HANDLE t = CreateThread(nullptr, 0, pf_worker, nullptr, 0, nullptr);
            if (t) CloseHandle(t);
            InterlockedExchange(&g_pf_started, 1);
        }
    }
    if (!g_pf_evt) return;
    { Guard g; g_pf_path = path; }
    SetEvent(g_pf_evt);
}

} // extern "C"
