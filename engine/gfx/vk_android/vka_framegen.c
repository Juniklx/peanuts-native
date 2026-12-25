// Frame generation in the present (Lossless Scaling's LSFG, ported from Eden in engine/gfx/vk_android/lsfg, GPL-3.0-or-later): the present thread hands each game frame here
// before it presents it (vka_fg_frame, one call in vka_present.c present_main). The frame's picture (the window texture's crop) is copied into the chain's input, the shared
// passes run, and the generated frames between the previous game frame and this one are written to images of their own, which the present shows before the game frame,
// each held for an equal share of the game's measured frame interval (display timing). The work is one command buffer per game frame on the replay's queue: it waits for the
// frame's own timeline value as the present does, and the presents after it read the outputs in queue order behind a full barrier. Off by default; the user's own
// Lossless.dll (the launcher finds it and passes DM_LSFG_DLL) is read once. Without NX_LSFG (a build without the GPL folder) every call reports "not in this build".
// Settings: DM_LSFG=1, DM_LSFG_MULT=2..4, DM_LSFG_TARGET=0|fps, DM_LSFG_FLOW=0 (auto: the optical flow at the game's own resolution) or 25..100 (%), changed while running by
// nxhost_framegen_set (the launcher's in-game settings). What makes the generated frames is a backend (vka_fg_backend.h, picked once by DM_FG_BACKEND); the rest is shared
#include "vka.h"
#include "vk_android.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#ifdef NX_LSFG
#include "lsfg/lsfg.h"
#include "vka_fg_pace.h"   // closed-loop pacing math
#include "vka_fg_backend.h"   // what makes the generated frames: LSFG here
#include "lsfg/lsfg_copy_plan.h"
#include "lsfg/lsfg_quality.h"
#include "vka_fg_phase.h"
#include "vka_fg_resample.h"
#endif

static _Atomic int g_on = -1, g_mult = 2, g_target, g_flow = 75, g_state;   // g_state: 0 off, 1 generating, 2 on and not generating, -1 unavailable
static char g_reason[256] = "off";
static pthread_mutex_t g_rmu = PTHREAD_MUTEX_INITIALIZER;
static void reason(const char *fmt, const char *a) { pthread_mutex_lock(&g_rmu); snprintf(g_reason, sizeof g_reason, fmt, a); pthread_mutex_unlock(&g_rmu); }

static void settings_init(void) {
    int exp = -1;
    if (atomic_load(&g_on) != -1) return;
    const char *e;
    if ((e = getenv("DM_LSFG_MULT"))) atomic_store(&g_mult, atoi(e));
    if ((e = getenv("DM_LSFG_TARGET"))) atomic_store(&g_target, atoi(e));
    if ((e = getenv("DM_LSFG_FLOW"))) atomic_store(&g_flow, atoi(e));
    e = getenv("DM_LSFG");
    atomic_compare_exchange_strong(&g_on, &exp, e && atoi(e) ? 1 : 0);
}

// let window display policy observe initialized requested FG state independently of rendering warm-up.
int nxhost_framegen_enabled(void) { settings_init(); return atomic_load(&g_on) > 0; }

void nxhost_framegen_set(int on, int multiplier, int target_rate, int flow_pct) {
    atomic_store(&g_mult, multiplier < 2 ? 2 : multiplier > 4 ? 4 : multiplier);
    atomic_store(&g_target, target_rate < 0 ? 0 : target_rate);
    atomic_store(&g_flow, flow_pct <= 0 ? 0 : flow_pct < 25 ? 25 : flow_pct > 100 ? 100 : flow_pct);
    atomic_store(&g_on, on ? 1 : 0);
    VLOG("frame generation: %s, x%d, target %d fps, flow %d%%", on ? "on" : "off", atomic_load(&g_mult), atomic_load(&g_target), atomic_load(&g_flow));
}

int nxhost_framegen_status(char *buf, int n) {
    settings_init();
    int st = atomic_load(&g_state);
    if (buf && n > 0) { pthread_mutex_lock(&g_rmu); snprintf(buf, (size_t)n, "%s", g_reason); pthread_mutex_unlock(&g_rmu); }
    return st;
}

#ifdef NX_LSFG
static _Atomic int g_fg_capture_request;
#endif
int vka_fg_request_capture(void) {
#ifdef NX_LSFG
    const char *enable = getenv("DM_LSFG_CAPTURE_PAD");
    if (!enable || !atoi(enable) || atomic_load(&g_on) <= 0) return 0;
    atomic_store(&g_fg_capture_request, 1);
    return 1;
#else
    return 0;
#endif
}

#ifndef NX_LSFG
int vka_fg_frame(uint64_t serial, const int *crop, double period, uint64_t fence, int format,
                 double acq_s, double game_wait_s, uint64_t source_ns, int prev_present_ok, vka_img **gen, vka_img **replacement, double *hold, double *out_period, uint64_t *wait_ns) {
    (void)serial; (void)crop; (void)period; (void)fence; (void)format; (void)acq_s; (void)game_wait_s; (void)gen;
    settings_init(); *replacement = NULL; *hold = 0; *out_period = 0; *wait_ns = 0;
    if (atomic_load(&g_on) > 0) { atomic_store(&g_state, -1); reason("%s", "not in this build (built without NX_LSFG)"); vka_fps_fg(-1, 1); }
    return 0;
}
const char *nxhost_framegen_backend(void) { return ""; }
void nxhost_framegen_backend_set(const char *name) { (void)name; }
#else
enum { NFG = 3 };
typedef struct { lsfg_gpu_trace t; uint64_t frame; unsigned motion; int flow, paired, pending, copy_kind, source_format; } fg_gpu_sample;
static struct {
    int state;                         // 0 not tried, 1 ready (a backend loaded: be), -1 unavailable
    int ask;                           // the ask be was picked with (VKA_FG_ASK_*), valid while state is not 0: a different one chosen in game picks again
    const vka_fg_backend *be; int built; VkExtent2D ext; int flow;   // built: be is made for ext (and flow, when it uses one)
    vka_img *out[LSFG_MAX_GENERATIONS]; VkImageView out_view[LSFG_MAX_GENERATIONS];
    VkCommandPool pool; struct { VkCommandBuffer cb; VkFence fence; vka_img *held; int submitted; fg_gpu_sample sample; } fr[NFG]; unsigned fi;
    lsfg_pacer pacer; uint64_t count; uint32_t warm_streak; size_t prev_ng;   // prev_ng
    vkfg_phase phase;
    vkfg_rs resample;
    uint64_t rs_pairs, rs_fallback, rs_interpolated, rs_previous, rs_current, rs_replaced;
    double rs_error_ns;
    uint64_t rs_v10_pairs, rs_v10_saved, rs_v10_blocks[6];
    uint64_t phase_counts[6], phase_resets, phase_valid;
    double phase_mid_error, phase_selected_error;
    double out_period, longer_since;   // the output period the window's frame rate is set for, and since when a longer one is wanted
} F;

