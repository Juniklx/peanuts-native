#pragma once
#include <stdint.h>

// Replay thread only. Metadata pointers are consumed before the next draw.
// Slot zero is the color output. Depth uses slot eight.
void vka_focus89_pass(uint64_t color, uint64_t depth);
int vka_focus89_draw(char kind, uint64_t geometry, uint64_t pixel, uint64_t work);
char *vka_focus89_input(unsigned binding, unsigned elem, int tid, int helper, int storage);
enum { META89 = 288 };
