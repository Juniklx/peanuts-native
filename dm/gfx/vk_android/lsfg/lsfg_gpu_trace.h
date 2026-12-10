// FG-V12: sampled GPU elapsed-time boundaries; no Vulkan dependency for host math tests.
#pragma once
#include <stdint.h>
enum { LSFG_T_START, LSFG_T_INPUT_SYNC, LSFG_T_COPY, LSFG_T_MIP, LSFG_T_ALPHA, LSFG_T_BETA,
       LSFG_T_GAMMA, LSFG_T_DELTA, LSFG_T_PAIRED, LSFG_T_GENERATE_SYNC, LSFG_T_GENERATE,
       LSFG_T_OCC_AB, LSFG_T_OCC_MASK, LSFG_T_OCC_APPLY,
       LSFG_T_ENDPOINT, LSFG_T_END, LSFG_T_KINDS, LSFG_T_MAX = 64 };
static inline uint64_t lsfg_tick_delta(uint64_t a, uint64_t b, unsigned bits) {
    if (!bits || bits > 64) return 0;
    uint64_t d = b - a;
    return bits == 64 ? d : d & ((UINT64_C(1) << bits) - 1);
}
#ifdef VK_VERSION_1_0
typedef struct {
    VkQueryPool pool;
    PFN_vkCmdWriteTimestamp write;
    uint32_t base, n;
    unsigned char kind[LSFG_T_MAX], level[LSFG_T_MAX];
    unsigned reused_seeds, scoped_generations, split_generate;
} lsfg_gpu_trace;
static inline void lsfg_trace_mark(lsfg_gpu_trace *t, VkCommandBuffer cb, unsigned kind) {
    if (!t || t->n >= LSFG_T_MAX) return;
    t->kind[t->n] = (unsigned char)kind;
    t->level[t->n] = 255;
    t->write(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, t->pool, t->base + t->n);
    t->n++;
}
static inline void lsfg_trace_level(lsfg_gpu_trace *t, VkCommandBuffer cb, unsigned kind, unsigned level) {
    if (!t || t->n >= LSFG_T_MAX) return;
    lsfg_trace_mark(t, cb, kind);
    t->level[t->n-1] = (unsigned char)level;
}
#endif
