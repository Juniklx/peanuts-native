#ifndef VKA_OVERLAP86_H
#define VKA_OVERLAP86_H
#include <stdint.h>
#include "vka_retry84.h"

typedef struct {
    int block, target;
    uint64_t first_ns, late_start_ns, late_ns, draws;
} overlap86_slot;
typedef struct {
    unsigned n, parts, capped;
    double first, late, busy[3], gap[3];
} overlap86_stats;

int vka_overlap86_block(void);
void vka_overlap86_record(const overlap86_slot *slot, const uint64_t *ticks, unsigned np, double ns);

// Keep part zero unchanged. Across the next thirty nominal parts, move
// exactly 20*d draws from the final ten to the preceding twenty.
// The original pass guards, terrain holds and command-buffer cap still apply.
static inline int overlap86_target(int target, unsigned part) {
    if (target <= 125 || target > 187 || !part || part > 30) return target;
    int d = target / 10;
    return part <= 20 ? target + d : target - 2*d;
}

// Only completed query pairs. Partition busy time like gpu_slot_done,
// counting a gap against the part that follows it. Never compare GPU and CPU clocks.
static inline int overlap86_add(overlap86_stats *out, const overlap86_slot *slot,
                                const uint64_t *t, unsigned np, double ns) {
    if (!slot->block || slot->draws < 3500 || np < 22 || np > 33 || !(ns > 0) ||
        !slot->first_ns || !slot->late_start_ns || !slot->late_ns) return 0;
    uint64_t prev = t[0], busy[3] = {0}, gap[3] = {0};
    for (unsigned i = 0; i < np; ++i) {
        unsigned group = i <= 10 ? 0 : i <= 20 ? 1 : 2;
        uint64_t a = t[2*i], b = t[2*i+1];
        if (b < a || b < prev) return 0;
        if (a > prev) gap[group] += a - prev;
        busy[group] += b - (a > prev ? a : prev);
        prev = b;
    }
    ++out->n;
    out->parts += np;
    out->capped += np == 33;
    out->first += slot->first_ns / 1e6;
    out->late += slot->late_ns / 1e6;
    for (unsigned j=0;j<3;++j) {
        out->busy[j] += busy[j] * ns / 1e6;
        out->gap[j] += gap[j] * ns / 1e6;
    }
    return 1;
}
#endif
