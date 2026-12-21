#pragma once
#include <stdint.h>
typedef struct { uint64_t frame, color, depth; int valid; } crash50_scope;
static inline int crash50_clear(int whole, unsigned mask, unsigned level, unsigned layer, unsigned layers) {
    return whole && mask == 255 && !level && !layer && layers == 1;
}
static inline int crash50_use(const crash50_scope *s, uint64_t frame, uint64_t color, uint64_t depth,
                              int depth_test, int stencil_test) {
    return s->valid && s->frame == frame && s->color == color && s->depth == depth && !depth_test && stencil_test;
}
// Guest formats recorded for the Crash 4 window and D32F/S8 attachment.
// Do not generalize to a scene G-buffer or to subresource views.
static inline int crash49_pair(unsigned colors, unsigned cw, unsigned ch, unsigned cf, unsigned flags,
                               unsigned dw, unsigned dh, unsigned df, unsigned dflags) {
    return colors == 1 && cw == 1280 && ch == 720 && cf == 0x25 && flags == 9 &&
           dw == 1280 && dh == 720 && df == 0x35 && dflags == 8;
}
static inline int crash49_color_only(int depth_test, int stencil_test) {
    return !depth_test && !stencil_test;
}
