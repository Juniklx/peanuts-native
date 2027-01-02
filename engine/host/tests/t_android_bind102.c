// Include the implementation to inject a damaged plan at the end of the test.
#include "../../gfx/vk_android/vka_bind.c"
#include <assert.h>

static uint32_t seed102 = 123;
static unsigned next102(void) { seed102 = seed102*1664525u+1013904223u; return seed102 >> 8; }
int main(void) {
    vka_bstate s = {0};
    vka_stats102 stats = {0};
    unsigned accepted = 0;
    const int regs[] = {-1,0,1,7,15,16,31,32,33,127,128,255,256};
    const int kinds[] = {1,2,3,4,5,7,8,9,10};
    for (int t = 0; t < 10000; ++t) {
        int st = t & 1;
        dmsh_vk_entry e = {.stage=st ? DMSH_VK_STAGE_FS : DMSH_VK_STAGE_VS, .bind_count=1+t%32};
        dmsh_vk_bind bs[32] = {0};
        for (int i = 0; i < e.bind_count; ++i) {
            dmsh_vk_bind *b = bs + i;
            b->kind = kinds[next102()%9]; b->binding = i+1; b->count = next102()%2;
            b->reg = regs[next102()%13]; b->sreg = regs[next102()%13];
            b->skind = next102()%4 ? 11+next102()%3 : 0;
            b->flags = next102()%8 ? 0 : DMSH_VK_BF_NOSLOT;
            if (i%5 == 0) b->flags |= (t%2 ? DMSH_VK_BF_RW : DMSH_VK_BF_ATOMIC);
            b->dim = next102()%8; b->desc = next102()%2 ? 7 : 1;
            if (i && next102()%8 == 0) b->set = DMSH_VK_SET_POOL;
        }
        vka_plan102 *p = vka_prepare102(&e,bs);
        assert(p);
        for (int j=0;j<10;++j) {
            for (int k=0;k<16;k++) {
                s.ubo[st][k]=(vka_range){j ? 4096+next102() : 0, next102()%128};
                s.ssbo[st][k]=(vka_range){j ? 8192+next102() : 0, j%2 ? 0 : 64};
            }
            for (int k=0;k<VKA_NTEX;k++) s.tex[st][k]=j ? (next102()%1024u<<20)|(next102()%1024u) : 0;
            for (int k=0;k<128;k++) s.samp[st][k]=next102()%1024u<<20;
            for (int k=0;k<32;k++) s.img[st][k]=j%2 ? next102()%1024u : 0;
            s.tex_first=s.samp_first=j%2 ? 256 : 0;
            s.tex_base=next102()%1024; s.samp_base=next102()%1024;
            unsigned align=j%4 ? 256 : 0;
            vka_res fast[32],ref[32];
            int pool=0, expected=0; uint64_t direct=0; char why[128];
            image_walk75 actual, expected_index;
            memset(&actual,0xff,sizeof actual);
            int n=vka_try102(p,&s,st,&e,bs,align,16,fast,32,&pool,j%2+1,&stats,&actual);
            int m=vka_walk_v23(&s,st,&e,bs,align,16,NULL,NULL,ref,32,&expected,why,sizeof why,&direct);
            if (m<0) { assert(n==0 && !pool); continue; }
            assert(n==m && n>0 && pool==expected);
            for(int k=0;k<n;k++) assert(equal102(fast+k,ref+k));
            image_index75(&expected_index,ref,m,1);
            assert(actual.indexed && actual.count==expected_index.count);
            assert(actual.writes==expected_index.writes && actual.rw_image==expected_index.rw_image);
            assert(!memcmp(actual.slot,expected_index.slot,(size_t)actual.count));
            ++accepted;
        }
        free(p);
    }
    assert(stats.fused==accepted && stats.fused_checked==stats.checked && !stats.index_mismatch);
    assert(accepted>70000 && stats.checked>40000 && stats.fallback && !stats.disabled);
    dmsh_vk_entry e={.stage=DMSH_VK_STAGE_VS,.bind_count=1};
    dmsh_vk_bind b={.kind=DMSH_VK_KIND_TEX,.skind=DMSH_VK_KIND_SAMP_UBO};
    assert(!vka_prepare102(&e,&b));
    b.skind=0;b.count=2;assert(!vka_prepare102(&e,&b));
    b.count=1;b.flags=VKA_BF_TABPOOL;assert(!vka_prepare102(&e,&b));
    b.flags=0;b.kind=DMSH_VK_KIND_SBUF_UBO;assert(!vka_prepare102(&e,&b));
    b.kind=DMSH_VK_KIND_CBUF;e.stage=DMSH_VK_STAGE_CS;assert(!vka_prepare102(&e,&b));
    e.stage=DMSH_VK_STAGE_VS;e.bind_count=33;assert(!vka_prepare102(&e,&b));
    e.bind_count=1;
    vka_plan102 *p=vka_prepare102(&e,&b);assert(p);
    dmsh_vk_bind copy=b;
    int pool=0;vka_res out;
    assert(!vka_try102(p,&s,0,&e,&copy,0,16,&out,1,&pool,1,&stats,NULL));
    assert(!vka_try102(p,&s,0,&e,&b,0,16,&out,0,&pool,1,&stats,NULL));
    assert(!vka_try102(p,&s,1,&e,&b,0,16,&out,1,&pool,1,&stats,NULL));
    image_walk75 damaged;
    vka_stats102 isolated={0};
    p->writes=1;
    assert(!vka_try102(p,&s,0,&e,&b,0,16,&out,1,&pool,2,&isolated,&damaged));
    assert(isolated.disabled && isolated.index_mismatch==1 && !isolated.fused);
    p->writes=0;
    assert(!vka_try102(p,&s,0,&e,&b,0,16,&out,1,&pool,2,&isolated,&damaged));
    assert(vka_try102(p,&s,0,&e,&b,0,16,&out,1,&pool,2,&stats,NULL)==1);
    p->ops[0].binding++;
    assert(!vka_try102(p,&s,0,&e,&b,0,16,&out,1,&pool,2,&stats,NULL));
    assert(stats.disabled && stats.mismatch==1);
    p->ops[0].binding--;
    assert(!vka_try102(p,&s,0,&e,&b,0,16,&out,1,&pool,1,&stats,NULL));
    free(p);
    printf("V102/V105: %u accepted out of 100000, field comparisons, fallback and shutdown passed\n",accepted);
}
