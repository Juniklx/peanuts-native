#ifndef VKA_CHUNK76_H
#define VKA_CHUNK76_H
#include <stdint.h>
#include <limits.h>

// The first part retains the configured threshold. Distribute the predicted
// remainder over the other parts, leaving two slots for load variation.
// Only increase equal, positive thresholds. The caller still decides whether
// a pass can split, and retains the original hard limit on command buffers.
static inline int vka_chunk_target76(int base, int pass, unsigned splits, uint64_t previous) {
    if (base <= 0 || pass != base || splits < 3 || previous <= (uint64_t)base * (splits + 1ULL))
        return base;
    uint64_t remaining = previous - (unsigned)base;
    uint64_t target = 1 + (remaining - 1) / (splits - 2);
    uint64_t cap = (uint64_t)base + (unsigned)base / 2;
    if (cap > INT_MAX) cap = INT_MAX;
    return (int)(target > cap ? cap : target);
}
#endif
