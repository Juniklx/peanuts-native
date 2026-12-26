// Unreal Engine's allocator on a host malloc zone. Unreal Engine 4 / 5's FMallocBinned3 reserves 37 GB of address space for its pools (74 of 512 MB), which an iPhone cannot give (about
// 5 GB without the extended virtual addressing entitlement), and its pools are too uneven to shrink. The rewriter finds it in any main without a build ID (packer/ue_malloc.py: its name
// string, getter, vtable, constructor and the constructor's one call), cuts the call, puts observation gate OBS_UE_MALLOC on it and names the vtable and its slot layout in the fixups table
// (UE_MALLOC_VT, UE_MALLOC_SLOT). At the gate the host puts this vtable in the object instead (x0 there: made by GCreateMalloc, or a bss object in nninitStartup). Every FMemory allocation
// reaches it through the object (FPlatformMemory::BaseAllocator returns it, and the thread-local storage allocator calls its Malloc / Free slots), and the guest's own trivial functions stay
// in the slots that do nothing. The slot of the name getter (GetDescriptiveName) names the layout:
// Unreal Engine 5 (Octopath Traveler 0; the getter at slot 22: the engine's FMalloc interface, measured from the vtable and the thread-local callbacks): 0-1 destructors, 2-5 FExec, 6 Malloc, 7 TryMalloc, 8 Realloc, 9 TryRealloc, 10 Free, 11 QuantizeSize, 12 GetAllocationSize, 13 Trim, 14 SetupTLSCachesOnCurrentThread,
// 15 ClearAndDisableTLSCachesOnCurrentThread, 16 InitializeStatsMetadata, 17 UpdateStats, 18 GetAllocatorStats, 19 DumpAllocatorStats, 20 IsInternallyThreadSafe, 21 ValidateHeap,
// 22 GetDescriptiveName, 23-25 OnMallocInitialized / OnPreFork / OnPostFork (the thread-local callbacks main+0x12e80 / main+0x12ec0 call +0x30 and +0x50).
// Unreal Engine 4.26 and 4.27 (DRAGON QUEST VII Reimagined, Pikmin 4, OCTOPATH TRAVELER II; the getter at slot 19) have one FExec slot and no fork callbacks: 0-1 destructors, 2 Exec, 3 Malloc, 4 TryMalloc, 5 Realloc, 6 TryRealloc, 7 Free, 8 QuantizeSize,
// 9 GetAllocationSize, 10 Trim, 11 SetupTLSCachesOnCurrentThread, 12 ClearAndDisableTLSCachesOnCurrentThread, 13 InitializeStatsMetadata, 14 UpdateStats, 15 GetAllocatorStats,
// 16 DumpAllocatorStats, 17 IsInternallyThreadSafe, 18 ValidateHeap, 19 GetDescriptiveName, 20 OnMallocInitialized (main+0x5e4c0e8: TryMalloc / TryRealloc call +0x18 / +0x28, GCreateMalloc
// calls +0x88 and +0xa0; Free is main+0x10, which reads the pool base as GetAllocationSize does). OCTOPATH TRAVELER II's vtable has no OnMallocInitialized, so the 21st word copied
// is the next vtable's offset to top, which nothing calls
// Unreal Engine 5.6 (FINAL FANTASY RESONANCE; the getter at slot 26) adds MallocZeroed / TryMallocZeroed after Free and two TLS cache calls after the setup, and two cached-memory queries at the end: 0-1 destructors,
// 2-5 FExec, 6 Malloc, 7 TryMalloc, 8 Realloc, 9 TryRealloc, 10 Free, 11 MallocZeroed, 12 TryMallocZeroed, 13 QuantizeSize, 14 GetAllocationSize, 15 Trim, 16 SetupTLSCachesOnCurrentThread,
// 17 MarkTLSCachesAsUsedOnCurrentThread, 18 MarkTLSCachesAsUnusedOnCurrentThread, 19 ClearAndDisableTLSCachesOnCurrentThread, 20 InitializeStatsMetadata, 21 UpdateStats, 22 GetAllocatorStats,
// 23 DumpAllocatorStats, 24 IsInternallyThreadSafe, 25 ValidateHeap, 26 GetDescriptiveName, 27-29 OnMallocInitialized / OnPreFork / OnPostFork, 30-31 the free cached memory sizes (main+0x67df800;
// the base FMalloc vtable main+0x67dff48 has 0 for the three pure slots 6 / 8 / 10, its 7 / 9 call +0x30 / +0x40, and its 11 and 12 are one function: +0x30, then memset). The zeroed slots
// keep the guest's function, which calls Malloc through the vtable
// Unreal Engine 4.20 (BORDERLANDS 3; the getter at slot 17) has no TryMalloc / TryRealloc, which came later in Unreal Engine 4: 0-1 destructors, 2 Exec, 3 Malloc, 4 Realloc,
// 5 Free, 6 QuantizeSize, 7 GetAllocationSize, 8 Trim, 9 SetupTLSCachesOnCurrentThread, 10 ClearAndDisableTLSCachesOnCurrentThread, 11 InitializeStatsMetadata, 12 UpdateStats,
// 13 GetAllocatorStats, 14 DumpAllocatorStats, 15 IsInternallyThreadSafe, 16 ValidateHeap, 17 GetDescriptiveName. Measured on BORDERLANDS 3's update main (build
// ae2768797e3337ee209d7eab9574d475) from the game's own FMemory wrappers: slot 3 is called with (size, 0) from FMemory::Malloc, slot 5 with one pointer from FMemory::Free;
// slots 11-13 are a bare ret, 15 and 16 return 1, 17 is the name getter. Slot 5 read as Realloc made every Free pass its pointer as a size (a Free of slot 5's first call
// aborted the fit-out on a 2^57-byte Realloc), so the order matters.
// Unreal Engine 3 (Batman: Arkham Knight, with a backported binned allocator) takes UE3's 32-bit sizes (DWORD Count / Alignment) and has no TryMalloc / TryRealloc: 0-1 destructors, 2 Exec,
// 3 QuantizeSize, 4 Malloc, 5 Realloc, 6 Free (call sites by vtable offset: 4 / 5 / 6 at 8090 / 8423 / 20308; malloc main+0xb2e3d0 calls +0x20 with alignment 16), 13 the TLS cache flush,
// 14 IsInternallyThreadSafe (1), 20 GetAllocationSize (stores a 32-bit size), 21 the TLS cache setup, 22 Trim (main+0x329a408). Its object is in the bss and its constructor is inlined into
// the GMalloc setup, which has no Binned3 name to find: the rewriter finds the setup by its own code and cuts it (patch_nso.py ue3_gmalloc_sites, rule ue3_gmalloc), and the fixups table
// names the object, its vtable and the cut (UE3_GMALLOC_OBJ, UE3_GMALLOC_VT, UE3_GMALLOC_CUT), which the host fills before any guest code runs. A profile's row of fixed addresses
// (game.tsv ue_malloc, passed as DM_UE_MALLOC: ue_malloc_row.h) runs only on the main build it was found in (AGENTS.md), and comes first where both are there
#include "hle.h"
#include <sys/mman.h>
#include <stdatomic.h>
#include <stdbool.h>   // bool (k_lay's size32, the flags below) came only through plat_apple.h's CoreFoundation, so clang-tidy could not read the file elsewhere (#2029)
#include "ue_malloc_row.h"   // the layouts by name, and a profile's fixed-address row (DM_UE_MALLOC)