// Dedicated query pool, present-thread only. Three disjoint ranges follow
// the existing command-buffer/fence ring; no additional GPU waits.
static struct {
    int state;
    unsigned bits;
    VkQueryPool pool;
    PFN_vkCmdWriteTimestamp write;
    PFN_vkCmdResetQueryPool reset;
    PFN_vkGetQueryPoolResults get;
    uint64_t serial;
} fgq;
static int fgq_init(void) {
    if (fgq.state) return fgq.state > 0;
    fgq.state = -1;
    uint32_t n = 0;
    vk.vkGetPhysicalDeviceQueueFamilyProperties(V.pd, &n, NULL);
    if (!n || V.qf >= n || !(V.props.limits.timestampPeriod > 0)) goto unsupported;
    VkQueueFamilyProperties *p = calloc(n, sizeof *p);
    if (!p) goto unsupported;
    vk.vkGetPhysicalDeviceQueueFamilyProperties(V.pd, &n, p);
    if (V.qf < n) fgq.bits = p[V.qf].timestampValidBits;
    free(p);
    if (!fgq.bits || fgq.bits > 64) goto unsupported;
    fgq.write = (PFN_vkCmdWriteTimestamp)vk.vkGetDeviceProcAddr(V.dev, "vkCmdWriteTimestamp");
    fgq.reset = (PFN_vkCmdResetQueryPool)vk.vkGetDeviceProcAddr(V.dev, "vkCmdResetQueryPool");
    fgq.get = (PFN_vkGetQueryPoolResults)vk.vkGetDeviceProcAddr(V.dev, "vkGetQueryPoolResults");
    PFN_vkCreateQueryPool create = (PFN_vkCreateQueryPool)vk.vkGetDeviceProcAddr(V.dev, "vkCreateQueryPool");
    VkQueryPoolCreateInfo ci = {VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, .queryType = VK_QUERY_TYPE_TIMESTAMP, .queryCount = NFG * LSFG_T_MAX};
    if (!fgq.write || !fgq.reset || !fgq.get || !create || create(V.dev, &ci, NULL, &fgq.pool)) goto unsupported;
    fgq.state = 1;
    VLOG("FG-V12 GPU profiler: timestamp bits %u, period %.6f ns", fgq.bits, (double)V.props.limits.timestampPeriod);
    return 1;
unsupported:
    VLOG("FG-V12 GPU profiler: timestamp queries unavailable; rendering unchanged");
    return 0;
}
static void fgq_collect(fg_gpu_sample *s) {
    if (!s->pending) return;
    s->pending = 0;
    uint64_t ticks[LSFG_T_MAX];
    lsfg_gpu_trace *t = &s->t;
    VkResult r = fgq.get(V.dev, t->pool, t->base, t->n, sizeof ticks, ticks, sizeof ticks[0], VK_QUERY_RESULT_64_BIT);
    if (r != VK_SUCCESS || t->n < 2 || t->kind[t->n-1] != LSFG_T_END) {
        VLOG("FG-V12 GPU sample unavailable: result %d marks %u", r, t->n);
        return;
    }
    double ms[LSFG_T_KINDS] = {0}, levels[7] = {0}, total = 0;
    for (uint32_t i = 1; i < t->n; i++) {
        double d = lsfg_tick_delta(ticks[i-1], ticks[i], fgq.bits) * (double)V.props.limits.timestampPeriod / 1e6;
        ms[t->kind[i]] += d; total += d;
        if (t->level[i] < 7) levels[t->level[i]] += d;
    }
    double correction = ms[LSFG_T_OCC_MASK] + ms[LSFG_T_OCC_APPLY];
    double generate_total = ms[LSFG_T_GENERATE_SYNC] + ms[LSFG_T_GENERATE] + correction + ms[LSFG_T_OCC_AB];
    VLOG("FG-V20 GPU: frame %llu flow %d motion %u original %.3f mask %.3f apply %.3f correction %.3f capture_copy %.3f ms",
         (unsigned long long)s->frame,s->flow,s->motion,ms[LSFG_T_GENERATE],ms[LSFG_T_OCC_MASK],ms[LSFG_T_OCC_APPLY],correction,ms[LSFG_T_OCC_AB]);
    VLOG("FG-V12 GPU: frame %llu flow %d paired %d motion %u marks %u total %.3f ms; copy %.3f mip %.3f alpha %.3f beta %.3f gamma %.3f delta %.3f gamma+delta %.3f generate %.3f endpoint %.3f tail %.3f ms",
         (unsigned long long)s->frame, s->flow, s->paired, s->motion, t->n, total,
         ms[LSFG_T_INPUT_SYNC] + ms[LSFG_T_COPY], ms[LSFG_T_MIP], ms[LSFG_T_ALPHA], ms[LSFG_T_BETA],
         ms[LSFG_T_GAMMA], ms[LSFG_T_DELTA], ms[LSFG_T_PAIRED], generate_total, ms[LSFG_T_ENDPOINT], ms[LSFG_T_END]);
    VLOG("FG-V13 input GPU: frame %llu flow %d motion %u path %s source VkFormat %d sync %.3f transfer %.3f ms",
         (unsigned long long)s->frame, s->flow, s->motion,
         s->copy_kind == 2 ? "own-format-copy" : s->copy_kind == 1 ? "same-format-copy" : "blit",
         s->source_format, ms[LSFG_T_INPUT_SYNC], ms[LSFG_T_COPY]);
    VLOG("FG-V14 levels GPU: frame %llu flow %d motion %u reused seeds %u; fine-to-coarse L0 %.3f L1 %.3f L2 %.3f L3 %.3f L4 %.3f L5 %.3f L6 %.3f ms",
         (unsigned long long)s->frame, s->flow, s->motion, t->reused_seeds,
         levels[0], levels[1], levels[2], levels[3], levels[4], levels[5], levels[6]);
    VLOG("FG-V15 generate GPU: frame %llu flow %d motion %u scoped %u split %u sync %.3f dispatch %.3f inclusive %.3f ms",
         (unsigned long long)s->frame, s->flow, s->motion, t->scoped_generations, t->split_generate,
         ms[LSFG_T_GENERATE_SYNC], ms[LSFG_T_GENERATE] + correction + ms[LSFG_T_OCC_AB], generate_total);
}
static lsfg_gpu_trace *fgq_begin(unsigned k, VkCommandBuffer cb, uint64_t frame, int flow) {
    int every = VKA_ENV("DM_LSFG_GPU_PROFILE", 0);
    if (every <= 0 || (++fgq.serial - 1) % (unsigned)every || !fgq_init()) return NULL;
    fg_gpu_sample *s = &F.fr[k].sample;
    *s = (fg_gpu_sample){.frame=frame, .flow=flow, .paired=VKA_ENV("DM_LSFG_PAIR_BARRIERS", 0)!=0};
    s->t.pool = fgq.pool; s->t.write = fgq.write; s->t.base = k * LSFG_T_MAX;
    s->t.split_generate = VKA_ENV("DM_LSFG_GENERATE_SPLIT_PROFILE", 0) != 0;
    fgq.reset(cb, fgq.pool, s->t.base, LSFG_T_MAX);
    lsfg_trace_mark(&s->t, cb, LSFG_T_START);
    return &s->t;
}

// The generator: the one running ("lsfg", "zerofg"; "" before one loaded or when none could), for the launcher's overlay. A choice made in game
// (nxhost_framegen_backend_set: "lsfg", "zerofg" or "auto") drops the running one at the next game frame and picks again, as DM_FG_BACKEND does at the start
static _Atomic int g_backend = -1, g_live_ask = -1;
const char *nxhost_framegen_backend(void) { int b = atomic_load(&g_backend); return b < 0 ? "" : vka_fg_backend_name(b); }
void nxhost_framegen_backend_set(const char *name) {
    int ask = vka_fg_backend_ask(name);
    if (ask == VKA_FG_ASK_UNKNOWN) { VRED("frame generation: generator %s chosen in game is not lsfg, zerofg or auto: ignored", name ? name : "(null)"); return; }
    atomic_store(&g_live_ask, ask);
}

static double mono_s(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void unavailable(const char *why, const char *a) { F.state = -1; atomic_store(&g_backend, -1); reason(why, a); atomic_store(&g_state, -1); VRED("frame generation unavailable: %s", g_reason); }

// The device must have what the shaders use (Float16, StorageImageExtendedFormats, StorageImageWriteWithoutFormat), null descriptors, and storage images of the chain's formats
static const char *device_miss(void) {
    VkPhysicalDeviceVulkan12Features f12 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    VkPhysicalDeviceFeatures2 f2 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &f12};
    vk.vkGetPhysicalDeviceFeatures2(V.pd, &f2);
    const char *miss = !f12.shaderFloat16 ? "shaderFloat16" : !f2.features.shaderStorageImageExtendedFormats ? "shaderStorageImageExtendedFormats"
                     : !f2.features.shaderStorageImageWriteWithoutFormat ? "shaderStorageImageWriteWithoutFormat" : !V.null_desc ? "null descriptors (robustness2)" : NULL;
    VkFormat fmts[3] = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8_UNORM, VK_FORMAT_R16G16B16A16_SFLOAT};
    for (int i = 0; i < 3 && !miss; i++) {
        VkFormatProperties fp; vk.vkGetPhysicalDeviceFormatProperties(V.pd, fmts[i], &fp);
        if (!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) || !(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)) miss = "storage images of R8, RGBA8 or RGBA16F";
    }
    return miss;
}

