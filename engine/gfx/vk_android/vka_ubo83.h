#ifndef VKA_UBO83_H
#define VKA_UBO83_H
#include <stdatomic.h>
#include "vka_desc_fast_v21.h"

// One direct placement between holes. No virtual translations, bytes or
// scratch descriptors survive a draw. Only the recording thread owns slots.
typedef struct { uint64_t gen, lo, hi, boff; VkBuffer buf; } ubo83_span;
const _Atomic uint64_t *vka_ubo83_epoch(void);
int vka_ubo83_fill(ubo83_span *s, uint64_t addr, uint64_t gen);
int vka_ubo83_begin(int previous, unsigned total, unsigned hits, unsigned fills);

static inline int ubo83_probe(ubo83_span *s, const _Atomic uint64_t *epoch,
                             uint64_t addr, uint64_t size, uint64_t max_range,
                             uint64_t align, VkDescriptorBufferInfo *bi) {
    if (!epoch || !size || size > max_range) return 0;
    uint64_t gen = atomic_load_explicit(epoch, memory_order_acquire);
    int cached = s->gen == gen && addr >= s->lo && addr < s->hi;
    if (!cached && !vka_ubo83_fill(s, addr, gen)) return 0;
    if (size > s->hi - addr) return 0;
    uint64_t off = s->boff + (addr - s->lo);
    if (!v21_aligned(addr, off, align)) return 0;
    *bi = (VkDescriptorBufferInfo){s->buf, off, size};
    return cached ? 1 : 2;
}
#endif
