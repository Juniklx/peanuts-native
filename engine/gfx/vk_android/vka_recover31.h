#pragma once
#include "vka_botw_scale29.h"

// A successful conversion to 1x is still required for a mixed read. Only
// change how long the exact BOTW depth and dependent shapes stay excluded.
// Called under the texture cache mutex. No image pointers survive a call.
#define VK31_DEPTH_READER UINT64_C(0xed714e24e14fabb4)
typedef struct {
    uint64_t start;
    uint32_t mask, delay, repeats;
} vk31_state;

static inline int vk31_enabled(const char *flag, const char *fixed, const char *manual, unsigned q) {
    return vk29_scale(q) && flag && flag[0]=='1' && !flag[1] &&
        fixed && fixed[0]=='1' && !fixed[1] && (!manual || !*manual);
}

// VkFormat and NVN flags of the 1600x900 attachments in the V30 trace.
// Two distinct colour textures used the same format/flags.
static inline unsigned vk31_shape(unsigned w, unsigned h, unsigned fmt, unsigned flags) {
    if (w!=1600 || h!=900) return 0;
    if (!flags) return fmt==16 ? 2u : fmt==76 ? 4u : 0u;
    if (flags!=8) return 0;
    switch (fmt) {
        case 126: return 1u; // D32_SFLOAT
        case 91: return 8u;
        case 37: return 16u;
        case 122: return 32u;
        case 100: return 64u;
        case 124: return 128u;
        case 64: return 256u;
        default: return 0;
    }
}

static inline int vk31_active(const vk31_state *s, uint64_t frame) {
    return s->mask && frame >= s->start && frame-s->start < s->delay;
}

// A one-off conflict holds the original size through the end of this
// frame. Space out fresh attempts if it comes back. Once quiet for ten
// seconds at 30 fps, a new event starts with a single frame again.
static inline int vk31_down(vk31_state *s, uint64_t frame, unsigned shape,
                            int fetch, int pass, uint64_t shader, int blit) {
    if (!shape || !blit) return 0;
    if (fetch && shape==1 && shader==VK31_DEPTH_READER) {
        if (!vk31_active(s,frame)) {
            if (!s->mask || frame<s->start || frame-s->start >= s->delay+300u) s->repeats=0;
            else if (s->repeats<3) s->repeats++;
            const unsigned wait[]={1,8,60,300};
            s->delay=wait[s->repeats];
            s->start=frame;
            s->mask=1;
        }
        return 1;
    }
    if (!pass || !vk31_active(s,frame)) return 0;
    s->mask |= shape;
    return 1;
}

static inline int vk31_blocked(const vk31_state *s, uint64_t frame, unsigned shape) {
    return (s->mask & shape) && vk31_active(s,frame);
}