// ---------- LSFG, the backend that reads the player's Lossless.dll ----------
static struct { lsfg_modules mods; lsfg_chain *chain; int loaded; } L;
static int lsfg_load(char *why, int n) {
    const char *miss = device_miss();
    if (miss) { snprintf(why, (size_t)n, "the GPU lacks %s", miss); return 0; }
    if (L.loaded) return 1;   // picked again in the same run (a switch back from ZeroFG in game): the DLL's modules are still here
    const char *path = getenv("DM_LSFG_DLL");
    if (!path || !*path) { snprintf(why, (size_t)n, "%s", "no Lossless.dll (the launcher looks in Documents/Emulation/bios, Switch2 and the app's files; or pick it in the launcher)"); return 0; }
    uint64_t t0 = now_ns();
    int r = lsfg_dll_load(path, &L.mods);
    if (r) { snprintf(why, (size_t)n, "%s: %s", path, lsfg_status_name(r)); return 0; }
    VLOG("frame generation: %d shaders from %s (%.1f ms)", L.mods.n, path, (now_ns() - t0) / 1e6);
    L.loaded = 1;
    return 1;
}
static int lsfg_build(VkExtent2D e, int flow, vka_img *const outs[LSFG_MAX_GENERATIONS], VkImageView views[LSFG_MAX_GENERATIONS]) {
    VkImage imgs[LSFG_MAX_GENERATIONS];
    for (int i = 0; i < LSFG_MAX_GENERATIONS; i++) imgs[i] = outs[i]->img;
    uint64_t t0 = now_ns();
    L.chain = lsfg_chain_new(&L.mods, e, flow ? flow / 100.0f : 1.0f, imgs, views);
    if (!L.chain) return 0;
    VLOG("frame generation: chain for %ux%u made in %.1f ms", e.width, e.height, (now_ns() - t0) / 1e6);
    return 1;
}
static VkImage lsfg_input(uint64_t count) { return lsfg_chain_input(L.chain, count); }
static size_t lsfg_record(VkCommandBuffer cb, unsigned slot, uint64_t count, int warm, size_t ng) {
    (void)slot;
    if (warm) lsfg_chain_shared(L.chain, cb, count, 1);
    for (size_t g = 0; g < ng; g++) lsfg_chain_generate(L.chain, cb, count, ng, g);
    return ng;
}
static void lsfg_free(void) { lsfg_chain_free(L.chain); L.chain = NULL; }
static int lsfg_debug(lsfg_dbg_img *out, int max) { return lsfg_chain_debug_images(L.chain, out, max); }
static const vka_fg_backend LSFG = {"lsfg", NFG, 1, lsfg_load, lsfg_build, NULL, lsfg_input, lsfg_record, lsfg_free, lsfg_debug};

// The backend, picked once when frame generation first runs (DM_FG_BACKEND, vka_fg_backend.h); one log line says which and why
#ifdef NX_ZEROFG
extern const vka_fg_backend vka_fg_zerofg;   // vka_fg_zerofg.c
#endif
static const vka_fg_backend *const BACKENDS[VKA_FG_NBACKENDS] = {[VKA_FG_LSFG] = &LSFG,
#ifdef NX_ZEROFG
    [VKA_FG_ZEROFG] = &vka_fg_zerofg,
#endif
};
static int load(void) {
    if (F.state) return F.state > 0;
    const char *e = getenv("DM_FG_BACKEND");
    int live = atomic_load(&g_live_ask), ask = vka_fg_backend_ask(e), built[VKA_FG_NBACKENDS], order[VKA_FG_NBACKENDS];
    if (live >= 0) { ask = live; e = vka_fg_ask_name(live); }   // chosen in game since the start
    F.ask = ask;
    for (int b = 0; b < VKA_FG_NBACKENDS; b++) built[b] = BACKENDS[b] != NULL;
    if (ask == VKA_FG_ASK_UNKNOWN) VRED("frame generation: DM_FG_BACKEND=%s is not lsfg, zerofg or auto: auto", e);
    int n = vka_fg_backend_order(ask, built, order);
    if (!n) { unavailable("DM_FG_BACKEND=%s: not in this build", e); return 0; }
    char why[VKA_FG_NBACKENDS][200];
    for (int i = 0; i < n; i++) {
        const vka_fg_backend *b = BACKENDS[order[i]];
        why[i][0] = 0;
        if (!b->load(why[i], (int)sizeof why[i])) continue;
        if (ask == VKA_FG_ASK_LSFG || ask == VKA_FG_ASK_ZEROFG) VLOG("frame generation: %s (DM_FG_BACKEND=%s)", b->name, e);
        else if (!i) VLOG("frame generation: %s (auto: %s)", b->name, order[i] == VKA_FG_LSFG ? "Lossless.dll loaded" : "LSFG is not in this build");
        else VLOG("frame generation: %s (auto: %s not available: %s)", b->name, BACKENDS[order[0]]->name, why[0]);
        F.be = b; F.state = 1; atomic_store(&g_backend, order[i]);
        return 1;
    }
    if (n == 1) { unavailable("%s", why[0]); return 0; }
    char all[420]; snprintf(all, sizeof all, "%s: %s; %s: %s", BACKENDS[order[0]]->name, why[0], BACKENDS[order[1]]->name, why[1]);
    unavailable("%s", all);
    return 0;
}

static void teardown(void) {
    if (!F.built && !F.out[0]) return;
    vka_queue_idle();   // (a CPU wait: a gate holding the queue opens, vka_dev.c)
    for (int i = 0; i < NFG; i++) if (F.fr[i].held) { vka_tex_drop(F.fr[i].held); F.fr[i].held = NULL; }
    if (F.be) F.be->free();
    F.built = 0;
    for (int i = 0; i < LSFG_MAX_GENERATIONS; i++) {
        if (F.out_view[i]) vk.vkDestroyImageView(V.dev, F.out_view[i], NULL);
        F.out_view[i] = VK_NULL_HANDLE;
        if (F.out[i]) vka_tex_drop(F.out[i]);   // the last reference: destroyed by vka_tex.c (with the views the present made of it)
        F.out[i] = NULL;
    }
    vkfg_phase_reset(&F.phase); vkfg_rs_reset(&F.resample);
    lsfg_pacer_reset(&F.pacer); F.count = 0; F.warm_streak = 0; F.prev_ng = 0; F.out_period = 0; F.longer_since = 0;
}

// An output as a vka_img, so the present shows it as it shows the window texture (blit or the rotated copy) and keeps it alive while it reads it
static vka_img *out_new(VkExtent2D e, int i, VkImageView *view) {
    vka_img *im = calloc(1, sizeof *im);
    if (!im) return NULL;
    im->serial = 0xF6000000ull + (uint64_t)i; im->refs = 1; im->inited = 1; im->gpu_owned = 1;
    im->f = (vka_fmt){VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM, 0, 0, 4, 1, 1};
    im->d.target = NVN_TEXTURE_TARGET_2D; im->d.width = e.width; im->d.height = e.height;
    im->usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    im->aspect = VK_IMAGE_ASPECT_COLOR_BIT; im->w = e.width; im->h = e.height; im->depth = im->layers = im->levels = im->samples = 1;
    VkImageCreateInfo ci = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = im->f.vk, .extent = {e.width, e.height, 1}, .mipLevels = 1, .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = im->usage};
    VkResult r = vk.vkCreateImage(V.dev, &ci, NULL, &im->img);
    VkMemoryRequirements mr = {0}; if (!r) vk.vkGetImageMemoryRequirements(V.dev, im->img, &mr);
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = vka_mem_type(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 0)};
    if (!r && ai.memoryTypeIndex == UINT32_MAX) r = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    if (!r) r = vk.vkAllocateMemory(V.dev, &ai, NULL, &im->m.dm);   // its own allocation (vka_imem with no block; size 0: not in the image memory stats)
    if (!r) r = vk.vkBindImageMemory(V.dev, im->img, im->m.dm, 0);
    VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = im->img, .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = im->f.vk, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    if (!r) r = vk.vkCreateImageView(V.dev, &vi, NULL, view);
    if (r) { VRED("frame generation: output image %ux%u: %d", e.width, e.height, r); vka_tex_drop(im); return NULL; }
    return im;
}
vka_img *vka_fg_image_new(VkExtent2D e, int i, VkImageView *view) { return out_new(e, i, view); }   // for a backend's own images (vka_fg_backend.h)

