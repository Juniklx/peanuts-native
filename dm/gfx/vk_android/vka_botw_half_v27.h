#ifndef VKA_BOTW_HALF_V27_H
#define VKA_BOTW_HALF_V27_H
#include <stdint.h>
#include "vka_botw_scale29.h"

// Only relax the plain 2D shape rule. All content, usage, device, budget,
// format and pass-coherence checks are still applied by the existing scaler.
static inline int vk27_enabled(const char *s, uint32_t q) {
    return vk29_scale(q) && s && s[0] == '1' && !s[1];
}
static inline int vk27_half_size(uint32_t w, uint32_t h) {
    return w >= 640 && w <= 800 && w % 40 == 0 && h == w * 9 / 16;
}
static inline int vk27_array(int enabled, int array2d, uint32_t w, uint32_t h,
                             uint32_t layers, int hdr, int mask, uint32_t flags) {
    if (!enabled || !array2d || !vk27_half_size(w, h)) return 0;
    return (layers == 2 && hdr && flags == 0x8u) || (layers == 1 && mask && !flags);
}
// rt_gpu emits one region per consecutive layer, with distinct buffer offsets.
static inline int vk27_read_ok(uint32_t layers, uint32_t first, int count, int requested) {
    return layers <= 2 && first < layers && count > 0 && count == requested &&
           (uint32_t)count <= layers - first;
}
#endif
