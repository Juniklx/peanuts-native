// FG-V43. One observed BC1 sRGB UI binding. Keep the 840px atlas and
// GPU-written targets at their original size.
#pragma once
#include "vka_mask2x_v96.h"
#define UI43_MASK_SLOTS 192u
#define UI43_COLOR_SLOTS 48u
#define UI43_SIDE 135u
static inline int ui43_color(unsigned fmt,unsigned w,unsigned h) {
    return fmt==0x46 && w==UI43_SIDE && h==UI43_SIDE;
}
static inline int ui43_binding(uint64_t key,unsigned binding) {
    return key==UINT64_C(0x87d900168952ea49) && binding==257;
}
static inline size_t ui43_pitch(unsigned w) { return ((w+3u)/4u)*8u; }

// Decode into four planes. The last block row and column are partial.
static inline void ui43_decode(const uint8_t *src,uint8_t *planes,unsigned side) {
    size_t n=(size_t)side*side;
    for(unsigned y=0;y<side;y+=4) for(unsigned x=0;x<side;x+=4,src+=8) {
        unsigned a=src[0]+256u*src[1],b=src[2]+256u*src[3];
        uint8_t pal[4][4]={{0}};
        for(unsigned i=0;i<2;i++) {
            unsigned v=i?b:a, r=v>>11,g=(v>>5)&63,bl=v&31;
            pal[i][0]=(r<<3)|(r>>2);
            pal[i][1]=(g<<2)|(g>>4);
            pal[i][2]=(bl<<3)|(bl>>2);
            pal[i][3]=255;
        }
        for(unsigned c=0;c<4;c++) {
            unsigned u=pal[0][c],v=pal[1][c];
            pal[2][c]=a>b ? (2*u+v+1)/3 : (u+v)/2;
            pal[3][c]=a>b ? (u+2*v+1)/3 : 0;
        }
        for(unsigned j=0;j<4 && y+j<side;j++) for(unsigned i=0;i<4 && x+i<side;i++) {
            unsigned index=(src[4+j]>>(2*i))&3;
            for(unsigned c=0;c<4;c++) planes[c*n+(y+j)*side+x+i]=pal[index][c];
        }
    }
}
// BC1 transparent texels are black. Filter coverage first and normalize
// boundary colors by coverage so hidden black does not tint visible edges.
// Work: 4 source planes + 2 temporary planes + 4 output planes.
static inline void ui43_scale(const uint8_t *src,uint8_t *work,uint8_t *out,unsigned side) {
    size_t n=(size_t)side*side;
    uint8_t *tmp=work+4*n,*plane=work+6*n;
    ui43_decode(src,work,side);
    for(int c=3;c>=0;c--) {
        v96_mask2x(work+c*n,tmp,plane,side,side);
        for(size_t i=0;i<4*n;i++) {
            unsigned v=plane[i];
            if(c!=3) {
                unsigned a=out[4*i+3];
                v=a ? (v*255u+a/2)/a : 0;
            }
            out[4*i+c]=v>255 ? 255 : v;
        }
    }
}