static VkFormat raw_unorm_twin(VkFormat f) {   // as vka_present.c's
    switch (f) {
    case VK_FORMAT_R8G8B8A8_SRGB: return VK_FORMAT_R8G8B8A8_UNORM;
    case VK_FORMAT_B8G8R8A8_SRGB: return VK_FORMAT_B8G8R8A8_UNORM;
    case VK_FORMAT_A8B8G8R8_SRGB_PACK32: return VK_FORMAT_A8B8G8R8_UNORM_PACK32;
    default: return f;
    }
}
// The window texture's own format when it shares an image of another format (vka_tex.c same_shape; vka_present.c present_fmt presents it through a view in that format),
// else VK_FORMAT_UNDEFINED. Fire Emblem Fortune's Weave's RGBA8 window textures can lie over its A2B10G10R10 target's image when that image is still alive at their first
// use: a blit reads the image's format, the chain got the RGBA8 bits as 10:10:10:2, and every generated frame was blue/violet noise while the game's own frames were clean.
static VkFormat own_fmt(const vka_img *im, int format) {
    VkFormat own = raw_unorm_twin(im->f.vk); vka_fmt wf;
    if (!format || !VKA_ENV("DM_VK_FG_OWNFMT", 1) || !vka_fmt_of(format, &wf)) return VK_FORMAT_UNDEFINED;
    VkFormat w = raw_unorm_twin(wf.vk);
    if (w == own || !(vkfl_has(&im->fl, im->f.vk, w) || vkfl_has(&im->fl, im->f.vk, wf.vk))) return VK_FORMAT_UNDEFINED;
    return w;
}

static int rebuild_now(VkExtent2D e, int flow);
// On the present thread, which the game's thread waits for: the gates' time stands still meanwhile (vka_gate_host_stall), or a GPU wait for the game's next signal
// ran out during the chain's 327 ms and banned its event for the rest of the run
static int rebuild(VkExtent2D e, int flow) { vka_gate_host_stall(1); int ok = rebuild_now(e, flow); vka_gate_host_stall(0); return ok; }
static int rebuild_now(VkExtent2D e, int flow) {
    teardown();
    for (int i = 0; i < LSFG_MAX_GENERATIONS; i++) if (!(F.out[i] = out_new(e, i, &F.out_view[i]))) { teardown(); return 0; }
    if (!F.be->build(e, flow, F.out, F.out_view)) { teardown(); return 0; }
    F.built = 1; F.ext = e; F.flow = flow;
    return 1;
}

// DM_LSFG_DUMP=<n> (live; set it again to another value to dump again): the next n game frames that generate write their chain's images and their generated frames as
// PNGs into the DM_CTL folder (lsfg-<count>-<name>.png), after the frame generation's submission is done; the present waits for it (a diagnostic: the frame hitches).
// RGBA8 as it is, R8 as grey, RGBA16F (motion) channel by channel as grey around 128 scaled to the largest magnitude, logged
static float half_f(uint16_t h) {
    uint32_t s = h >> 15, e = h >> 10 & 31, m = h & 1023; float v = e == 0 ? m / 16777216.0f : e == 31 ? 65504.0f : (1.0f + m / 1024.0f) * (float)(1u << e) / 32768.0f;
    return s ? -v : v;
}
static void fg_dump(unsigned k, uint64_t count, size_t ng, int compact) {
    static int disabled;
    if (disabled) return;
    lsfg_dbg_img im[16]; int n = F.be->debug_images ? F.be->debug_images(im, 12) : 0;
    if (compact && n >= 2) {
        // Chain snapshots are parity-indexed; name the actual temporal endpoints.
        lsfg_dbg_img previous = im[(count-1)%2], current = im[count%2];
        previous.name = "previous"; current.name = "current";
        im[0] = previous; im[1] = current;
        if (compact == 1) n = 2; // mode 2 retains all motion fields
    }
    for (size_t g = 0; g < ng && n < 16; g++) { static const char *gn[3] = {"gen0", "gen1", "gen2"}; im[n++] = (lsfg_dbg_img){F.out[g]->img, F.ext, VK_FORMAT_R8G8B8A8_UNORM, gn[g]}; }
    VkDeviceSize off[16], tot = 0;
    for (int i = 0; i < n; i++) { int bpp = im[i].fmt == VK_FORMAT_R8_UNORM ? 1 : im[i].fmt == VK_FORMAT_R16G16B16A16_SFLOAT ? 8 : 4; off[i] = tot; tot += ((VkDeviceSize)im[i].ext.width * im[i].ext.height * bpp + 255) & ~(VkDeviceSize)255; }
    if (vk.vkWaitForFences(V.dev, 1, &F.fr[k].fence, VK_TRUE, 2000000000ull) != VK_SUCCESS) {
        VLOG("FG-V16 capture: skipped, input fence not ready"); return;
    }
    VkBuffer buf = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; void *map = NULL; VkCommandBuffer cb = VK_NULL_HANDLE; VkFence fe = VK_NULL_HANDLE;
    VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = tot, .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT};
    VkResult r = vk.vkCreateBuffer(V.dev, &bi, NULL, &buf);
    VkMemoryRequirements mr = {0}; if (!r) vk.vkGetBufferMemoryRequirements(V.dev, buf, &mr);
    uint32_t t = vka_mem_type(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, 0);
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = mr.size, .memoryTypeIndex = t};
    if (!r && t == UINT32_MAX) r = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    if (!r) r = vk.vkAllocateMemory(V.dev, &ai, NULL, &mem);
    if (!r) r = vk.vkBindBufferMemory(V.dev, buf, mem, 0);
    if (!r) r = vk.vkMapMemory(V.dev, mem, 0, VK_WHOLE_SIZE, 0, &map);
    static VkCommandBuffer dcb;   // (one for every dump, from the frame generation's pool: the table has no vkFreeCommandBuffers)
    VkCommandBufferAllocateInfo ca = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = F.pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1};
    if (!r && !dcb) r = vk.vkAllocateCommandBuffers(V.dev, &ca, &dcb);
    cb = dcb; if (!r) vk.vkResetCommandBuffer(cb, 0);
    VkFenceCreateInfo fi = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    if (!r) r = vk.vkCreateFence(V.dev, &fi, NULL, &fe);
    if (!r) {
        VkCommandBufferBeginInfo cbi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
        vk.vkBeginCommandBuffer(cb, &cbi); vka_barrier(cb);
        for (int i = 0; i < n; i++) { VkBufferImageCopy c = {off[i], 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0, 0, 0}, {im[i].ext.width, im[i].ext.height, 1}}; vk.vkCmdCopyImageToBuffer(cb, im[i].img, VK_IMAGE_LAYOUT_GENERAL, buf, 1, &c); }
        VkMemoryBarrier mb = {VK_STRUCTURE_TYPE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT, .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
        vk.vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, NULL, 0, NULL);
        vk.vkEndCommandBuffer(cb);
        VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb};
        pthread_mutex_lock(&V.qmu); r = vk.vkQueueSubmit(V.q, 1, &si, fe); pthread_mutex_unlock(&V.qmu);
        if (!r) {
            r = vk.vkWaitForFences(V.dev, 1, &fe, VK_TRUE, 2000000000ull);
            // On a timeout/error the command may still reference the readback.
            // Retain these objects until process exit and never reuse this CB.
            if (r) { disabled = 1; VLOG("FG-V16 capture: fence wait failed %d; readback retained, further dumps disabled", r); return; }
        }
    }
    char prefix[100];
    if (compact == 2) {
        static unsigned capture_id;
        snprintf(prefix, sizeof prefix, "lsfg-manual-%llu-%u-%llu", (unsigned long long)time(NULL),
            ++capture_id, (unsigned long long)count);
    } else snprintf(prefix, sizeof prefix, "lsfg-%llu", (unsigned long long)count);
    char line[600]; int o = snprintf(line, sizeof line, "frame generation: dump of game frame %llu (%zu generated, %ux%u, flow %d%%):", (unsigned long long)count, ng, F.ext.width, F.ext.height, F.flow);
    for (int i = 0; !r && i < n; i++) {
        int w = (int)im[i].ext.width, h = (int)im[i].ext.height; uint8_t *rgb = malloc((size_t)w * h * 3); if (!rgb) break;
        const uint8_t *s = (const uint8_t *)map + off[i]; float mx[3] = {0, 0, 0};
        if (im[i].fmt == VK_FORMAT_R16G16B16A16_SFLOAT) {
            if (compact == 2) {
                // Raw half-float channels: no rescaling, clipping or semantic guesses.
                char raw[1200]; size_t bytes = (size_t)w * h * 8;
                snprintf(raw, sizeof raw, "%s/%s-%s-%dx%d-rgba16f.bin", vka_ctl_dir(), prefix, im[i].name, w, h);
                FILE *fp = fopen(raw, "wb");
                int saved = 0;
                if (fp) {
                    saved = fwrite(s, 1, bytes, fp) == bytes;
                    if (fclose(fp)) saved = 0;
                    if (!saved) remove(raw);
                }
                VLOG("FG-V17 raw: %s %dx%d VkFormat %d %zu bytes %s", im[i].name, w, h, im[i].fmt, bytes, saved ? raw : "(not written)");
            }
            const uint16_t *p = (const uint16_t *)s;
            for (size_t q = 0; q < (size_t)w * h; q++) for (int c = 0; c < 3; c++) { float v = fabsf(half_f(p[4 * q + c])); if (v > mx[c] && v < 65504.0f) mx[c] = v; }
            for (size_t q = 0; q < (size_t)w * h; q++) for (int c = 0; c < 3; c++) { float v = mx[c] > 0 ? half_f(p[4 * q + c]) / mx[c] : 0; if (v > 1) v = 1; if (v < -1) v = -1; rgb[3 * q + c] = (uint8_t)(128 + v * 127); }
        } else if (im[i].fmt == VK_FORMAT_R8_UNORM) { for (size_t q = 0; q < (size_t)w * h; q++) rgb[3 * q] = rgb[3 * q + 1] = rgb[3 * q + 2] = s[q]; }
        else { for (size_t q = 0; q < (size_t)w * h; q++) { rgb[3 * q] = s[4 * q]; rgb[3 * q + 1] = s[4 * q + 1]; rgb[3 * q + 2] = s[4 * q + 2]; } }
        char path[1200]; snprintf(path, sizeof path, "%s/%s-%s.png", vka_ctl_dir(), prefix, im[i].name);
        int ok = vka_png_rgb(path, rgb, w, h); free(rgb);
        if (o < (int)sizeof line) o += snprintf(line + o, sizeof line - (size_t)o, " %s %dx%d%s", im[i].name, w, h, ok ? "" : " (not written)");
        if (im[i].fmt == VK_FORMAT_R16G16B16A16_SFLOAT && o < (int)sizeof line) o += snprintf(line + o, sizeof line - (size_t)o, " [max %.3g %.3g %.3g]", mx[0], mx[1], mx[2]);
    }
    if (r) VLOG("frame generation: dump of game frame %llu failed (%d)", (unsigned long long)count, r); else VLOG("%s", line);
    if (compact == 2 && !r) VLOG("FG-V17 capture prefix: %s/%s", vka_ctl_dir(), prefix);
    if (fe) vk.vkDestroyFence(V.dev, fe, NULL);
    if (buf) vk.vkDestroyBuffer(V.dev, buf, NULL);
    if (mem) vk.vkFreeMemory(V.dev, mem, NULL);
}

