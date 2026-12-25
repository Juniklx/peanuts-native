#pragma once
#include <stdint.h>
#include <string.h>

// Only the recording thread uses the current sample. Names live in g_m until report returns.
typedef struct {
    const char *name;
    unsigned count;
    uint64_t draws;
    double ms;
} crash64_group;
enum { CRASH64_MAX = 128, CRASH64_INTERVAL = 240, CRASH64_LIMIT = 30 };

static inline int crash64_due(uint64_t frame, uint64_t seen, uint64_t last, unsigned samples) {
    return seen && frame > seen && frame - seen <= 2 && samples < CRASH64_LIMIT &&
           (!last || (frame > last && frame - last >= CRASH64_INTERVAL));
}
static inline int crash64_add(crash64_group *groups, unsigned *n, const char *name,
                              uint64_t passes, uint64_t draws, double ms) {
    if (passes != 1 || !name[0]) return 0;
    unsigned i = 0;
    while (i < *n && strcmp(groups[i].name, name)) ++i;
    if (i == *n) {
        if (i == CRASH64_MAX) return 0;
        groups[i] = (crash64_group){name,0,0,0};
        ++*n;
    }
    groups[i].count++;
    groups[i].draws += draws;
    groups[i].ms += ms;
    return 1;
}
