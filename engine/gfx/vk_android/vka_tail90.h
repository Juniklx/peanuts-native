#pragma once
#include <stdint.h>
#include "vka_batch87.h"

// A serial is learned from the producer each frame. Never identify an image
// by the serial of a previous run or by its dimensions alone.
typedef struct {
    unsigned producers, consumers, passes, draws, candidates, holds, capped;
} tail90_counts;
typedef struct {
    int block;
    uint64_t frame, serial, last_pass, candidate;
    tail90_counts counts;
} tail90_state;

int vka_tail90_exchange(int previous, const tail90_counts *counts);
void vka_tail90_frame(uint64_t frame);
int vka_tail90_hold(uint64_t extra);

static inline int tail90_target(unsigned width, unsigned height, unsigned colors,
                                unsigned format, unsigned layers, unsigned samples,
                                int depth, int scaled) {
    return width == 2400 && height == 1350 && colors == 1 && (format == 64 || format == 43) &&
           layers == 1 && samples == 1 && !depth && scaled;
}

static inline void tail90_draw(tail90_state *s, uint64_t pass, unsigned format, uint64_t serial,
                               uint64_t vs, uint64_t fs) {
    if (!serial || !s->block) return;
    if (format == 43 && fs == UINT64_C(0xecb4242efaf4042b) && vs == UINT64_C(0xe4b5b0967a3cd0b3)) {
        if (s->serial) ++s->counts.consumers;
        s->serial = 0;
    }
    if (format != 64) return;
    if (fs == UINT64_C(0xbd7ffdd435c6c3bc) && vs == UINT64_C(0x5e9f57168d89a543)) {
        s->serial = serial;
        ++s->counts.producers;
    }
    if (serial != s->serial) return;
    if (pass != s->last_pass) { ++s->counts.passes; s->last_pass = pass; }
    ++s->counts.draws;
}

static inline int tail90_defer(tail90_state *s, uint64_t pass, uint64_t serial, uint64_t extra) {
    if (!s->block || !serial || serial != s->serial || pass != s->last_pass) return 0;
    if (s->candidate != pass) { ++s->counts.candidates; s->candidate = pass; }
    if (!retry84_enabled(s->block)) return 0;
    if (extra >= 64) { ++s->counts.capped; return 0; }
    ++s->counts.holds;
    return 1;
}