// Slot layouts: which slots the host fills and which do nothing (up to 6; 0 ends the list); the others keep the guest's own functions (the enum UE5 ... UE4_20 is in ue_malloc_row.h)
// name: the slot of the name getter, which the rewriter reports (UE_MALLOC_SLOT); size32: the size arguments and results are 32-bit (UE3); try_malloc / try_realloc 0: no such slot
static const struct { int name, nslot, malloc_, try_malloc, realloc_, try_realloc, free_, quantize, get_size, nothing[6]; bool size32; } k_lay[] = {
    [UE5] = { 22, 26, 6, 7, 8, 9, 10, 11, 12, { 13, 14, 15, 19 } },      // Trim, the TLS cache setup and teardown, DumpAllocatorStats
    [UE4_27] = { 19, 21, 3, 4, 5, 6, 7, 8, 9, { 10, 11, 12, 16 } },
    [UE5_6] = { 26, 32, 6, 7, 8, 9, 10, 13, 14, { 15, 16, 17, 18, 19, 23 } },   // Trim, the four TLS cache calls, DumpAllocatorStats
    [UE3] = { -1, 25, 4, 0, 5, 0, 6, 3, 20, { 13, 21, 22 }, true },   // the TLS cache flush and setup, Trim
    [UE4_20] = { 17, 18, 3, 0, 4, 0, 5, 6, 7, { 8, 9, 10, 14 } },   // Trim, the two TLS cache calls, DumpAllocatorStats; no TryMalloc / TryRealloc
};
_Static_assert(sizeof k_lay / sizeof k_lay[0] == UE_NLAYOUT, "ue_malloc_row.h names every slot layout");
enum { NSLOT = 32 };

