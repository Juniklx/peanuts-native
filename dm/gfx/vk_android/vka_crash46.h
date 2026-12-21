#pragma once
#include <stdint.h>

// Called under the texture mutex. Each of the three window images gets its own
// cooldown. A persistent incompatibility returns to the normal permanent ban.
typedef struct { uint64_t serial, after; unsigned tries; } crash46_slot;
typedef struct { crash46_slot slots[3]; } crash46_state;

static inline int crash46_window(unsigned w, unsigned h, unsigned fmt, unsigned flags) {
    return w == 1280 && h == 720 && fmt == 37 && flags == 9;
}
static inline int crash46_wait(const crash46_state *s, uint64_t id, uint64_t frame) {
    for (unsigned i = 0; i < 3; ++i)
        if (s->slots[i].tries && s->slots[i].serial == id) return frame < s->slots[i].after;
    return 0;
}
static inline unsigned crash46_down(crash46_state *s, uint64_t id, uint64_t frame, int pass_mix, int can_blit) {
    static const unsigned delays[] = {6, 60, 300};
    if (!pass_mix || !can_blit) return 0;
    for (unsigned i = 0; i < 3; ++i) {
        crash46_slot *p = &s->slots[i];
        if (p->tries && p->serial != id) continue;
        if (p->tries >= 3) return 0;
        unsigned delay = delays[p->tries++];
        p->serial = id;
        p->after = frame + delay;
        return delay;
    }
    return 0;
}
