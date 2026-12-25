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

// The render scale is expressed in quarters. Reject mismatched blit extents.
static inline int crash60_supported(unsigned q) { return q == 5 || q == 6 || q == 8; }
static inline int crash60_source(unsigned q, unsigned w, unsigned h) {
    return crash60_supported(q) && w == 320u * q && h == 180u * q;
}

// Crash 4 compute only. In this shader the six non-array texture descriptors
// occupy support slots 1..6. The two storage outputs stay at native scale.
static inline int crash54_match(unsigned long long key, unsigned stage, unsigned n, unsigned q) {
    return key == 0x061ad591fc3baeeeULL && stage == 5 && n == 14 && crash60_supported(q);
}
static inline float crash54_scale(unsigned mask, unsigned slot, unsigned q) {
    return crash60_supported(q) && slot >= 1 && slot <= 6 && (mask & (1u << (slot - 1))) ? q * 0.25f : 1.0f;
}

// Crash 4 can select different readers for the same copied BGRA8 target.
// Bound repeated image swaps within a frame, retaining the normal fallback.
static inline int crash55_retry(unsigned long long key, unsigned q, unsigned w, unsigned h,
                                unsigned fmt, unsigned flags, int copied, unsigned retries, int follow57, int variants58) {
    return ((variants58 && key != 0) || key == 0x513b3ecfcd04da99ULL || (follow57 && key == 0x49addb0c7f23176fULL)) &&
           crash60_supported(q) && w == 1280 && h == 720 &&
           fmt == 44 && flags == 8 && copied && retries < 2;
}

// Only the pixel readers seen alternating on the same scene color in V58.
static inline int crash59_reader(unsigned long long key, unsigned stage, unsigned q, unsigned scaled) {
    return stage == 1 && crash60_supported(q) && scaled == 1 &&
           (key == 0x513b3ecfcd04da99ULL || key == 0x49addb0c7f23176fULL ||
            key == 0x7cd8694964f9f97eULL || key == 0xec7765177d3604eaULL);
}

// V61 showed a third mixed read of scene color after two native copies.
// Permit one extra refresh only at 900p. Never reuse pixels between draws.
static inline int crash62_budget(unsigned q, unsigned attempts, int enabled) {
    return attempts < 2 || (attempts == 2 && q == 5 && enabled == 1);
}

// A cached read can serve the next draw of the same open pass only.
typedef struct {
    unsigned long long frame, pass, walk, serial, version;
    int id;
} crash63_key;
static inline int crash63_reuse(crash63_key a, crash63_key b, int same_cb, int open, int writable) {
    return open && same_cb && !writable && a.id > 0 && a.id == b.id && a.serial &&
           a.serial == b.serial && a.version == b.version && a.frame == b.frame &&
           a.pass == b.pass && b.walk == a.walk + 1;
}