static plat_zone_t *g_zone;
static _Atomic int64_t g_used, g_peak;   // bytes in use (usable sizes) and their high-water mark, for the [mem] line (one per 256 MB of new peak)
static void used(int64_t d) {
    int64_t after = atomic_fetch_add(&g_used, d) + d, peak = atomic_load(&g_peak);
    while (after > peak && !atomic_compare_exchange_weak(&g_peak, &peak, after)) {}
    if (after > peak && after >> 28 != peak >> 28) LOG("[mem] Unreal heap (host malloc zone) up to %.2f GB in use", after / 1073741824.0);
}
static bool ue4_page_allocations;   // page alignment outside the small pools (UE 4.27, #236)
static uint32_t align_of(size_t n, uint32_t a) {
    // A page-aligned block of 64 KB or more gets 64 KB, the Switch's large-page granularity that Unreal's OS allocations come in there. Wwise's rpmalloc maps its spans
    // through FMemory::Malloc(size rounded up to 4 KB, 4096) and finds a span's header by masking a block to 64 KB, so 4 KB alignment read an unmapped page
    // (LEGO Horizon Adventures: SIGSEGV at main+0x515d3d0 setting the aligned-blocks flag, 1 s into the boot)
    if (a >= 4096 && a < 65536 && n >= 65536) return 65536;
    // UE4 Binned3 uses virtual pages outside its small pools. SDK workspaces can depend on this stronger alignment.
    if (ue4_page_allocations && (a > 16 || n > 128 * 1024) && a < 4096) return 4096;
    return a > 16 ? a : 16;
}
// The size asked of the platform's malloc for a 16-byte-aligned block. C requires malloc's alignment only for the types that fit in the size, and jemalloc (some Android
// builds use it instead of Scudo) keeps an 8-byte size class at 8-byte alignment; Unreal's FMemory promises 16 for every size, and PhysX's foundation allocator refuses a
// pointer that is not 16-aligned (returns null). Every size class from 16 up is a multiple of 16 in both allocators, so a size of at least 16 gets 16-aligned memory
static size_t malloc16_size(size_t n) { return n < 16 ? 16 : n; }   // #455
#ifdef __ANDROID__
#include <strings.h>
// Crash 4 uses the host Unreal zone. A pointer may be a field inside a live
// allocation. Index starts by size class so containment needs only the
// current and previous cell of each class. Keep collisions in linked lists.
typedef struct { uintptr_t base; uint32_t bytes, next; } fg_block;
enum { FG_BUCKETS = 1 << 19, FG_SHIFT = 15, FG_SLAB = 1 << FG_SHIFT };
static const unsigned fg_bits[] = {8, 12, 18, 24, 32};
static _Atomic(uint32_t *) fg_live;
static uint32_t fg_free, fg_next = 1, fg_dropped;
static fg_block *fg_slabs[128];
static pthread_mutex_t fg_lock = PTHREAD_MUTEX_INITIALIZER;
static _Atomic uintptr_t fg_wanted;
static uintptr_t fg_root, fg_route[5];
static void fg_mask_install(void);
static void fg_start(void) {
    const char *dir = getenv("DM_CHEATS");
    if (!dir || !*dir || strncasecmp(dm_main_build(), "e8db38f170b0149d", 16) || fg_live) return;
    fg_mask_install();
    fg_live = calloc(FG_BUCKETS, sizeof *fg_live);
    LOG("FG-V68 cheats: Crash Unreal tracking %s", fg_live ? "on" : "unavailable");
}
static fg_block *fg_slot(uint32_t id) {
    return &fg_slabs[id >> FG_SHIFT][id & (FG_SLAB-1)];
}
static uint32_t *fg_head(uintptr_t cell, unsigned shift) {
    uint64_t key = (uint64_t)cell ^ ((uint64_t)shift << 36);
    uint32_t *table = fg_live;
    return &table[(key * UINT64_C(11400714819323198485)) >> 45];
}
static uint32_t fg_take(void) {
    if (fg_free) {
        uint32_t id = fg_free;
        fg_free = fg_slot(id)->next;
        return id;
    }
    unsigned slab = fg_next >> FG_SHIFT;
    if (slab >= sizeof fg_slabs / sizeof fg_slabs[0]) return 0;
    if (!fg_slabs[slab]) {
        fg_slabs[slab] = calloc(FG_SLAB, sizeof(fg_block));
        if (!fg_slabs[slab]) return 0;
    }
    return fg_next++;
}
static size_t fg_record(void *ptr, size_t bytes) {
    if (!fg_live || !ptr) return 0;
    uintptr_t p = (uintptr_t)ptr;
    size_t old = 0;
    dm_host_mutex_lock(&fg_lock);
    if (bytes) {
        uint32_t id = bytes <= UINT32_MAX ? fg_take() : 0;
        if (id) {
            unsigned i = 0;
            while (bytes > (UINT64_C(1) << fg_bits[i])) ++i;
            uint32_t *head = fg_head(p >> fg_bits[i], fg_bits[i]);
            *fg_slot(id) = (fg_block){p, (uint32_t)bytes, *head};
            *head = id;
        } else ++fg_dropped;
    } else {
        for (unsigned i = 0; !old && i < sizeof fg_bits / sizeof fg_bits[0]; ++i) {
            uint32_t *link = fg_head(p >> fg_bits[i], fg_bits[i]);
            while (*link) {
                fg_block *b = fg_slot(*link);
                if (b->base == p) {
                    uint32_t id = *link;
                    *link = b->next;
                    old = b->bytes;
                    if (atomic_load(&fg_wanted)) {
                        for (int j = 0; j < 5; ++j)
                            if (fg_route[j] >= p && fg_route[j]-p < old) atomic_store(&fg_wanted, 0);
                    }
                    b->next = fg_free;
                    fg_free = id;
                    break;
                }
                link = &b->next;
            }
        }
    }
    pthread_mutex_unlock(&fg_lock);
    return old;
}
static fg_block *fg_owner(uintptr_t p) {
    for (unsigned i = 0; i < sizeof fg_bits / sizeof fg_bits[0]; ++i) {
        unsigned shift = fg_bits[i];
        for (unsigned prev = 0; prev <= 1; ++prev) {
            uint32_t id = *fg_head((p >> shift)-prev, shift);
            while (id) {
                fg_block *b = fg_slot(id);
                if (p >= b->base && p-b->base < b->bytes) return b;
                id = b->next;
            }
        }
    }
    return NULL;
}
// Resolve every link under the zone lock. The last slot must fit completely.
// Save the path so a new level cannot inherit an old stability count.
static int fg_path(uintptr_t p, const uint32_t *offsets, int count, uintptr_t *path) {
    for (int k = 0; k < count; ++k) {
        if (!p) return 11+k;
        fg_block *b = fg_owner(p);
        if (!b) return 21+k;
        size_t off = offsets[k], width = k+1 == count ? 4 : sizeof p;
        if (off + width > b->bytes - (p-b->base)) return 31+k;
        path[k] = p + off;
        if (path[k] % width) return 41+k;
        if (k+1 < count) memcpy(&p, (void *)path[k], sizeof p);
    }
    return 0;
}
// Crash 4 1.2. Use the mask component's own update, on the game's thread.
// The exit path uses the actor at +0x178 when the byte at +0x170 is >= 2.
// Writing a level alone leaves that actor absent. Never write either field.
#include <time.h>
typedef void (*fg_tick_fn)(void *, float, unsigned, void *);
typedef int (*fg_grant_fn)(void *, unsigned, unsigned);
static fg_tick_fn fg_tick;
static fg_grant_fn fg_grant;
static unsigned fg_level;
static uint64_t fg_expiry;
static uint64_t fg_clock(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts)) return 0;
    return (uint64_t)ts.tv_sec * 1000000000ull + ts.tv_nsec;
}
static void fg_mask_tick(void *self, float delta, unsigned kind, void *tick) {
    fg_tick(self, delta, kind, tick);
    if (atomic_load(&fg_wanted) != (uintptr_t)self) return;
    // Revalidate the full path after the original tick. Do not call game
    // functions under the allocator lock: spawning an actor allocates.
    static const uint32_t route[] = {0, 32, 512, 48, 0x170};
    uintptr_t current[5] = {0};
    unsigned level = 0, before = 0;
    uint64_t now = fg_clock();
    dm_host_mutex_lock(&fg_lock);
    if (atomic_load(&fg_wanted) == (uintptr_t)self) {
        atomic_store(&fg_wanted, 0);
        if (now && now <= fg_expiry && !fg_path(fg_root, route, 5, current) &&
            !memcmp(current, fg_route, sizeof current) &&
            current[4] == (uintptr_t)self + 0x170) {
            before = *((uint8_t *)self + 0x170);
            if (before < fg_level) level = fg_level;
        }
    }
    pthread_mutex_unlock(&fg_lock);
    if (!level) return;
    int result = fg_grant(self, level, 0);
    LOG("FG-V69 mask: native request=%u from=%u accepted=%d", level, before, result & 1);
}
static void fg_mask_install(void) {
    for (int i = 0; i < g_nmod; ++i) {
        module_t *m = &g_mod[i];
        if (strcmp(m->name, "main") || strcasecmp(m->build_id, "e8db38f170b0149d7040d492e66825b3")) continue;
        const size_t slot = 0x66460a0;
        if (m->text_end <= 0xc04864 || slot < m->data_off || m->size < slot + sizeof(uintptr_t)) break;
        uintptr_t *entry = (uintptr_t *)(m->base + slot);
        if (*entry != (uintptr_t)(m->base + 0xc02ed0)) break;
        fg_tick = (fg_tick_fn)*entry;
        fg_grant = (fg_grant_fn)(m->base + 0xc04560);
        *entry = (uintptr_t)fg_mask_tick;
        LOG("FG-V69 mask: native grant ready");
        return;
    }
    LOG("[RED] FG-V69 mask: incompatible component, no mask changes");
}
// Called with fg_lock held. One request per L+R press. A timed level 3
// can renew only when it has expired, with a retry limit for refused grants.
static int fg_mask_request(unsigned id, unsigned level, uintptr_t root,
                           uintptr_t *path, uint64_t frame, int state) {
    static uint64_t last[2];
    static int held;
    if (id == 3 && (state || frame != last[1]+1)) held = 0;
    if (id == 3) last[1] = frame;
    if (state) {
        if (state != 51 && fg_level == level) atomic_store(&fg_wanted, 0);
        return state;
    }
    if (!fg_tick) return 60;
    if (id == 3 && held) return 61;
    if (id == 3) held = 1;
    if (id == 2 && last[0] && frame-last[0] < 120) return 62;
    unsigned old = *(uint8_t *)path[4];
    if (old >= level) return 53;
    uint64_t now = fg_clock();
    if (!now) return 63;
    if (id == 2) last[0] = frame;
    fg_root = root;
    memcpy(fg_route, path, sizeof fg_route);
    fg_level = level;
    fg_expiry = now + 150000000ull;
    atomic_store(&fg_wanted, path[4]-0x170);
    LOG("FG-V69 mask: queued level=%u from=%u", level, old);
    return 64;
}
typedef struct { uintptr_t path[8]; uint64_t frame; unsigned stable; } fg_window;
static fg_window fg_windows[6];
int fg_crash_chain(uintptr_t player, uintptr_t p, const uint32_t *offsets, int count,
                   uint32_t value, unsigned id, uint64_t frame, int pressed);
