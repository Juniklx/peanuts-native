#pragma once
#include <stdint.h>

static inline int crash65_target(unsigned q, unsigned w, unsigned h, unsigned colors,
                                  unsigned color, unsigned depth, unsigned stencil) {
    return q == 6 && w == 1920 && h == 1080 && colors == 1 &&
           color == 122 && depth == 130 && stencil == 130;
}

// NVN opcode 1 maps to VK_STENCIL_OP_KEEP. Unknown opcodes stay conservative.
// A zero write mask leaves the compare mask, reference and test untouched.
static inline uint32_t crash65_mask(uint32_t mask, unsigned fail, unsigned pass, unsigned zfail) {
    return fail == 1 && pass == 1 && zfail == 1 ? 0 : mask;
}
