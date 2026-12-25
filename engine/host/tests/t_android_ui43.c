#include "../../gfx/vk_android/vka_ui43.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
    const unsigned side=135;
    size_t n=side*side, len=ui43_pitch(side)*34;
    assert(len==9248 && ui43_color(0x46,side,side));
    assert(!ui43_color(0x46,840,840) && !ui43_color(0x49,135,135));
    assert(ui43_binding(UINT64_C(0x87d900168952ea49),257));
    assert(!ui43_binding(UINT64_C(0x87d900168952ea49),258));
    assert(!ui43_binding(UINT64_C(0xe6a88e12dbae9743),257));
    assert(4+UI43_MASK_SLOTS+UI43_COLOR_SLOTS<=255);
    uint8_t *raw=calloc(1,len), *work=malloc(n*10), *out=malloc(n*16);
    assert(raw && work && out);
    for(size_t i=0;i<len;i+=8) raw[i+1]=0xf8;
    ui43_scale(raw,work,out,side);
    for(size_t i=0;i<n*16;i+=4)
        assert(out[i]==255 && !out[i+1] && !out[i+2] && out[i+3]==255);
    for(size_t i=0;i<len;i+=8) {
        raw[i+1]=0;raw[i+3]=0xf8;
        memset(raw+i+4,0xf5,4);
    }
    ui43_scale(raw,work,out,side);
    unsigned edges=0;
    for(size_t i=0;i<n*16;i+=4) {
        assert(out[i]==(out[i+3]?255:0) && !out[i+1] && !out[i+2]);
        edges+=out[i+3]>0 && out[i+3]<255;
    }
    assert(edges);
    uint8_t block[8]={0,248,31,0,228,0,0,0};
    ui43_decode(block,work,4);
    assert(work[0]==255 && work[33]==255 && work[2]==170 && work[35]==170 && work[51]==255);
    free(raw);free(work);free(out);
    puts("FG-V43: BC1 partial blocks, RGB, alpha edges, cache bounds and binding checks passed");
}
