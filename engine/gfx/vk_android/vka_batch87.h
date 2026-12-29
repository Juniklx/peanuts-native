#pragma once
#include "vka_retry84.h"

int vka_batch87_begin(int previous, unsigned writes);

// Compare the largest reported policy ceiling with the best observed during
// heavy windows. This screens large collapses only, not individual core clocks.
typedef struct { ground81_state ab; unsigned peak, windows; } batch87_trial;
static inline int batch87_step(batch87_trial *t, int heavy, unsigned cap, int *valid) {
    if (heavy && cap > t->peak) t->peak = cap;
    *valid = heavy && cap && 4ull * cap >= 3ull * t->peak;
    if (t->ab.warm || heavy) ++t->windows;
    if (t->windows >= 90) { t->ab.block = 4; return 0; }
    return retry84_step(&t->ab, *valid);
}
