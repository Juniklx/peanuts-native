// No extra timestamp commands or splits. Store the index of the next mark,
// then print the trace after the existing profiler's fence has completed.
#include "vka_focus89.h"
enum { DRAWS89 = 32, INPUTS89 = 192 };
typedef struct {
    int step, target;
    char kind;
    uint64_t color, depth, geometry, pixel, work;
} focus89_draw;
typedef struct {
    unsigned draw, binding, elem;
    int tid, helper, storage;
    char meta[META89];
} focus89_input;
static struct {
    int active, detail, target;
    unsigned n, ni, lost, missing;
    uint64_t color, depth;
    focus89_draw draws[DRAWS89];
    focus89_input inputs[INPUTS89];
} focus89;

static void begin89(int active, unsigned sample) {
    focus89.active = active;
    focus89.detail = active && (sample == 2 || sample == 8);
    focus89.target = 0;
    focus89.n = focus89.ni = focus89.lost = focus89.missing = 0;
}

void vka_focus89_pass(uint64_t color, uint64_t depth) {
    if (!focus89.active || !g_pass_new) return;
    focus89.color = color;
    focus89.depth = depth;
    focus89.target = !strcmp(g_pass, "2000x1125x1 c0:122 d:124") ? 1 :
                     !strcmp(g_pass, "2400x1350x1 c0:64") ? 2 :
                     !strcmp(g_pass, "2400x1350x1 c0:43") ? 3 : 0;
}

int vka_focus89_draw(char kind, uint64_t geometry, uint64_t pixel, uint64_t work) {
    int target = focus89.target;
    if (!focus89.active || !g_pass_new || !target ||
        (target == 2 && pixel != UINT64_C(0xbd7ffdd435c6c3bc)) ||
        (target == 3 && pixel != UINT64_C(0xecb4242efaf4042b))) return 0;
    if (focus89.n == DRAWS89 || g_n >= NQ) { ++focus89.lost; return 0; }
    focus89.draws[focus89.n++] = (focus89_draw){
        g_n, target, kind, focus89.color, focus89.depth, geometry, pixel, work
    };
    return focus89.detail;
}

char *vka_focus89_input(unsigned binding, unsigned elem, int tid, int helper, int storage) {
    if (!focus89.detail || !focus89.n) return NULL;
    if (focus89.ni == INPUTS89) { ++focus89.missing; return NULL; }
    focus89_input *r = &focus89.inputs[focus89.ni++];
    r->draw = focus89.n;
    r->binding = binding;
    r->elem = elem;
    r->tid = tid;
    r->helper = helper;
    r->storage = storage;
    r->meta[0] = 0;
    return r->meta;
}

static void report89(const uint64_t *ticks) {
    if (!focus89.active) return;
    unsigned long long frame = (unsigned long long)g_frame;
    VLOG("FG-V89 focus: frame=%llu sample=%u detail=%d draws=%u inputs=%u lost=%u clipped=%u",
         frame, schedule88.attempts, focus89.detail, focus89.n, focus89.ni, focus89.lost, focus89.missing);
    for (unsigned i = 0; i < focus89.n; ++i) {
        const focus89_draw *r = &focus89.draws[i];
        int k = r->step;
        if (!i || focus89.draws[i-1].step != k) {
            int valid = k > 0 && k < g_n && g_n < NQ && ticks[k] > ticks[k-1] &&
                        g_m[k].kind != 1 && g_m[k].kind != 2 && g_m[k].desc[0] &&
                        g_m[k].passes == g_m[k-1].passes + 1;
            double ms = valid ? (ticks[k] - ticks[k-1]) * g_tick_ns / 1e6 : 0;
            VLOG("FG-V89 step: frame=%llu step=%d valid=%d ms=%.4f total_draws=%u shape=%s",
                 frame, k, valid, ms, valid ? keys88[k].draws : 0, valid ? g_m[k].desc : "-");
        }
        VLOG("FG-V89 draw: frame=%llu step=%d index=%u target=%d color=%llu depth=%llu geom=%c/%016llx fs=%016llx work=%llu",
             frame, k, i+1, r->target, (unsigned long long)r->color, (unsigned long long)r->depth,
             r->kind, (unsigned long long)r->geometry, (unsigned long long)r->pixel, (unsigned long long)r->work);
    }
    for (unsigned i = 0; i < focus89.ni; ++i) {
        const focus89_input *r = &focus89.inputs[i];
        VLOG("FG-V89 binding: frame=%llu index=%u slot=%u.%u tid=%d helper=%d storage=%d meta=%s",
             frame, r->draw, r->binding, r->elem, r->tid, r->helper, r->storage, r->meta[0] ? r->meta : "-");
    }
}