static int fence_step(void *f) { return (int)vk.vkWaitForFences(V.dev, 1, (VkFence *)f, VK_TRUE, 100000000ull); }
int vka_fg_frame(uint64_t serial, const int *crop, double period, uint64_t fence, int format,
                 double acq_s, double game_wait_s, uint64_t source_ns, int prev_present_ok, vka_img **gen, vka_img **replacement, double *hold, double *out_period, uint64_t *wait_ns) {
    settings_init();
    *replacement = NULL; *hold = 0; *out_period = 0; *wait_ns = 0;
    if (vka_hung()) return 0;
    int on = atomic_load(&g_on) > 0, mult = atomic_load(&g_mult), target = atomic_load(&g_target), flow = atomic_load(&g_flow);
    int live = atomic_load(&g_live_ask);
    if (F.state && vka_fg_backend_switch(live, F.ask)) {   // another generator chosen in game: drop this one (or its failure) and pick again
        VLOG("frame generation: %s chosen in game (was %s)", vka_fg_ask_name(live), F.be ? F.be->name : "unavailable");
        teardown(); F.state = 0; F.be = NULL; atomic_store(&g_backend, -1);
    }
    if (!on) {
        if (F.built) { teardown(); VLOG("frame generation off"); }
        // Off forgets a failure (LSFG without its DLL, say): the overlay and the panel say off, and the next on tries the choice again
        if (F.state < 0) { F.state = vka_fg_state_when_off(F.state); F.be = NULL; atomic_store(&g_backend, -1); }
        atomic_store(&g_state, 0); reason("%s", "off");
        vka_fps_fg(0, 1);
        return 0;
    }
    if (!load()) { vka_fps_fg(-1, 1); return 0; }
    // The game's frame period is never shorter than the host's frame limit allows (hle_fpslock.c): a game that asks for interval 1 (16.7 ms) but is held to 30 fps has two
    // refreshes of a 60 Hz panel a frame, room for one generated frame, and its output rate is 60, not 120. Donkey Kong Bananza's presents ride the host's tick
    // (DM_PRESENT_INTERVAL=display, 8.3 ms at 120 Hz) whatever its limit
    int nxhost_fps_limit_get(void) __attribute__((weak)), nxhost_fps_decoupled(void) __attribute__((weak));
    { int lim = &nxhost_fps_limit_get ? nxhost_fps_limit_get() : 0; if (lim > 0 && period < 1.0 / lim) period = 1.0 / lim; }
    // The window's frame rate: a shorter output period at once, a longer one only after it held for 2 s. DKB switches its own present interval between 1 and 2 (60 and
    // 30 fps) many times a minute, and each switch would change the panel's mode (120 <-> 60 Hz); the generated frames are paced by hold, not by the panel's rate
    double want = target > 0 ? 1.0 / target : period / (mult < 2 ? 2 : mult > 4 ? 4 : mult), tnow = mono_s();
    if (F.out_period <= 0 || want < F.out_period - 1e-4) { F.out_period = want; F.longer_since = 0; }
    else if (want > F.out_period + 1e-4) { if (!F.longer_since) F.longer_since = tnow; else if (tnow - F.longer_since >= 2.0) { F.out_period = want; F.longer_since = 0; } }
    else F.longer_since = 0;
    *out_period = F.out_period;
    vka_img *im = vka_tex_acquire(serial);
    if (!im) { vkfg_phase_reset(&F.phase); vkfg_rs_reset(&F.resample); return 0; }
    int cx = 0, cy = 0, cw = (int)im->w, ch = (int)im->h;
    if (crop && crop[2] > 0 && crop[3] > 0) { cx = crop[0]; cy = crop[1]; cw = crop[2]; ch = crop[3]; }
    if (im->rsc && crop && crop[2] > 0 && crop[3] > 0 && !vka_rs_rect(im, &cx, &cy, &cw, &ch)) { cx = cy = 0; cw = (int)im->w; ch = (int)im->h; }   // DM_RES_SCALE: the crop in a scaled window texture's pixels (the chain is then made at that size, as the present reads it)
    VkFormatProperties fp = {0}; vk.vkGetPhysicalDeviceFormatProperties(V.pd, im->f.vk, &fp);
    if (!im->inited || im->aspect != VK_IMAGE_ASPECT_COLOR_BIT || im->f.kind || im->samples != 1 || !(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT) || cw <= 0 || ch <= 0) {
        VRED_ONCE("frame generation: window texture serial %llu (format %#x) cannot be copied into the chain: not generating", (unsigned long long)im->serial, im->d.format);
        vka_tex_drop(im); vkfg_phase_reset(&F.phase); vkfg_rs_reset(&F.resample); F.warm_streak = 0; atomic_store(&g_state, 2); vka_fps_fg(2, 1); return 0;
    }
    // A window texture over an image of another format: copied bit for bit (both 32-bit formats, one sample) into the RGBA8 input (lsfg_chain.c LSFG_FORMAT), so the chain reads it in its own format.
    // Any other format has no such copy into the input: no frame generated
    VkFormat wv = own_fmt(im, format);
    if (wv && (wv != VK_FORMAT_R8G8B8A8_UNORM || !(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_TRANSFER_SRC_BIT) || !(im->usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT))) {
        VRED_ONCE("frame generation: window texture serial %llu (NVN format %#x, VkFormat %d) shares an image of VkFormat %d (owner serial %llu) and cannot be copied into the chain in its own format: not generating",
                  (unsigned long long)serial, format, wv, im->f.vk, (unsigned long long)im->serial);
        vka_tex_drop(im); vkfg_phase_reset(&F.phase); vkfg_rs_reset(&F.resample); F.warm_streak = 0; atomic_store(&g_state, 2); vka_fps_fg(2, 1); return 0;
    }
    if (wv) { static int told; if (!told++) VLOG("frame generation: window texture serial %llu (NVN format %#x, VkFormat %d) shares an image of VkFormat %d (owner serial %llu): copied in its own format",
                                                (unsigned long long)serial, format, wv, im->f.vk, (unsigned long long)im->serial); }
    VkExtent2D e = {(uint32_t)cw, (uint32_t)ch};
    if (!F.built || F.ext.width != e.width || F.ext.height != e.height || (F.be->uses_flow && F.flow != flow)) {
        if (!rebuild(e, flow)) { vka_tex_drop(im); unavailable("%s", "the frame generation chain could not be made (see the [RED] lines)"); vka_fps_fg(-1, 1); return 0; }
    }
    F.pacer.decoupled = &nxhost_fps_decoupled && nxhost_fps_decoupled();   // the game's speed follows its measured rate (hle_fpslock.c sead_rate), not only held by the limiter
    F.pacer.min_base = (float)VKA_ENV("DM_LSFG_MIN_FPS", 30);   // its floor (live)
    // FG-V1: keep the minimum-rate and warm-input checks, but shorten fixed 2x recovery after isolated stalls.
    F.pacer.fixed_recovery_s = VKA_ENV("DM_LSFG_FAST_RECOVERY", 1) ? 0.25f : 0.0f;
    // DM_VK_FG_REFRESH_CAP=0: no cap (a driver whose display timing reports a refresh the panel does not run at)
    uint64_t rns = VKA_ENV("DM_VK_FG_REFRESH_CAP", 1) ? vka_refresh_ns() : 0;
    int aligned = vka_fg_fixed_grid(mult, target, period, rns, F.pacer.decoupled);
    F.pacer.recovery_nominal_s = aligned && VKA_ENV("DM_LSFG_ADAPT_RECOVERY", 1) ? (float)period : 0.0f;
    F.pacer.fixed_hold_grid = VKA_ENV("DM_LSFG_FIXED_GRID_HOLD", 1);
    F.pacer.fractional_60 = VKA_ENV("DM_LSFG_ADAPTIVE_60", 0);
    F.pacer.fractional_guard = VKA_ENV("DM_LSFG_ADAPTIVE_GUARD", 0);
    // Prefer the measured phase's period in adaptive mode. Fixed and legacy
    // modes retain the original driver-reported refresh period.
    if (rns && F.pacer.fractional_60 && target == 60) {
        uint64_t measured = vka_fg_measured_refresh_ns();
        if (measured && fabs((double)measured - (double)rns) <= 0.02 * (double)rns) rns = measured;
    }
    uint64_t count = F.count;
    // break FIFO/display_timing slowdown feedback loop in vka_fg_pace_step
    vka_fg_pace_out po = vka_fg_pace_step(&F.pacer, &F.count, &F.warm_streak, LSFG_MAX_GENERATIONS, mult, target, period, rns, mono_s(), F.prev_ng, acq_s, game_wait_s);
    int warm = po.warm, capped = po.capped;
    size_t ng = po.ng;
    { static int last = -1;
      int state = !F.pacer.fractional_60 ? 0 : po.fractional ? (int)po.fractional_slots : -2;
      if (state != last && VKA_ENV("DM_LSFG_ADAPTIVE_LOG", 0)) {
          VLOG("FG-V7 adaptive mode: %s, panel %.2f Hz, requested target %d, nominal input %.2f ms, slots %u, output hold %.2f ms",
               state == 0 ? "disabled" : state == -2 ? "ineligible, legacy pacing" : "active",
               rns ? 1e9 / (double)rns : 0.0, target, period * 1e3, po.fractional_slots, po.hold * 1e3);
          last = state;
      }
    }
    { static int was_thr, nthr;
      if (po.throttled && (!was_thr || nthr < 4) && nthr < 16) {
          nthr++;
          VLOG("frame generation: display backpressure detected (acq %.1f ms, game wait %.1f ms, smoothed %.1f ms -> %.1f ms, period %.1f ms)",
               acq_s * 1e3, game_wait_s * 1e3, F.pacer.smoothed_interval * 1e3, po.interval * 1e3, period * 1e3);
      }
      was_thr = po.throttled; }

    unsigned k = F.fi++ % (unsigned)F.be->slots;
    if (!F.fr[k].cb) {
        if (!F.pool) { VkCommandPoolCreateInfo pi = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, .queueFamilyIndex = V.qf}; vk.vkCreateCommandPool(V.dev, &pi, NULL, &F.pool); }
        VkCommandBufferAllocateInfo ai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = F.pool, .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, .commandBufferCount = 1};
        VkFenceCreateInfo fi = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .flags = VK_FENCE_CREATE_SIGNALED_BIT};
        vk.vkAllocateCommandBuffers(V.dev, &ai, &F.fr[k].cb); vk.vkCreateFence(V.dev, &fi, NULL, &F.fr[k].fence);
    }
    if (F.fr[k].submitted) {
        VkResult wait = (VkResult)vka_fg_wait_bounded(fence_step, vka_hung, &F.fr[k].fence, VK_TIMEOUT);   // 100 ms steps until a GPU hang (vka_fg_pace.h)
        if (wait != VK_SUCCESS) {
            if (wait == VK_ERROR_DEVICE_LOST) vka_device_lost("vkWaitForFences on a frame generation submission");
            // The old input can still be in use. Skip the new one and leave the fence and command buffer for a later wait.
            vka_tex_drop(im); F.count = count; F.warm_streak = 0; F.pacer.issued = 0; F.prev_ng = 0;
            vkfg_phase_reset(&F.phase); vkfg_rs_reset(&F.resample);
            return 0;
        }
        fgq_collect(&F.fr[k].sample);
    }
    if (F.fr[k].held) { vka_tex_drop(F.fr[k].held); F.fr[k].held = NULL; }
    vk.vkResetFences(V.dev, 1, &F.fr[k].fence);
    VkCommandBuffer cb = F.fr[k].cb; vk.vkResetCommandBuffer(cb, 0);
    VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    vk.vkBeginCommandBuffer(cb, &bi);
    lsfg_gpu_trace *trace = warm ? fgq_begin(k, cb, count, flow) : NULL;
    if (F.be == &LSFG) lsfg_chain_set_trace(L.chain, trace);
    vka_barrier(cb);   // the replay's writes to the window texture, and the presents still reading the outputs (earlier submissions)
    if (F.be->begin) F.be->begin(cb);
    lsfg_trace_mark(trace, cb, LSFG_T_INPUT_SYNC);
    // Keep the private history snapshots: the game's swapchain images can
    // be overwritten while a later pair needs the previous frame.
    int fast_copy = !wv && lsfg_copy_eligible(VKA_ENV("DM_LSFG_INPUT_COPY", 0),
        im->f.vk == VK_FORMAT_R8G8B8A8_UNORM,
        !!(im->usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT),
        !!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_TRANSFER_SRC_BIT),
        cx, cy, cw, ch, im->w, im->h);
    int copy_kind = wv ? 2 : fast_copy ? 1 : 0;
    if (trace) { F.fr[k].sample.copy_kind = copy_kind; F.fr[k].sample.source_format = (int)im->f.vk; }
    if (VKA_ENV("DM_LSFG_OPT_LOG", 0)) {
        static uint64_t copies[3], inputs;
        copies[copy_kind]++; inputs++;
        if (inputs == 1 || inputs % 120 == 0)
            VLOG("FG-V13 input: blits %llu exact copies %llu own-format copies %llu; last VkFormat %d crop %d,%d %dx%d",
                 (unsigned long long)copies[0], (unsigned long long)copies[1], (unsigned long long)copies[2],
                 (int)im->f.vk, cx, cy, cw, ch);
    }
    if (wv || fast_copy) {   // same rectangle, no conversion or filtering required
        VkImageCopy c = {{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {cx, cy, 0}, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0, 0, 0}, {(uint32_t)cw, (uint32_t)ch, 1}};
        vk.vkCmdCopyImage(cb, im->img, VK_IMAGE_LAYOUT_GENERAL, F.be->input(count), VK_IMAGE_LAYOUT_GENERAL, 1, &c);
    } else {
        VkImageBlit b = {{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {{cx, cy, 0}, {cx + cw, cy + ch, 1}}, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {{0, 0, 0}, {cw, ch, 1}}};
        vk.vkCmdBlitImage(cb, im->img, VK_IMAGE_LAYOUT_GENERAL, F.be->input(count), VK_IMAGE_LAYOUT_GENERAL, 1, &b, VK_FILTER_NEAREST);
    }
    lsfg_trace_mark(trace, cb, LSFG_T_COPY);
    // Correct the generated sample toward a 60fps source-time grid. Real
    // frames retain their original content; this cannot by itself eliminate
    // all motion judder. Reanchor after failed presents, hitches or mode changes.
    int phase_on = F.be == &LSFG && po.fractional && VKA_ENV("DM_LSFG_ADAPTIVE_PHASE", 0);
    if (!prev_present_ok) vkfg_phase_reset(&F.phase);
    vkfg_phase_out ph = vkfg_phase_step(&F.phase, source_ns, po.hold,
                                        phase_on ? po.fractional_slots : 0, (unsigned)ng,
                                        warm && !po.throttled && !po.cooldown_skip);
    int rs_on = F.be == &LSFG && po.fractional && VKA_ENV("DM_LSFG_RESAMPLE", 0);
    if (!prev_present_ok) vkfg_rs_reset(&F.resample);
    // Do not bypass the base-rate probe or the FIFO guard. Two consecutive
    // warm inputs are required because shared alpha history spans two inputs.
    unsigned rs_block = !warm || F.warm_streak < 2 ? 1 : !F.pacer.limit ? 2 :
        po.throttled || po.cooldown_skip || F.pacer.fractional_cooldown ? 3 :
        F.pacer.smoothed_interval < po.hold * 1.02 || F.pacer.smoothed_interval > po.hold * 2.05 ? 4 : 0;
    uint64_t rs_prev = F.resample.prev;
    vkfg_rs_plan plan = vkfg_rs_step(&F.resample, source_ns, po.hold, rs_on ? po.fractional_slots : 0, !rs_block);
    int rs_real_first = rs_on && VKA_ENV("DM_LSFG_RESAMPLE_REAL_FIRST", 1);
    if (rs_real_first && plan.n) {
        unsigned before = 0;
        for (unsigned i = 0; i < plan.n; i++)
            before += plan.slot[i] != VKFG_RS_PREVIOUS && plan.slot[i] != VKFG_RS_CURRENT;
        plan = vkfg_rs_real_first(plan, source_ns - rs_prev);
        unsigned after = plan.n - 1;
        F.rs_v10_pairs++;
        if (before > after) F.rs_v10_saved += before - after;
    }
    if (rs_on && !plan.n) F.rs_v10_blocks[rs_block ? rs_block : 5]++;
    // Only capture a request that existed before this pair was recorded.
    int manual_ready = F.be == &LSFG && lsfg_capture_pair(count, 1, (unsigned)ng, !!plan.n) &&
        atomic_load(&g_fg_capture_request);
    if (F.be == &LSFG) lsfg_chain_set_ab(L.chain, manual_ready && !phase_on);
    unsigned motion = vkfg_rs_motion_count(plan, (unsigned)ng);
    if (trace) F.fr[k].sample.motion = motion;
    int skip_beta = VKA_ENV("DM_LSFG_SKIP_UNUSED_BETA", 0) && !motion;
    if (F.be == &LSFG && warm) lsfg_chain_shared(L.chain, cb, count, !skip_beta);
    if (warm && VKA_ENV("DM_LSFG_OPT_LOG", 0)) {
        static uint64_t inputs, skipped, generations, paired_generations;
        inputs++; skipped += !!skip_beta; generations += motion;
        if (VKA_ENV("DM_LSFG_PAIR_BARRIERS", 0)) paired_generations += motion;
        if (inputs == 1 || inputs % 120 == 0)
            VLOG("FG-V11 work: warm inputs %llu, beta skipped %llu, planned motion outputs %llu, paired outputs %llu, estimated avoided compute barriers %llu",
                 (unsigned long long)inputs, (unsigned long long)skipped,
                 (unsigned long long)generations, (unsigned long long)paired_generations,
                 (unsigned long long)(15 * paired_generations + 5 * skipped));
    }
    unsigned rs_generated = 0, rs_copied = 0, rs_native = 0;
    if (plan.n) {
        ng = plan.n - 1;  // extra presents, not number of interpolated samples
        for (unsigned i=0; i<plan.n; i++) {
            unsigned slot=plan.slot[i];
            if (slot==VKFG_RS_CURRENT && i==plan.n-1) { rs_native++; continue; }
            if (slot==VKFG_RS_PREVIOUS || slot==VKFG_RS_CURRENT) {
                VkImageCopy c = {{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},{0,0,0},
                    {VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},{0,0,0},{e.width,e.height,1}};
                vka_barrier(cb);
                vk.vkCmdCopyImage(cb, lsfg_chain_input(L.chain, count - (slot==VKFG_RS_PREVIOUS)),
                    VK_IMAGE_LAYOUT_GENERAL,F.out[i]->img,VK_IMAGE_LAYOUT_GENERAL,1,&c);
                rs_copied++;
                lsfg_trace_mark(trace, cb, LSFG_T_ENDPOINT);
            } else {
                lsfg_chain_generate_phase_to(L.chain,cb,count,slot,i);
                rs_generated++;
            }
            if (i==plan.n-1) *replacement=F.out[i];
        }
    } else if (phase_on && ng == 1) lsfg_chain_generate_phase(L.chain, cb, count, ph.slot);
    else if (F.be != &LSFG) ng = F.be->record(cb, k, count, warm, ng);
    else for (size_t g = 0; g < ng; g++) lsfg_chain_generate(L.chain, cb, count, ng, g);
    vka_barrier(cb);   // the outputs for the presents after this
    lsfg_trace_mark(trace, cb, LSFG_T_END);
    if (F.be == &LSFG) lsfg_chain_set_trace(L.chain, NULL);
    vk.vkEndCommandBuffer(cb);
    VkPipelineStageFlags st = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
    VkTimelineSemaphoreSubmitInfo ti = {VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO, .waitSemaphoreValueCount = 1, .pWaitSemaphoreValues = &fence};
    VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO, .pNext = &ti, .waitSemaphoreCount = fence ? 1 : 0, .pWaitSemaphores = &V.tl, .pWaitDstStageMask = &st,
                       .commandBufferCount = 1, .pCommandBuffers = &cb};
    // The game frame done on the GPU before the queue lock is taken, as the present's own pre-wait (vka_present.c present_one): on Turnip/KGSL a submission that waits for
    // a timeline value still pending can block inside vkQueueSubmit with the lock held. The time is the game's GPU wait for the pacer (*wait_ns, present_main).
    // DM_VK_PRESENT_PREWAIT=0 turns this off too
    if (fence && !vka_hung() && VKA_ENV("DM_VK_PRESENT_PREWAIT", -1) != 0 && fence <= __atomic_load_n(&V.tl_queued, __ATOMIC_ACQUIRE)) {
        uint64_t t0 = now_ns(); VkResult vka_tl_wait(VkSemaphore s, uint64_t v, uint64_t timeout_ns); vka_tl_wait(V.tl, fence, vka_hang_ns()); *wait_ns = now_ns() - t0;
    }
    // A hang declared during that wait: no submit that waits for a value never signalled while holding the lock. The frame is dropped as a failed submit is
    if (vka_hung()) { vka_tex_drop(im); F.fr[k].submitted = 0; F.count = count; F.warm_streak = 0; F.pacer.issued = 0; F.prev_ng = 0; return 0; }
    pthread_mutex_lock(&V.qmu); VkResult r = vk.vkQueueSubmit(V.q, 1, &si, F.fr[k].fence); pthread_mutex_unlock(&V.qmu);
    F.fr[k].submitted = r == VK_SUCCESS;   // teardown can release the held image without changing the fence
    F.fr[k].held = im;   // the window texture stays alive until this submission is done
    F.fr[k].sample.pending = trace && !r;
    if (r) {
        static _Atomic int n; if (atomic_fetch_add(&n, 1) < 8) VRED("frame generation submission %d", r);
        // No work will signal the reset fence or fill this input. Leave the slot idle and retry the same input index on the next game frame.
        *replacement = NULL; F.prev_ng = 0;
        vkfg_phase_reset(&F.phase); vkfg_rs_reset(&F.resample);
        if (r == VK_ERROR_DEVICE_LOST) { vka_device_lost("a frame generation submission"); return 0; }
        vka_tex_drop(im); F.fr[k].held = NULL;
        F.count = count; F.warm_streak = 0; F.pacer.issued = 0; ng = 0;
    }
    if (rs_on && VKA_ENV("DM_LSFG_RESAMPLE_LOG", 0)) {
        if (!r && plan.n) {
            F.rs_pairs++; F.rs_interpolated += rs_generated; F.rs_previous += rs_copied;
            F.rs_current += rs_native; F.rs_replaced += *replacement != NULL;
            for (unsigned i=0; i<plan.n; i++) F.rs_error_ns += plan.error_ns[i];
        } else F.rs_fallback++;
        uint64_t attempts=F.rs_pairs+F.rs_fallback;
        if (attempts==1 || attempts%120==0) {
            uint64_t samples=F.rs_interpolated+F.rs_previous+F.rs_current;
            VLOG("FG-V9 resample: pairs %llu fallback %llu, planned interpolated %llu copied endpoints %llu native endpoints %llu, replaced real %llu, quantization MAE %.3f ms",
                (unsigned long long)F.rs_pairs,(unsigned long long)F.rs_fallback,(unsigned long long)F.rs_interpolated,
                (unsigned long long)F.rs_previous,(unsigned long long)F.rs_current,(unsigned long long)F.rs_replaced,
                samples ? F.rs_error_ns / samples / 1e6 : 0.0);
            VLOG("FG-V10 real-first: enabled %d pairs %llu avoided interpolation dispatches %llu; fallback warm/probe/FIFO/interval/grid %llu/%llu/%llu/%llu/%llu",
                 rs_real_first, (unsigned long long)F.rs_v10_pairs, (unsigned long long)F.rs_v10_saved,
                 (unsigned long long)F.rs_v10_blocks[1], (unsigned long long)F.rs_v10_blocks[2],
                 (unsigned long long)F.rs_v10_blocks[3], (unsigned long long)F.rs_v10_blocks[4],
                 (unsigned long long)F.rs_v10_blocks[5]);
        }
    }
    if (phase_on && !plan.n && VKA_ENV("DM_LSFG_ADAPTIVE_PHASE_LOG", 0)) {
        F.phase_resets += ph.reset;
        if (ng == 1 && ph.valid) {
            F.phase_counts[ph.slot]++; F.phase_valid++;
            F.phase_mid_error += ph.midpoint_error; F.phase_selected_error += ph.selected_error;
            if (F.phase_valid == 1 || F.phase_valid % 64 == 0)
                VLOG("FG-V8 phase: samples %llu, slots 1/4 1/3 1/2 2/3 3/4 %llu/%llu/%llu/%llu/%llu, resets %llu, predicted timestamp MAE midpoint %.3f selected %.3f ms, last source interval %.2f ms, alpha %.3f",
                     (unsigned long long)F.phase_valid, (unsigned long long)F.phase_counts[3], (unsigned long long)F.phase_counts[1],
                     (unsigned long long)F.phase_counts[0], (unsigned long long)F.phase_counts[2], (unsigned long long)F.phase_counts[5],
                     (unsigned long long)F.phase_resets, F.phase_mid_error * 1e3 / F.phase_valid, F.phase_selected_error * 1e3 / F.phase_valid, ph.dt * 1e3, ph.alpha);
        }
    }
    // Manual request has priority; do not read back two dumps for one pair.
    int manual_dump = 0;
    if (manual_ready && lsfg_capture_pair(count, !r, (unsigned)ng, !!plan.n) &&
        atomic_exchange(&g_fg_capture_request, 0)) {
        VLOG("FG-V17 capture: manual frame %llu flow %d%%, chronological endpoints and raw fields",
             (unsigned long long)count, flow);
        fg_dump(k, count, ng, 2);
        manual_dump = 1;
    }
    { static int last, left; int d = VKA_ENV("DM_LSFG_DUMP", 0);
      if (d != last) { last = d; left = d > 0 ? d : 0; }
      if (!manual_dump && left > 0 && ng && !plan.n && !r) {
          left--; fg_dump(k, count, ng, 0); manual_dump = 1;
      } }
    { static int captured;
      int at = VKA_ENV("DM_LSFG_CAPTURE_AT", 0);
      if (!manual_dump && lsfg_capture_ready(at, count, !r, (unsigned)ng, !!plan.n, captured)) {
          captured = 1;
          VLOG("FG-V16 capture: frame %llu, previous/current/gen0, flow %d%%, folder %s",
               (unsigned long long)count, flow, vka_ctl_dir());
          fg_dump(k, count, ng, 1);
      }
    }
    for (size_t g = 0; g < ng; g++) gen[g] = F.out[g];
    F.prev_ng = ng + (*replacement != NULL);   // FG-V9: any extra or replacement output contributes to FIFO pressure
    if (plan.n && !r) F.pacer.issued = rs_generated;  // track actual interpolation cost for the probe
    double interval = po.interval;
    if (ng || po.fractional) *hold = po.hold;
    int st2 = (ng || *replacement) ? 1 : 2;
    static int was_capped;
    if (atomic_exchange(&g_state, st2) != st2 || (st2 == 2 && capped != was_capped)) {
        char why[96]; snprintf(why, sizeof why, "on, the display runs at %.0f Hz: no refresh left for a generated frame", rns ? 1e9 / (double)rns : 0.0);
        reason("%s", st2 == 1 ? "generating" : capped ? why : "on, waiting for a steady frame rate");
        static int ncap; if (st2 == 2 && capped && ncap++ < 4) VLOG("frame generation: not generating, %s (game frame period %.1f ms, measured %.1f ms)", why + 4, period * 1e3, F.pacer.smoothed_interval * 1e3);
        static int logged; if (st2 == 1 && !logged) { logged = 1; VLOG("frame generation: first %zu generated frame(s), game frame interval %.1f ms", ng, interval * 1e3); }
    }
    // FG-V1: log transitions only; no per-frame I/O unless the existing trace is requested.
    { static int previous = -1; int state = ng ? 1 : capped ? 2 : !warm ? 3 : 4;
      if (!po.fractional && VKA_ENV("DM_LSFG_RECOVERY_LOG", 0) && state != previous)
          VLOG("FG-V2: %s (warm streak %u, base interval %.1f ms, recovery remaining %.1f ms, hold %.1f ms, fixed grid %d, submit %d)",
               state == 1 ? "generating" : state == 2 ? "refresh capped" : state == 3 ? "warming or recovering" : "no generation planned or submit failed",
               F.warm_streak, interval * 1e3, F.pacer.stable_until > tnow ? (F.pacer.stable_until - tnow) * 1e3 : 0.0, po.hold * 1e3, po.fixed_grid, r);
      previous = state; }
    // FG-V5: real-only frames are expected, not a recovery failure. Log window
    // totals rather than a line on each selective generation transition.
    { static double start; static unsigned real, generated, skips, cooldown_skips, unready;
      static unsigned last_slots;
      if (po.fractional_slots != last_slots) { start = 0; real = generated = skips = cooldown_skips = unready = 0; last_slots = po.fractional_slots; }
      if (po.fractional && VKA_ENV("DM_LSFG_ADAPTIVE_LOG", 0)) {
          if (!start) start = tnow;
          else {
              real++; generated += (unsigned)ng; skips += (unsigned)po.backpressure_skip; cooldown_skips += (unsigned)po.cooldown_skip; unready += !warm;
              double elapsed = tnow - start;
              if (elapsed >= 2.0) {
                  VLOG("FG-V7 adaptive: %.2f s, real %u (%.1f/s), generated %u (%.1f/s), planned output %.1f/s, base estimate %.1f fps, limit %zu, FIFO skips %u, cooldown skips %u, unready %u, hold %.2f ms, panel %.2f Hz, slots %u",
                       elapsed, real, real / elapsed, generated, generated / elapsed, (real + generated) / elapsed,
                       F.pacer.smoothed_interval > 0 ? 1.0 / F.pacer.smoothed_interval : 0.0,
                       F.pacer.limit, skips, cooldown_skips, unready, po.hold * 1e3, rns ? 1e9 / (double)rns : 0.0, po.fractional_slots);
                  start = tnow; real = generated = skips = cooldown_skips = unready = 0;
              }
          }
      } else { start = 0; real = generated = skips = cooldown_skips = unready = 0; }
    }
    was_capped = st2 == 2 && capped;
    vka_fps_fg(st2, (int)ng + 1);
    return (int)ng;
}
#endif
