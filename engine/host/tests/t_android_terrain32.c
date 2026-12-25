#include "../../gfx/vk_android/vka_terrain32.h"
#include <assert.h>
#include <stdio.h>
#include <math.h>
#define OP(n,o) (((n)<<16)|(o))
// Minimal vertex shader, direct sampler2DArray reads at bindings 1,2,3.
// The last binding must stay unchanged.
static const uint32_t shader[]={
    0x07230203,0x10000,0,25,0, OP(2,17),1, OP(3,14),0,1,
    OP(6,15),0,15,0x6e69616d,0,14,
    OP(4,71),14,11,0,
    OP(4,71),9,34,0, OP(4,71),9,33,1,
    OP(4,71),10,34,0, OP(4,71),10,33,2,
    OP(4,71),11,34,0, OP(4,71),11,33,3,
    OP(2,19),1, OP(3,33),2,1, OP(3,22),3,32, OP(4,23),4,3,3, OP(4,23),5,3,4,
    OP(9,25),6,3,1,0,1,0,1,0, OP(3,27),7,6, OP(4,32),8,0,7,
    OP(4,59),8,9,0, OP(4,59),8,10,0, OP(4,59),8,11,0,
    OP(4,43),3,12,0, OP(4,32),13,3,5, OP(4,59),13,14,3,
    OP(6,44),4,17,12,12,12,
    OP(5,54),1,15,0,2, OP(2,248),16,
    OP(4,61),7,18,9,  OP(7,88),5,19,18,17,2,12,
    OP(4,61),7,20,10, OP(7,88),5,21,20,17,2,12,
    OP(4,61),7,22,11, OP(7,88),5,23,22,17,2,12,
    OP(3,62),14,19, OP(1,253), OP(1,56)
};
static void save(const char *name,const uint32_t *p,size_t n) {
    FILE *f=fopen(name,"wb");assert(f);assert(fwrite(p,4,n,f)==n);assert(!fclose(f));
}
int main(int argc,char **argv) {
    size_t n=sizeof shader/4, len=0;
    terrain32_result stats;
    assert(terrain32_mask(UINT64_C(0x6ecc2d6a182ad7dd))==3);
    assert(terrain32_mask(UINT64_C(0xc3f083a9abd06111))==1);
    assert(!terrain32_mask(UINT64_C(0x0224fecce6565477)));
    assert(!terrain32_patch(shader,n,0,0,&len,&stats));
    assert(!terrain32_patch(shader,n,1,3,&len,&stats));
    assert(!terrain32_patch(shader,n-3,0,3,&len,&stats));
    if (argc==3) save(argv[1],shader,n);
    for (unsigned mode=1;mode<=3;mode++) {
        uint32_t *p=terrain32_patch(shader,n,0,mode,&len,&stats);
        assert(p && stats.sites[0]==(mode&1) && stats.sites[1]==(mode>>1) && !stats.skipped);
        unsigned samples=0, unaffected=0;
        for (size_t i=5;i<len;) {
            unsigned count=p[i]>>16, op=p[i]&65535;
            assert(count && count<=len-i);
            if (op==88) { samples++; if (p[i+2]==23 && p[i+3]==22) unaffected++; }
            i+=count;
        }
        assert(samples==(mode==3 ? 9u:6u) && unaffected==1);
        if (mode==3 && argc==3) save(argv[2],p,len);
        free(p);
    }
    puts("FG-V32 vertex sampling: opt-out, binding masks, 4 taps, unrelated binding and malformed input passed");
    return 0;
}
