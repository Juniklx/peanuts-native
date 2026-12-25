// FG-V13: choose transfer-copy only for a byte-identical source rectangle.
#pragma once
#include <stdint.h>
static inline int lsfg_copy_eligible(int enabled, int same_format, int transfer_usage,
                                     int transfer_feature, int32_t x, int32_t y,
                                     int32_t w, int32_t h, uint32_t sw, uint32_t sh) {
    return enabled && same_format && transfer_usage && transfer_feature &&
        x >= 0 && y >= 0 && w > 0 && h > 0 &&
        (uint64_t)(uint32_t)x + (uint32_t)w <= sw &&
        (uint64_t)(uint32_t)y + (uint32_t)h <= sh;
}
