#include "../botw_fixed30.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    const char *scales[] = {"1.25","1.5","2"};
    const unsigned width[] = {2000,2400,3200}, height[] = {1125,1350,1800};
    for (int i=0; i<3; i++) {
        assert(botw30_requested("main",BOTW30_BUILD,"1",scales[i]));
        uint32_t q = vkrs_parse(scales[i]);
        assert(vkrs_dim(1600,q)==width[i] && vkrs_dim(900,q)==height[i]);
    }
    assert(!botw30_requested("main",BOTW30_BUILD,"0","1.25"));
    assert(!botw30_requested("main",BOTW30_BUILD,NULL,"2"));
    assert(!botw30_requested("main",BOTW30_BUILD,"1",NULL));
    assert(!botw30_requested("main",BOTW30_BUILD,"1","1"));
    assert(!botw30_requested("main",BOTW30_BUILD,"1","0.75"));
    assert(!botw30_requested("main","other","1","2"));
    assert(!botw30_requested("sdk",BOTW30_BUILD,"1","1.5"));
    // Output of the Peanuts step_* generator, starting 32 bytes before
    // a page boundary so the two ADRPs have different displacements.
    enum { A=0x1266880, T=0x126686c, P=0x1ea0000, S=0x1e9c000, X=P+0xfe0, N=X+68, E=0x1300000 };
    uint32_t a=0x1430e9d8, t=0x1430e9e7;
    const uint32_t original[] = {
        0x90ffffe8,0xbd401100,0x1e202008,0x540000ad,0x1e2e1001,0x1e212000,0x54000040,0x1e204008,0xf940ae88,
        0x17cf1620,0xf0ffffc8,0xb9401108,0x34000088,0x52091908,0x34000048,0x17cf1619,0x17cf164c
    };
    uint8_t *b=calloc(1,N);
    assert(b);
    memcpy(b+A,&a,4); memcpy(b+T,&t,4); memcpy(b+X,original,sizeof original);
    assert(!botw30_fix(b,N-1,E,P,S));
    assert(!botw30_fix(b,N,E,P,S-4096));
    assert(!botw30_fix(b,N,E,P,S+4));
    assert(!botw30_fix(b,N,E,P,P));
    assert(!botw30_fix(b,N,A,P,S));
    assert(!botw30_fix(b,N,E,X+4,S));
    assert(!botw30_fix(b,0,E,P,S));
    for (int i=-2;i<17;i++) {
        size_t k=i==-2 ? A : i==-1 ? T : X+4*i;
        b[k]^=1;
        assert(!botw30_fix(b,N,E,P,S));
        b[k]^=1;
        assert(!memcmp(b+X,original,sizeof original));
    }
    assert(botw30_fix(b,N,E,P,S)==X);
    assert(!memcmp(b+A,&a,4) && !memcmp(b+T,&t,4));
    for (int i=0;i<17;i++) {
        uint32_t word;
        memcpy(&word,b+X+4*i,4);
        assert(word==((i==6||i==14) ? 0xd503201fu : original[i]));
    }
    assert(!botw30_fix(b,N,E,P,S));
    free(b);
    puts("FG-V30 fixed scene tests passed");
}
