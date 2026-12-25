// V95: standard BC4 UNORM decoding (little-endian selector stream).
// Independent implementation of the BC4 block format; no guest assets.
#pragma once
#include <stdint.h>
#include <stddef.h>
static void v95_bc4_block(const uint8_t *b,uint8_t *out,size_t pitch) {
    unsigned p[8]={b[0],b[1],0,0,0,0,0,0};
    if(p[0]>p[1]) {
        for(unsigned i=1;i<=6;i++) p[i+1]=((7-i)*p[0]+i*p[1]+3)/7;
    } else {
        for(unsigned i=1;i<=4;i++) p[i+1]=((5-i)*p[0]+i*p[1]+2)/5;
        p[6]=0; p[7]=255;
    }
    uint64_t sel=0;
    for(unsigned i=0;i<6;i++) sel|=(uint64_t)b[i+2]<<(8*i);
    for(unsigned y=0;y<4;y++) for(unsigned x=0;x<4;x++) {
        out[y*pitch+x]=(uint8_t)p[sel&7]; sel>>=3;
    }
}
static void v95_bc4_atlas(const uint8_t *src,uint8_t *dst) {
    for(unsigned y=0;y<1024;y+=4) for(unsigned x=0;x<512;x+=4) {
        v95_bc4_block(src,dst+(size_t)y*512+x,512); src+=8;
    }
}
