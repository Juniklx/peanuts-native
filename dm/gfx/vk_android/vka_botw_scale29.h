#pragma once
#include <stdint.h>

// Resolution is expressed in quarters throughout the Android renderer.
static inline int vk29_scale(uint32_t q) { return q == 5 || q == 6 || q == 8; }
static inline int vk29_main(uint32_t w, uint32_t h) {
    return w >= 1280 && w <= 1600 && w % 80 == 0 && h == w * 9 / 16;
}
