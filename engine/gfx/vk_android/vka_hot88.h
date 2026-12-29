#pragma once
#include <stdint.h>
#include <string.h>

// Replay thread only. Count completed heavy frames, not submissions. Never arm
// partway through a frame. The caller counts attempts even on lost query data.
enum { WARM88 = 240, PERIOD88 = 150, LIMIT88 = 12 };
typedef struct {
    uint64_t frame, draws, last;
    unsigned heavy, attempts;
    int started;
} hot88_schedule;

static inline int hot88_due(hot88_schedule *s, uint64_t frame, uint64_t draws) {
    if (s->attempts >= LIMIT88 || (s->started && frame <= s->frame)) return 0;
    int heavy = s->started && frame == s->frame + 1 && draws >= s->draws && draws - s->draws >= 4200;
    s->started = 1;
    s->frame = frame;
    s->draws = draws;
    if (!heavy) return 0;
    if (s->heavy < WARM88) ++s->heavy;
    return s->heavy == WARM88 && (!s->attempts || frame - s->last >= PERIOD88);
}

// Track every emitted draw, even beyond the generic profiler's four-key list.
typedef struct {
    uint64_t pixel, geometry;
    unsigned draws;
    int mixed, varied;
    char kind;
} hot88_keys;

static inline void hot88_note(hot88_keys *p, char kind, uint64_t geom, uint64_t pixel) {
    if (kind == 'c') return;
    if (!p->draws) {
        p->pixel = pixel;
        p->geometry = geom;
        p->kind = kind;
    }
    p->mixed |= !pixel || pixel != p->pixel;
    p->varied |= geom != p->geometry || kind != p->kind;
    ++p->draws;
}

enum { GROUPS88 = 256 };
typedef struct {
    char shape[96];
    hot88_keys keys;
    unsigned steps;
    double ms;
} hot88_group;
typedef struct {
    hot88_group groups[GROUPS88];
    unsigned count;
    double overflow;
} hot88_table;

// Separate all-pass shape totals from the subset with a single pixel key.
// A step's elapsed time includes the entire pass, not just fragment execution.
static inline void hot88_add(hot88_table *t, const char *shape, hot88_keys keys, double ms) {
    unsigned i = 0;
    while (i < t->count && (t->groups[i].keys.pixel != keys.pixel ||
                            strcmp(t->groups[i].shape, shape))) ++i;
    if (i == GROUPS88) { t->overflow += ms; return; }
    hot88_group *g = &t->groups[i];
    if (i == t->count) {
        ++t->count;
        *g = (hot88_group){.keys = keys};
        memcpy(g->shape, shape, strlen(shape) + 1); // gp_mark.desc has the same bound
    } else {
        g->keys.varied |= keys.varied || g->keys.geometry != keys.geometry || g->keys.kind != keys.kind;
        g->keys.draws += keys.draws;
    }
    ++g->steps;
    g->ms += ms;
}
