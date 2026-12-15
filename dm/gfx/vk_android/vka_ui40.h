#pragma once
#include <stdint.h>

static inline int ui40_size(unsigned fmt,unsigned w,unsigned h) {
    if(w!=h) return 0;
    if(fmt==1) return w==36 || w==48 || w==64 || w==80;
    return fmt==0x49 && (w==24 || w==32 || w==36 || w==48 || w==64 || w==84 || w==120 || w==128);
}
static inline int ui40_binding(uint64_t key,unsigned binding) {
    switch(key) {
    case UINT64_C(0x11bb9006c60d49d6):
    case UINT64_C(0xaa209f57b133e862): return binding==257 || binding==258;
    case UINT64_C(0x21c3455c9a5c4bf9):
    case UINT64_C(0xaf07227eeb90304b): return binding==258;
    case UINT64_C(0x87d900168952ea49):
    case UINT64_C(0xe6a88e12dbae9743): return binding==257;
    default: return 0;
    }
}
