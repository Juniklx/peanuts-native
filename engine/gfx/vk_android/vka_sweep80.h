#ifndef VKA_SWEEP80_H
#define VKA_SWEEP80_H

// One writer (pace_tick). Replay snapshots the published profile per submission.
typedef struct { int warm, block, tick; } sweep80;
static inline int profile80(sweep80 s) {
    if (s.warm < 5 || s.block >= 12) return 0;
    return s.block < 6 ? s.block + 1 : 12 - s.block;
}
static inline int base80(int p) { return p >= 3 && p <= 5 ? 75 + 25*p : 125; }
static inline int pass80(int p) { return p == 6 ? 200 : base80(p); }

static inline int advance80(sweep80 *s, int valid) {
    if (s->block >= 12) return 0;
    if (!valid) {
        s->warm = s->tick = 0;
    } else if (s->warm < 5) {
        ++s->warm;
    } else if (++s->tick == 6) {
        ++s->block;
        s->tick = 0;
    }
    return profile80(*s);
}
int vka_sweep_profile80(void);
#endif
