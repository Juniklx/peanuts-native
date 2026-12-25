#include "../../gfx/vk_android/vka_ui40.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../gfx/vk_android/vka_ui39.h"
static void test(unsigned w,unsigned h) {
    size_t n=(size_t)w*h;
    uint8_t *src=malloc(n),*out=malloc(16*n),*tmp=malloc(5*n);
    assert(src && out && tmp);
    memset(src,77,n);
    ui39_mask4x(src,tmp,out,w,h,1);
    for(size_t i=0;i<16*n;i++) assert(out[i]==77);
    memset(src,0,n);
    for(unsigned y=0;y<h;y++) src[y*w+w/2]=255;
    for(int sharp=0;sharp<=1;sharp++) {
        ui39_mask4x(src,tmp,out,w,h,sharp);
        for(unsigned y=0;y<h*4;y++) {
            const uint8_t *p=out+(size_t)y*w*4;
            if(w==1) { assert(p[0]==255 && p[3]==255); continue; }
            unsigned start=4*(w/2);
            for(unsigned i=0;i<4;i++) assert(p[start-2+i]==p[start+5-i]);
            assert(p[start-3]==0 && p[start+6]==0);
            unsigned sum=0;
            for(unsigned i=0;i<4*w;i++) sum+=p[i];
            assert(sum>=1016 && sum<=1024);
        }
    }
    free(src);free(out);free(tmp);
}
int main(void) {
    assert(ui40_binding(UINT64_C(0xaa209f57b133e862),257));
    assert(ui40_binding(UINT64_C(0xaa209f57b133e862),258));
    assert(!ui40_binding(UINT64_C(0xaa209f57b133e862),259));
    assert(!ui40_binding(UINT64_C(0x87d900168952ea49),258));
    assert(!ui40_binding(UINT64_C(0xaf07227eeb90304b),257));
    assert(!ui40_binding(UINT64_C(0x927c123422ea91e2),257));
    assert(!ui40_size(1,96,96) && !ui40_size(0x49,96,96));
    assert(!ui40_size(0x46,48,48) && !ui40_size(0x49,48,64));
    unsigned count=0;
    for(unsigned w=1;w<=1024;w++) {
        if(ui40_size(1,w,w) || ui40_size(0x49,w,w)) {
            assert(w%4==0 && w<=128);
            test(w,w);
            count++;
        }
    }
    assert(count==9);
    puts("FG-V40 UI: binding guards, mask sizes and coverage passed");
}
