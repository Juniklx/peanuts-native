#pragma once
// First color in the six-color pass observed in Crash 4. Storage intent is
// permitted only on the guest image, never on the scaled raster allocation.
static inline int crash51_candidate(unsigned colors, unsigned width, unsigned height,
                                    unsigned fmt, unsigned flags, unsigned depth_fmt,
                                    unsigned layers, unsigned levels, unsigned samples) {
    return colors == 6 && width == 1280 && height == 720 && fmt == 122 && flags == 12 &&
           depth_fmt == 130 && layers == 1 && levels == 1 && samples == 1;
}
static inline int crash52_candidate(unsigned colors, unsigned width, unsigned height,
                                    unsigned fmt, unsigned flags, unsigned depth_fmt,
                                    unsigned layers, unsigned levels, unsigned samples) {
    return colors == 1 && width == 1280 && height == 720 && fmt == 77 && flags == 12 &&
           depth_fmt == 130 && layers == 1 && levels == 1 && samples == 1;
}
// R8 auxiliary color paired with the same depth image as the six-color pass.
static inline int crash53_candidate(unsigned colors, unsigned width, unsigned height,
                                    unsigned fmt, unsigned flags, unsigned depth_fmt,
                                    unsigned layers, unsigned levels, unsigned samples) {
    return colors == 1 && width == 1280 && height == 720 && fmt == 9 && flags == 12 &&
           depth_fmt == 130 && layers == 1 && levels == 1 && samples == 1;
}
static inline unsigned crash51_flags(unsigned flags, unsigned image_bit, int candidate, int up) {
    return candidate && up ? flags & ~image_bit : flags;
}
