#ifndef VKA_GROUND81_H
#define VKA_GROUND81_H
// Pace thread owns this state. Each profile runs first and last in a quartet.
typedef struct { int warm, block, tick; } ground81_state;
static inline int ground81_phase(ground81_state s) {
    return s.warm == 5 && s.block < 8 ? "12212112"[s.block] - '0' : 0;
}
static inline int ground81_step(ground81_state *s, int valid) {
    if (s->block == 8) return 0;
    if (!valid) s->warm = s->tick = 0;
    else if (s->warm < 5) ++s->warm;
    else if (++s->tick == 8) { ++s->block; s->tick = 0; }
    return ground81_phase(*s);
}
int vka_ground81_phase(void);
int vka_ground81_probe(void);
void vka_ground81_count(int scoped);
#endif
