"""Compare both UBO paths using the production shadow queue and a mock placement."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
vk = root/"engine/gfx/vk_android"
draw = (vk/"vka_draw.c").read_text()
code = r"""
#include <assert.h>
#include <vulkan/vulkan_core.h>
#include "vka_ub_defer.h"
#include "vka_ubo83.h"
#include "vka_reach97.h"
#include "vka_diag98.h"
static int diag98,g_prof;
static unsigned mask98;
static counters98 stats98;
static uint64_t ticks;
static uint64_t cntvct(void) { return ++ticks; }
static unsigned span=256;
static int reach97,base97;
static struct shader {unsigned cb97_bytes,cb97_binding,cb97_reason; uint64_t key;} shader, *sh=&shader;
static struct {uint64_t attempts,eligible,variant,reasons[R97_OK+1],copies,bytes;} stats97;
typedef struct { VkBuffer buf; uint64_t off; uint8_t *ptr; } vka_span;
typedef struct { uint64_t addr,size; unsigned binding,elem; } range;
static struct { vka_ub_q q; vka_span m_span[VKA_UBM_N]; } UB;
static struct { unsigned ub_range,ub_align,null_desc; } V={65536,256,1};
static vka_span g_zero;
static uint8_t arena[128][65536];
static unsigned used,queries,change,fail;
static uint64_t other,g_ubs_memo,g_ubs_inc,g_ubs_n,g_ubs_copy,g_ubs_place;
static int shortcut96,mode83;
static unsigned total83,hits83,fills83;
static struct { uint64_t shortcut,copied,large,cb3_match; } buffers96;
static _Atomic uint64_t generation=1;
static const _Atomic uint64_t *epoch83=&generation;
static ubo83_span slots83[2][64];
#define VKA_ENV(k,d) (d)
#define vka_tex_gw_other() other
#define ubs_note(sz) (++g_ubs_n)
#define ub_apply(a,out,n) vka_ub_apply(&UB.q,a,out,n)
#define cpu_read(a,out,n) 0
int vka_ubo83_fill(ubo83_span *s,uint64_t a,uint64_t gen) {
    if(a!=4096) return 0;
    *s=(ubo83_span){gen,4096,4096+span,0,(VkBuffer)1};
    return 1;
}
static int ub_overlaps(uint64_t a,uint64_t n) {
    if(change) { ++generation; change=0; }
    return vka_ub_overlaps(&UB.q,a,n);
}
static int vka_scratch(uint64_t n,unsigned align,vka_span *s) {
    assert(used<128 && (n==256 || n==512 || n==65536) && align==256);
    if(fail) return 0;
    *s=(vka_span){(VkBuffer)2,used*65536u,arena[used]}; ++used;
    return 1;
}
static struct { uint64_t count, base, overlay, fallback, retries; } cb99;
static int opaque;
static void vka_tex_gw_base99(uint64_t a,uint64_t n,void *out) { memset(out,other,n); }
static int vka_tex_gw_overlay(uint64_t a,uint64_t n,void *out) { ub_apply(a,out,n); return !opaque; }
static int vka_tex_gw_read(uint64_t a,uint64_t n,void *out) {
    memset(out,other,n); ub_apply(a,out,n); return 1;
}
#define vka_tex_gw_overlay100(a,n,p,l,h) vka_tex_gw_overlay(a,n,p)
#include "vka_cb100.h"
"""
code += draw[draw.index('static int shadow96('):draw.index('// A uniform buffer: bound in place')]
code += r"""
static int ubo_desc(uint64_t a,uint64_t n,VkDescriptorBufferInfo *bi) {
    ++queries; assert(ub_overlaps(a,n));
    return shadow96(a,n,bi,0,0);
}
static VkDescriptorBufferInfo bind(int st) {
    unsigned i=0;
    range r[]={{4096,span,0,0}};
    struct state { struct { range ubo[1][1]; } b; } state={0}, *d=&state;
    d->b.ubo[0][0]=r[0];
    VkDescriptorBufferInfo out={0},*bi=&out;
"""
a=draw.index("            int direct83 = 0;")
code += draw[a:draw.index("            w->pBufferInfo = bi;",a)]
code += r"""
    return out;
}
#include <stdio.h>
#define DMSH_VK_BF_RW 1
static char note[300];
#define VLOG(...) snprintf(note,sizeof note,__VA_ARGS__)
static uint64_t vka_addr_run(uint64_t addr,uint64_t n,VkBuffer *b,VkDeviceSize *off) {
    if(addr==4096) { assert(n==1872); return 1536; }
    assert(addr==5632 && n==336); return n;
}
static uint64_t nvn_sparse_run(uint64_t addr,uint64_t size,uint64_t *p) {
    assert(addr==4096 && size==1872);
    return 0;
}
static void probe(uint64_t addr) {
    int i=0,st=5;
    struct { uint64_t addr,size; unsigned binding,flags; } r[]={{addr,1872,15,1}};
    VkDescriptorBufferInfo original={(VkBuffer)1,64,1536},*bi=&original;
"""
a=draw.index("                    if (shortcut96 && r[i].addr <=")
code += draw[a:draw.index('                    VRED("shader',a)]
code += r"""
    assert(bi->range==1536 && bi->offset==64 && bi->buffer==(VkBuffer)1);
}
int main(void) {
    shortcut96=0; probe(4096); assert(!note[0]);
    shortcut96=1; probe(UINT64_MAX-100); assert(!note[0]);
    probe(4096); assert(strstr(note,"writable=1 requested=1872 bound=1536 direct=1536 tail_direct=336 virtual_run=0"));
    uint8_t expected[256];
    for(int mode=0;mode<=1;mode++) {
        shortcut96=mode; other=0; used=queries=0;
        vka_ub_reset(&UB.q);
        memset(expected,0,256);
        for(unsigned j=0;j<64;j++) {
            uint8_t value=(uint8_t)(j+1);
            assert(vka_ub_defer(&UB.q,4096+j,1,&value,NULL));
            expected[j]=value;
            VkDescriptorBufferInfo a=bind(0),b=bind(0);
            assert(a.buffer==(VkBuffer)2 && a.range==256 && b.offset==a.offset && b.buffer==a.buffer);
            assert(!memcmp(expected,arena[a.offset/65536],256));
        }
        assert(queries==(mode?0:128) && used==64);
        if(mode) {
            assert(buffers96.shortcut==128 && buffers96.cb3_match==64*256 && buffers96.copied==64*256);
            change=1; bind(0); assert(queries==1);
            ++other; assert(bind(1).buffer==(VkBuffer)2 && used==65);
            assert(arena[64][255]==1 && buffers96.cb3_match==64*256);
            fail=1; ++other; assert(!bind(0).buffer && buffers96.copied==65*256);
        }
    }
    fail=0; used=0; ++generation; span=65536;
    assert(!ticks && !stats98.attempts);
    diag98=g_prof=1;
    reach97=base97=1;
    shader=(struct shader){512,0,R97_OK};
    VkDescriptorBufferInfo small=bind(0);
    assert(small.range==512 && !memcmp(arena[0],expected,64) && arena[0][511]==other);
    assert(bind(0).range==512 && stats97.copies==1 && stats97.bytes==512);
    reach97=2; assert(bind(0).range==65536);
    assert(!memcmp(arena[0],arena[1],512));
    assert(stats98.attempts==3 && stats98.copies==2 && stats98.memo==1);
    assert(stats98.bytes==65536+512 && stats98.builds==2 && stats98.build==2);
    assert(stats98.probes==3 && stats98.overlap==3);
    mask98=3;
    reach97=1; base97=0; assert(bind(0).range==65536);
    assert(stats98.dry==1 && stats98.flags[1]==1 && stats98.blocked==1);
    assert(stats98.table[0].memo==2 && stats98.table[0].blocked==1);
    mask98=0;
    base97=1; shader.cb97_binding=2; assert(bind(0).range==65536);
    shader.cb97_binding=0; shader.cb97_reason=R97_DYNAMIC;
    assert(bind(0).range==65536 && stats97.reasons[R97_DYNAMIC]==1);
    shader.cb97_reason=R97_OK; assert(bind(1).range==65536);
    change=1; assert(bind(0).range==65536);
    reach97=0; assert(bind(0).range==65536);
    reach97=1; base97=0; shader.key=UINT64_C(0x5ee9a682fff60855);
    ++other;
    VkDescriptorBufferInfo target=bind(0);
    assert(cb99.count==1 && cb99.base==1 && cb99.overlay==1 && !cb99.retries);
    assert(!memcmp(arena[target.offset/65536],expected,64));
    assert(arena[target.offset/65536][65535]==other);
    ++other; opaque=1; target=bind(0);
    assert(cb99.count==2 && cb99.retries==1 && cb99.fallback==1);
    for(int i=0;i<65536;++i) assert(!arena[target.offset/65536][i]);
    vka_ub_reset(&UB.q); reach97=1;
    assert(bind(0).range==65536 && bind(0).buffer==(VkBuffer)1);
    assert(stats98.attempts==stats97.attempts);
    assert(stats98.copies+stats98.memo+stats98.failed==stats98.attempts);
    counters98 counts={0};
    for(uint64_t i=0;i<9;i++) note98(&counts,0,i|(i<<32),1,65536,0);
    assert(counts.overflow==1 && counts.bytes==9*65536);
    note98(&counts,0,0,0,0,0);
    assert(counts.failed==1 && !counts.memo);
    vka_ub_free(&UB.q);
}
"""
assert 'FG-V96 short:' in draw
with tempfile.TemporaryDirectory() as tmp:
    for flags in (["-O2"], ["-O1","-no-pie","-fsanitize=address,undefined","-fno-sanitize-recover=all"]):
        exe = Path(tmp)/"shadow"
        subprocess.run(["cc","-std=c11","-Wall","-Werror",*flags,"-I",root/"third_party/vulkan-headers/include",
                        "-I",vk,"-x","c","-","-o",exe],input=code,text=True,check=True)
        subprocess.run([exe],check=True)
