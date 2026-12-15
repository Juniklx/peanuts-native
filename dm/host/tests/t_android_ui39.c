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
    assert(ui39_detail(128,0,0,0,255)==146);
    assert(ui39_detail(127,255,255,255,0)==109);
    for(int a=0;a<256;a++) for(int b=0;b<256;b++) for(unsigned p=0;p<4;p++) {
        int v=ui39_cubic(255,a,b,0,p);
        assert(v>=(a<b?a:b) && v<=(a>b?a:b));
        assert(v==ui39_cubic(0,b,a,255,3-p));
    }
    test(1,1);test(7,9);test(256,1024);test(512,1024);
    puts("FG-V39 UI: edge bounds, symmetry, coverage and both atlas sizes passed");
}