int fg_crash_chain(uintptr_t player, uintptr_t p, const uint32_t *offsets, int count,
                   uint32_t value, unsigned id, uint64_t frame, int pressed) {
    if (!fg_live || count < 1 || count > 5 || id >= 6) return -1;
    static const uint32_t pawn[] = {0, 32, 0x348};
    uintptr_t path[8] = {0};
    dm_host_mutex_lock(&fg_lock);
    fg_window *w = &fg_windows[id];
    int rc = fg_path(player, pawn, 3, path);
    if (rc) rc += 100;
    else rc = fg_path(p, offsets, count, path+3);
    if (rc || w->frame+1 != frame || memcmp(path, w->path, sizeof path)) {
        w->stable = 0;
        memcpy(w->path, path, sizeof path);
    }
    w->frame = frame;
    if (!rc && w->stable < 30) { ++w->stable; rc = 50; }
    if (!rc && !pressed) rc = 51;
    if (id == 2 || id == 3) {
        rc = count == 5 ? fg_mask_request(id, value, p, path+3, frame, rc) : -1;
    } else if (!rc) {
        uint32_t *dst = (uint32_t *)path[2+count];
        uint32_t old = __atomic_load_n(dst, __ATOMIC_RELAXED);
        // Reject implausible counters, and non-finite velocity.
        if ((id == 0 && old > 8) || (id == 1 && (old & 0x7fffffff) >= 0x7f800000) ||
            (id >= 4 && old > 9999)) rc = 52;
        else if (old == value) rc = 53;
        else if (!__atomic_compare_exchange_n(dst, &old, value, 0, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) rc = 54;
    }
    pthread_mutex_unlock(&fg_lock);
    return rc;
}
#else
#define fg_start() ((void)0)
static inline size_t fg_record(void *ptr, size_t bytes) { (void)ptr; (void)bytes; return 0; }
#endif

static void *alloc(size_t n, uint32_t a) {
    a = align_of(n, a);   // #236
    void *p = a == 16 ? plat_zone_malloc(g_zone, malloc16_size(n)) : plat_zone_memalign(g_zone, a, n ? n : 1);   // #455
    if (p) { used((int64_t)plat_malloc_size(p)); fg_record(p, n); }
    return p;
}
// DM_UE_FREE_CHECK=1 (diagnostic): a block freed or moved by realloc while it holds the source of a live MapMemory (a thread stack moved into the stack region) is logged with
// [RED]: UnmapMemory copies the stack back over the source, so a block freed before that is written after its reuse
static int free_check(void) { static int v = -1; if (v < 0) { const char *e = getenv("DM_UE_FREE_CHECK"); v = e && *e == '1'; } return v; }
static void check_freed(void *p, const char *how) {
    if (!p || !free_check()) return;
    int dm_map_source_overlap(uint64_t addr, uint64_t size, uint64_t *s, uint64_t *n);   // hle_svc.c
    uint64_t s, n, sz = plat_malloc_size(p);
    if (dm_map_source_overlap((uint64_t)(uintptr_t)p, sz, &s, &n)) { static _Atomic int k; if (atomic_fetch_add(&k, 1) < 32)
        LOG("[RED] Unreal heap: block %p +%#llx %s while it holds the source of a live MapMemory (%#llx +%#llx): its UnmapMemory will copy a stack over it", p, (unsigned long long)sz, how, (unsigned long long)s, (unsigned long long)n); }
}
static void release(void *p) { if (p) { fg_record(p, 0); check_freed(p, "freed"); used(-(int64_t)plat_malloc_size(p)); plat_zone_free(g_zone, p); } }
static void *realloc_aligned(void *p, size_t n, uint32_t a) {
    if (!p) return alloc(n, a);
    if (!n) { release(p); return NULL; }
    size_t old = plat_malloc_size(p);
    if (free_check()) check_freed(p, "reallocated");
    a = align_of(n, a);   // #236
    if (a == 16) {
        size_t prev = fg_record(p, 0);
        void *q = plat_zone_realloc(g_zone, p, malloc16_size(n));
        if (q) { fg_record(q, n); used((int64_t)plat_malloc_size(q) - (int64_t)old); }
        else if (prev) fg_record(p, prev);
        return q;
    }
    if (!((uintptr_t)p & (a - 1)) && old >= n) {
        if (fg_record(p, 0)) fg_record(p, n);
        return p;
    }
    void *q = alloc(n, a); if (!q) return NULL;
    memcpy(q, p, old < n ? old : n); release(p); return q;
}

static void *m_Malloc(void *self, size_t n, uint32_t a) {
    (void)self; void *p = alloc(n, a);
    if (!p) die("Unreal heap: out of memory (%zu bytes, alignment %u, %.2f GB in use)", n, a, atomic_load(&g_used) / 1073741824.0);
    return p;
}
static void *m_TryMalloc(void *self, size_t n, uint32_t a) { (void)self; return alloc(n, a); }
static void *m_Realloc(void *self, void *p, size_t n, uint32_t a) {
    (void)self; void *q = realloc_aligned(p, n, a);
    if (!q && n) die("Unreal heap: out of memory in Realloc (%zu bytes, alignment %u, %.2f GB in use)", n, a, atomic_load(&g_used) / 1073741824.0);
    return q;
}
static void *m_TryRealloc(void *self, void *p, size_t n, uint32_t a) { (void)self; return realloc_aligned(p, n, a); }
static void m_Free(void *self, void *p) { (void)self; release(p); }
static size_t m_QuantizeSize(void *self, size_t n, uint32_t a) { (void)self; (void)a; return plat_malloc_good_size(n); }
static bool m_GetAllocationSize(void *self, void *p, size_t *out) { (void)self; if (!p) return false; *out = plat_malloc_size(p); return true; }
static void *m_Malloc32(void *self, uint32_t n, uint32_t a) { return m_Malloc(self, n, a); }
static void *m_Realloc32(void *self, void *p, uint32_t n, uint32_t a) { return m_Realloc(self, p, n, a); }
static uint32_t m_QuantizeSize32(void *self, uint32_t n, uint32_t a) { (void)self; (void)a; size_t q = plat_malloc_good_size(n); return q > UINT32_MAX ? n : (uint32_t)q; }
static bool m_GetAllocationSize32(void *self, void *p, uint32_t *out) { (void)self; if (!p) return false; *out = (uint32_t)plat_malloc_size(p); return true; }
static void m_Nothing(void *self) { (void)self; }   // Trim (its bool argument is ignored), the thread-local cache setup and teardown, DumpAllocatorStats
static void *g_vt_storage[2 + NSLOT];   // keep the Itanium offset-to-top and RTTI words before the address point
static void **const g_vt = g_vt_storage + 2;
static const char *g_what;

// Observation gate OBS_UE_MALLOC, on the cut constructor call: the object in the register the gate number's upper bits name (x0), before anything calls it
static _Atomic int g_taken;   // the host's allocator has Unreal's object: the gate fired, or a fixed-address row or cut put the vtable in before any guest code
static void obj_made(uint64_t *regs, int param) {
    *(void **)(uintptr_t)regs[param] = g_vt; atomic_store(&g_taken, 1);
    static int once; if (!once++) LOG("%s: Unreal's allocator (FMallocBinned3 at %#llx) runs on a host malloc zone", g_what, (unsigned long long)regs[param]);
    // Unreal Engine 5.8.1's constructor ends by setting GMalloc to the object and its fixed-location pointer to &GMalloc (ue_malloc.py self_stores, fixups UE_MALLOC_SELF /
    // UE_MALLOC_SELF_PTR); with the call cut the host makes both stores, so FMemory finds the object (Professor Layton and the New World of Steam: GMalloc stayed null and
    // the game thread read through it at main+0x1b2fb0). Mains that do not name them (every earlier engine: GCreateMalloc sets GMalloc) are left as they are
    for (int i = 0; i < g_nmod; i++) if (!strcmp(g_mod[i].name, "main") && g_mod[i].ue_malloc_self) {
        uint8_t *b = g_mod[i].base; void *obj = (void *)(uintptr_t)regs[param];
        *(void **)(b + g_mod[i].ue_malloc_self) = obj;
        uint64_t var = g_mod[i].ue_malloc_self_ptr ? *(uint64_t *)(b + g_mod[i].ue_malloc_self_ptr) : 0;   // the GOT slot holds the relocated address of the variable
        if (var) *(void **)(uintptr_t)var = b + g_mod[i].ue_malloc_self;
        static int once2; if (!once2++) LOG("%s: GMalloc (main+%#llx) set to the object%s, as the cut constructor would", g_what, (unsigned long long)g_mod[i].ue_malloc_self, var ? " and its fixed-location pointer to GMalloc" : "");
    }
}

// Whether [a, a + n) may be Unreal heap memory: with the host allocator installed, a range outside the guest block that the host has mapped readable and writable.
// Unreal allocates the stacks of the threads it creates with FMemory (OCTOPATH TRAVELER II's game thread: nnMain at main+0x544 mallocs it with 4 KB alignment; its
// FRunnableThreads take theirs from inside larger allocations, so a stack is not always a block start, and malloc has no cheap lookup from an interior pointer), and
// nn::os::CreateThread moves such a stack into the stack region with svcMapMemory, whose source must be backed memory (hle_svc.c map_source_backed): this heap lives
// outside the guest block, so the check refused it and the SDK aborted in MapAliasStack before the game started (the caller has already checked the guest block's own regions)
// The range may span several host mappings: Android's Scudo maps its heap in pieces that /proc/self/maps lists as separate entries (Orbitals' first thread stack, 16 KB at
// 0x6fd233f000, lay across 0x6fd2301000+0x40000 and the next entry), so each mapping from a on is taken in turn, all of them read-write and with no gap between them
int dm_ue_heap_owns(uint64_t a, uint64_t n) {
    if (!g_zone || !a || !n || n > UINT64_MAX - a) return 0;
    int dm_guest_as_contains(uintptr_t a);   // hle_svc.c
    if (dm_guest_as_contains((uintptr_t)a) || dm_guest_as_contains((uintptr_t)(a + n - 1))) return 0;   // inside the guest block: not this heap
    for (uint64_t cur = a, end = a + n; cur < end;) {
        uint64_t at = 0, sz = 0; int prot = 0;
        if (plat_mem_region(cur, &at, &sz, &prot) || at > cur || !sz || (prot & (PROT_READ | PROT_WRITE)) != (PROT_READ | PROT_WRITE)) return 0;
        cur = at + sz;
    }
    return 1;
}
// The game's Unreal heap is on the host: a companion's reads and writes of its objects are let through (engine/peanuts/peanuts.c rt_mem_allowed)
int dm_ue_heap_live(void) { return g_zone != NULL; }

// Why dm_ue_heap_owns refuses [a, a + n), in a sentence for MapMemory's refusal line (the host mapping the platform reports around a)
void dm_ue_heap_why(uint64_t a, uint64_t n, char *buf, size_t len) {
    int dm_guest_as_contains(uintptr_t a);   // hle_svc.c
    uint64_t at = 0, sz = 0; int prot = 0;
    if (!g_zone) snprintf(buf, len, "no host Unreal heap");
    else if (dm_guest_as_contains((uintptr_t)a) || dm_guest_as_contains((uintptr_t)(a + n - 1))) snprintf(buf, len, "inside the guest block");
    else {   // the first mapping of the walk dm_ue_heap_owns makes that does not hold
        uint64_t cur = a;
        while (cur < a + n && !plat_mem_region(cur, &at, &sz, &prot) && at <= cur && sz && (prot & (PROT_READ | PROT_WRITE)) == (PROT_READ | PROT_WRITE)) cur = at + sz;
        if (cur >= a + n) snprintf(buf, len, "host mappings cover it read-write");
        else if (plat_mem_region(cur, &at, &sz, &prot)) snprintf(buf, len, "no host mapping at or after %#llx", (unsigned long long)cur);
        else snprintf(buf, len, "at %#llx: host mapping %#llx+%#llx prot %d%s", (unsigned long long)cur, (unsigned long long)at, (unsigned long long)sz, prot,
                      at > cur ? " (starts after it: unmapped)" : " (not read-write)");
    }
}

// The host's vtable over the guest's (the trivial slots stay the guest's), and the zone behind it
static int g_layout = -1;   // the slot layout fill() installed (-1: none)
static void fill(const uint8_t *vtable, int L, const char *what) {
    g_layout = L;
    ue4_page_allocations = L == UE4_27 || L == UE4_20;   // #236 (BORDERLANDS 3 measures the same virtual-page allocator with its own vtable)
    memcpy(g_vt, vtable, sizeof g_vt[0] * k_lay[L].nslot);
    bool s32 = k_lay[L].size32;
    g_vt[k_lay[L].malloc_] = s32 ? (void *)m_Malloc32 : (void *)m_Malloc; g_vt[k_lay[L].realloc_] = s32 ? (void *)m_Realloc32 : (void *)m_Realloc;
    if (k_lay[L].try_malloc) g_vt[k_lay[L].try_malloc] = (void *)m_TryMalloc;
    if (k_lay[L].try_realloc) g_vt[k_lay[L].try_realloc] = (void *)m_TryRealloc;
    g_vt[k_lay[L].free_] = (void *)m_Free;
    g_vt[k_lay[L].quantize] = s32 ? (void *)m_QuantizeSize32 : (void *)m_QuantizeSize; g_vt[k_lay[L].get_size] = s32 ? (void *)m_GetAllocationSize32 : (void *)m_GetAllocationSize;
    for (int s = 0; s < 6 && k_lay[L].nothing[s]; s++) g_vt[k_lay[L].nothing[s]] = (void *)m_Nothing;
    fg_start();
    g_zone = plat_zone_create("guest Unreal heap"); g_what = what;
}

// the profile's ue_malloc row of this main build (DM_UE_MALLOC), installed when it parses, fits main and finds the allocator's cut there: 1; else 0, with a [RED] line for a row that is there
static int row_install(const module_t *m) {
    uint8_t *b = m->base;
    const char *spec = getenv("DM_UE_MALLOC");
    if (!spec || !*spec) return 0;
    // what runs when the row is not taken: the rewriter's cut of UE3's GMalloc setup installs the host allocator next, else the game's own allocator stays
    const char *then = m->ue3_gmalloc_obj ? "the rewriter's ue3_gmalloc cut installs the host allocator instead" : "Unreal's own allocator runs";
    struct uem_row r; int n = uem_parse(spec, m->build_id, &r);
    if (n < 0) { LOG("[RED] main %.8s: the profile's ue_malloc rows (DM_UE_MALLOC) are malformed: %s", m->build_id, then); return 0; }
    if (!n) { LOG("[RED] main %.8s: the profile's ue_malloc rows are for other main builds: %s", m->build_id, then); return 0; }
    const char *why = uem_check(&r, (unsigned)k_lay[r.layout].nslot, m->text_end, m->ro_off, m->data_off, m->size);
    if (why) { LOG("[RED] main %.8s: the profile's ue_malloc row does not fit main (%s): %s", m->build_id, why, then); return 0; }
    if (*(uint32_t *)(b + r.cut) != r.cut_insn) { LOG("[RED] main %.8s: main is rewritten without the allocator cut at main+%#llx (its patches.tsv): %s", m->build_id, (unsigned long long)r.cut, then); return 0; }
    static char what[64]; snprintf(what, sizeof what, "main %.8s", m->build_id);
    fill(b + r.vtable, r.layout, what);
    *(void **)(b + r.obj) = g_vt; atomic_store(&g_taken, 1);
    LOG("%s: Unreal's allocator (main+%#llx, layout %s, the profile's ue_malloc row) runs on a host malloc zone", what, (unsigned long long)r.obj, uem_layout_name[r.layout]);
    return 1;
}

// Called once the modules are loaded and relocated, before any guest code runs
void dm_ue_malloc_install(void) {
    for (int i = 0; i < g_nmod; i++) if (!strcmp(g_mod[i].name, "main")) {
        const module_t *m = &g_mod[i]; uint8_t *b = m->base;
        if (m->ue_malloc_vt) {   // found by the rewriter (ue_malloc.py)
            int L = -1;
            for (int k = 0; k < (int)(sizeof k_lay / sizeof k_lay[0]); k++) if (k_lay[k].name == (int)m->ue_malloc_slot) L = k;
            if (L < 0) { LOG("[RED] main: Unreal's FMallocBinned3 has its name getter at slot %u, a layout the host does not know: Unreal's own allocator runs on cut code", m->ue_malloc_slot); return; }
            if (!gate_obs_present(OBS_UE_MALLOC)) { LOG("[RED] main: the fixups name Unreal's FMallocBinned3 but main has no allocator gate: the allocator would have no vtable"); return; }
            static char what[64]; snprintf(what, sizeof what, "main %.8s", m->build_id);
            // the rewriter verified this primary header. Preserve RTTI in the replacement.
            memcpy(g_vt_storage, b + m->ue_malloc_vt - 2 * sizeof g_vt[0], 2 * sizeof g_vt[0]);
            fill(b + m->ue_malloc_vt, L, what);
            gate_obs_set(OBS_UE_MALLOC, obj_made);
            return;
        }
        // a main without the name to find (Unreal Engine 3) has its profile's fixed-address row (game.tsv ue_malloc, build.gradle ueMallocOf → DM_UE_MALLOC), or the
        // rewriter's cut of its GMalloc setup (rule ue3_gmalloc: the fixups' UE3_GMALLOC_*), or both. The row comes first; a row that does not parse or fit main writes nothing
        if (row_install(m)) return;
        if (!m->ue3_gmalloc_obj) return;
        struct uem_row r;
        const char *why = uem_rule_row(m->ue3_gmalloc_obj, m->ue3_gmalloc_vt, m->ue3_gmalloc_cut, &r, (unsigned)k_lay[UE3].nslot, m->text_end, m->ro_off, m->data_off, m->size);
        if (!why && !uem_cut_is_b(*(uint32_t *)(b + r.cut))) why = "the word at its cut is not a b";
        if (why) { LOG("[RED] main %.8s: the rewriter cut UE3's GMalloc setup, but its fixups do not fit main (%s): the allocator has no vtable", m->build_id, why); return; }
        static char what[64]; snprintf(what, sizeof what, "main %.8s", m->build_id);
        fill(b + r.vtable, UE3, what);
        *(void **)(b + r.obj) = g_vt; atomic_store(&g_taken, 1);
        LOG("%s: Unreal's allocator (main+%#llx, layout UE3, the rewriter's ue3_gmalloc cut at main+%#llx) runs on a host malloc zone", what, (unsigned long long)r.obj, (unsigned long long)r.cut);
        return;
    }
}

// whether the host allocator runs with the UE 4.20 layout (BORDERLANDS 3); set by host_preload before any guest code (nvn_cmdmem.c hostseg_take)
int dm_ue_malloc_ue4_20(void) { return g_layout == UE4_20; }

// nn::os::SetMemoryAllocatorForThreadLocal(alloc, free): the pair the SDK takes the memory of thread-local storage from, which it calls at once for the main thread.
// Unreal Engine 5.8.1 (Professor Layton and the New World of Steam, main cfeb7d84: nninitStartup main+0x21c514, right after the constructor call the rewriter cuts) hands it a pair
// that calls FMallocBinned3's own allocate and free on the object directly (main+0x21c520 / +0x21c550, branching to +0x8fb60 / +0x905d0), not through the vtable the host replaced,
// so with the constructor cut they ran on pools that were never built (a null read at main+0x92214 at 0.37 s). The rewriter names that pair (ue_malloc.py tls_pair: both make the
// cut call's object; fixups UE_TLS_ALLOC / UE_TLS_FREE). When the SDK is handed exactly the named pair and the host's allocator has the object, it gets the host zone's pair instead:
// the same memory the vtable gives. Any other pair goes through unchanged (Unreal Engine 4.26 / 4.27's over another allocator, Unreal Engine 5's through the vtable, every other
// engine's). The SDK's own function does the rest
static void *tls_alloc(size_t n, size_t a) { return alloc(n, a > 16 && a <= 4096 ? (uint32_t)a : 16); }
static void tls_free(void *p, size_t n) { (void)n; release(p); }
HLE_FORCE("_ZN2nn2os32SetMemoryAllocatorForThreadLocalEPFPvmmEPFvS1_mE", "the thread-local allocator pair the rewriter names over a cut FMallocBinned3 (ue_malloc.py tls_pair); any other pair passes through",
          void, os_SetMemoryAllocatorForThreadLocal, void *(*a)(size_t, size_t), void (*f)(void *, size_t)) {
    static void (*real)(void *(*)(size_t, size_t), void (*)(void *, size_t));
    if (!real) real = (void (*)(void *(*)(size_t, size_t), void (*)(void *, size_t)))guest_sym("_ZN2nn2os32SetMemoryAllocatorForThreadLocalEPFPvmmEPFvS1_mE");
    const module_t *mm = NULL;
    for (int i = 0; i < g_nmod; i++) if (!strcmp(g_mod[i].name, "main")) mm = &g_mod[i];
    if (mm && mm->ue_tls_alloc && (uintptr_t)a == (uintptr_t)(mm->base + mm->ue_tls_alloc) && (uintptr_t)f == (uintptr_t)(mm->base + mm->ue_tls_free) && atomic_load(&g_taken) && g_zone) {
        static int once; if (!once++) LOG("%s: thread-local storage memory from the host zone, not the game's allocator pair (%p / %p): Unreal's allocator runs on the host", g_what, (void *)a, (void *)f);
        a = tls_alloc; f = tls_free;
    } else { static int once; if (!once++) LOG("nn::os::SetMemoryAllocatorForThreadLocal: the game's own allocator pair (%p / %p) passes through", (void *)a, (void *)f); }
    if (!real) die("nn::os::SetMemoryAllocatorForThreadLocal: no module defines it");
    real(a, f);
}
