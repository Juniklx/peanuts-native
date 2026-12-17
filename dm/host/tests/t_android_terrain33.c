#include "../../gfx/vk_android/vka_terrain33.h"
#include <assert.h>
#include <stdio.h>
#define OP(n,o) (((n)<<16)|(o))
// Minimal fragment shader with both implicit and explicit samples.
static const uint32_t src[]={
    0x07230203,0x10000,0,30,0, OP(2,17),1, OP(3,14),0,1,
    OP(6,15),4,15,0x6e69616d,0,14, OP(3,16),15,7,
    OP(4,71),14,30,0, OP(4,71),9,34,0, OP(4,71),9,33,257,
    OP(4,71),10,34,0, OP(4,71),10,33,258,
    OP(2,19),1, OP(3,33),2,1, OP(3,22),3,32, OP(4,23),4,3,3, OP(4,23),5,3,4,
    OP(9,25),6,3,1,0,1,0,1,0, OP(3,27),7,6, OP(4,32),8,0,7,
    OP(4,59),8,9,0, OP(4,59),8,10,0,
    OP(4,43),3,12,0, OP(4,32),13,3,5, OP(4,59),13,14,3,
    OP(6,44),4,17,12,12,12,
    OP(5,54),1,15,0,2, OP(2,248),16,
    OP(4,61),7,18,9, OP(5,87),5,19,18,17,
    OP(4,61),7,20,10, OP(7,88),5,21,20,17,2,12,
    OP(3,62),14,19, OP(1,253), OP(1,56)
};
static void save(const char *name,const uint32_t *p,size_t n) {
    FILE *f=fopen(name,"wb"); assert(f); assert(fwrite(p,4,n,f)==n); assert(!fclose(f));
}
static void check42(const char *path,int array) {
    uint32_t input[256]; size_t n=0,len=0;
    t33_report st;
    uint64_t key=array ? UINT64_C(0x3b3a0fd3c9dc4abb) : UINT64_C(0xeb0afe555b86da79);
    assert(terrain42_key(key));
    t33_rule rule=terrain33_rule(key);
    memcpy(input,src,20); n=5;
    for(size_t i=5;i<sizeof src/4;i+=src[i]>>16) {
        unsigned op=src[i]&65535, count=src[i]>>16;
        if(op==54 && array) {
            uint32_t gradient[]={OP(4,23),22,3,2,OP(5,44),22,23,12,12};
            memcpy(input+n,gradient,sizeof gradient); n+=sizeof gradient/4;
        }
        if(array && op==87) {
            uint32_t grad[]={OP(8,88),5,19,18,17,4,23,23};
            memcpy(input+n,grad,sizeof grad); n+=sizeof grad/4;
        } else if(!array && op==88) {
            uint32_t bias[]={OP(7,87),5,21,20,17,1,12};
            memcpy(input+n,bias,sizeof bias); n+=sizeof bias/4;
        } else {
            memcpy(input+n,src+i,count*4);
            if(op==25 && !array) input[n+5]=0;
            n+=count;
        }
    }
    assert(!terrain33_patch(input,n,0,rule,&len,&st) && st.skipped==1);
    assert(!terrain33_transform(input,n,1,rule,&len,&st,1));
    uint32_t *out=terrain33_transform(input,n,0,rule,&len,&st,1);
    assert(out && st.sites==1 && st.extended==1 && !st.skipped);
    unsigned levels=0,taps=0,selects=0,original=0;
    for(size_t i=5;i<len;i+=out[i]>>16) {
        unsigned op=out[i]&65535;
        assert(out[i]>>16);
        if(op==106) levels++;
        if(op==169) selects++;
        if((op==87 || op==88) && out[i+3]==(array?18u:20u)) {
            if(out[i+5]==2) taps++;
            if(out[i+5]==(array?4u:1u)) original++;
        }
    }
    assert(levels==1 && taps==4 && selects==1 && original==1);
    if(path) save(path,out,len);
    free(out);
}
int main(int argc,char **argv) {
    assert(!terrain42_key(UINT64_C(0xef9e314de2941c4d)));
    assert(!terrain42_key(UINT64_C(0x9a08f70c2775ebe7)));
    assert(terrain42_operands(87,6,0) && terrain42_operands(88,10,140));
    assert(!terrain42_operands(87,6,1) && !terrain42_operands(88,7,4));
    assert(!terrain42_operands(87,7,16) && !terrain42_operands(88,8,6));
    check42(argc==15?argv[13]:NULL,0);
    check42(argc==15?argv[14]:NULL,1);
    puts("FG-V42: two terrain keys, Bias, Grad, original samples and mip guards passed");
    t33_report st;
    assert(!terrain33_rule(UINT64_C(0x13540660ad78e484)).group);
    assert(!terrain33_rule(UINT64_C(0xab575ca5417ee19d)).group);
    const uint64_t keys[]={UINT64_C(0xef9e314de2941c4d),UINT64_C(0xeb0afe555b86da79),
                           UINT64_C(0x3b3a0fd3c9dc4abb),UINT64_C(0x9a08f70c2775ebe7)};
    for (int j=0;j<4;j++) {
        uint32_t input[256]; size_t n=sizeof src/4, len=0;
        memcpy(input,src,sizeof src);
        if (j<2) for (size_t i=5;i<n;i+=input[i]>>16) {
            if ((input[i]&65535)==25) input[i+5]=0;
        }
        t33_rule rule=terrain33_rule(keys[j]);
        assert(rule.group==(j<2 ? 1u:2u) && rule.binding==(j==1 ? 258u:257u));
        assert(!terrain33_patch(input,n,1,rule,&len,&st));
        assert(!terrain33_patch(input,n-2,0,rule,&len,&st));
        assert(!terrain33_patch(input,n,0,terrain33_rule(keys[j<2?2:0]),&len,&st));
        uint32_t *p=terrain33_patch(input,n,0,rule,&len,&st);
        assert(p && st.sites==1 && st.skipped==0);
        unsigned queries=0, taps=0, keep=0, sel=0, cap=0;
        for (size_t i=5;i<len;) {
            unsigned count=p[i]>>16, op=p[i]&65535;
            assert(count && count<=len-i);
            if (op==17 && p[i+1]==50) cap++;
            if (op==103) queries++;
            if (op==87 || op==88) {
                if (p[i+3]==(j==1?20u:18u)) taps++;
                else keep++;
            }
            if (op==169 && p[i+2]==(j==1?21u:19u)) sel++;
            i+=count;
        }
        assert(cap==1 && queries==1 && taps==5 && sel==1 && keep==1);
        if (argc==5 || argc==9 || argc>=13) save(argv[1+j],p,len);
        free(p);
    }
    const uint64_t light[]={UINT64_C(0xaafe364101139e6e),UINT64_C(0x2cf39271f4d646f8),
                            UINT64_C(0x5e6a5ab088691322),UINT64_C(0xce0c19a1911771bb),
                            UINT64_C(0x7b67ec50b3fd034c),UINT64_C(0x89c4fd9e9e4f3990),
                            UINT64_C(0xf7ae566954720d53),UINT64_C(0x87ace655ef1c9d07)};
    const unsigned bindings[]={259,259,258,258,259,259,259,260};
    assert(!light34_rule(UINT64_C(0x7a8bb7784aec9536)).group);
    assert(!light34_rule(UINT64_C(0x0eeb23f2b287a638)).group);
    for (int j=0;j<8;j++) {
        uint32_t input[256]; size_t n=sizeof src/4, len=0;
        t33_rule rule=j<4 ? light34_rule(light[j]) : rain38_rule(light[j]);
        assert(!(j<4 ? rain38_rule(light[j]) : light34_rule(light[j])).group);
        int first=bindings[j]!=258;
        assert(!terrain33_rule(light[j]).group && !light34_rule(keys[j%4]).group);
        assert(rule.group==1 && rule.side==96 && rule.binding==bindings[j]);
        memcpy(input,src,sizeof src);
        for (size_t i=5;i<n;i+=input[i]>>16)
            if ((input[i]&65535)==71 && input[i+1]==9 && input[i+2]==33) input[i+3]=first ? bindings[j] : 259;
        assert(!terrain33_patch(input,n,0,rule,&len,&st)); // array
        for (size_t i=5;i<n;i+=input[i]>>16)
            if ((input[i]&65535)==25) input[i+5]=0;
        assert(!terrain33_patch(input,n,1,rule,&len,&st)); // different set
        uint32_t *p=terrain33_patch(input,n,0,rule,&len,&st);
        assert(p && st.sites==1 && !st.skipped);
        unsigned side=0, eq=0, taps=0, other=0, select=0;
        for (size_t i=5;i<len;i+=p[i]>>16) {
            unsigned op=p[i]&65535;
            if (op==43 && p[i+3]==96) side++;
            if (op==170) eq++;
            if (op==87 || op==88) {
                if (p[i+3]==(first ? 18u:20u)) taps++;
                else other++;
            }
            if (op==169 && p[i+2]==(first ? 19u:21u)) select++;
        }
        assert(side==1 && eq==2 && taps==5 && other==1 && select==1);
        if (argc>=13 || (argc==9 && j<4)) save(argv[5+j],p,len);
        free(p);
    }
    puts("FG-V38: four rain variants and binding isolation passed");
    puts("FG-V34: four 96x96 lighting rules and isolation passed");
    puts("FG-V33: four fragment variants, mixed sizes, descriptor isolation and invalid input guards passed");
}
