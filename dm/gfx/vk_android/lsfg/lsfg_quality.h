// FG-V16: conservative integer-percent threshold and one-shot capture gate.
#pragma once
#include <stdint.h>
static inline unsigned lsfg_ui_percent(int value) {
    return value >= 0 && value <= 100 ? (unsigned)value : 50u;
}
static inline int lsfg_capture_pair(uint64_t count, int submitted, unsigned ng, int resampled) {
    return count > 0 && submitted && ng == 1 && !resampled;
}
static inline int lsfg_capture_ready(int at, uint64_t count, int submitted, unsigned ng, int resampled, int already) {
    return at > 0 && count >= (uint64_t)at && !already && lsfg_capture_pair(count, submitted, ng, resampled);
}
