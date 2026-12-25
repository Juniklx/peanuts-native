// FG-V26. No Android or Vulkan dependencies. The replay thread owns this state.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>

enum { RS26_IDLE, RS26_WAIT, RS26_RECORD };
enum { RS26_LIMIT = 4 * 1024 * 1024 };
typedef struct {
    uint64_t frame;
    int phase, clipped;
    char *data;
    size_t used;
    unsigned passes, forced, inputs;
} rs26_buffer;

// Called at render pass boundaries. A request can arrive in the middle of a
// frame. Wait for the next observed frame before recording any of its passes.
static inline int rs26_tick(rs26_buffer *b, uint64_t f, int arm) {
    if (b->phase == RS26_IDLE && arm) {
        b->phase = RS26_WAIT; b->frame = f;
    } else if (b->phase == RS26_WAIT && b->frame != f) {
        b->frame = f; b->phase = RS26_RECORD;
    } else if (b->phase == RS26_RECORD && b->frame != f) return 1;
    return 0;
}
static inline void rs26_line(rs26_buffer *b, const char *fmt, ...) {
    if (!b->data || b->clipped) return;
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(b->data + b->used, RS26_LIMIT - b->used, fmt, ap);
    va_end(ap);
    if (len < 0 || (size_t)len >= RS26_LIMIT - b->used) { b->clipped = 1; return; }
    b->used += (size_t)len;
}
