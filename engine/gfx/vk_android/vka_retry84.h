#ifndef VKA_RETRY84_H
#define VKA_RETRY84_H
#include "vka_ground81.h"
typedef struct {
    unsigned candidates, limited, retries, starts, joins, retry_starts, retry_joins;
} retry84_counts;
int vka_retry84_begin(int previous, const retry84_counts *counts);
static inline int retry84_enabled(int block) { return block == 2 || block == 3; }
static inline int retry84_step(ground81_state *s, int valid) {
    if (s->block >= 4) return 0;
    return ground81_step(s, valid) && s->block < 4 ? s->block + 1 : 0;
}
#endif
