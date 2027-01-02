"""Exercise the real newest-first walk, coverage proof and V100 reader."""
from pathlib import Path
import subprocess
import tempfile

vk = Path(__file__).resolve().parents[2] / "engine/gfx/vk_android"
src = (vk/"vka_tex_gw.c").read_text()
types = (vk/"vka_tex_int.h").read_text()
code = r"""
#include <assert.h>
#include <stdatomic.h>
#include <pthread.h>
#include "vka_spanix.h"
"""
code += '\n'.join(x for x in types.splitlines() if x.startswith('enum { GW_COPY,') or '} gw_t;' in x)
code += r"""
static gw_t g_gw[16];
static int g_ngw, corrupt, remap;
static _Atomic int g_ngw_atom;
static _Atomic uint64_t epoch=7;
static pthread_mutex_t g_tmu=PTHREAD_MUTEX_INITIALIZER;
static vksx_cover g_gwcov;
static uint64_t bits, g_ubs_ov_calls, g_ubs_ov_scan, ticks;
static uint64_t cntvct(void){return ++ticks;}
#define GWIX_ALL 0
#define gwix_query(a,b,c,d) (&bits)
#define gwf_may_hit(a,b,c) 1
#define gw_src_overwritten(a,b,c,d) 0
static uint64_t vka_done(void){if(remap) ++epoch;return 1;}
static int vka_cpu_read_gpu(uint64_t a,uint64_t n,void *p){memcpy(p,(void *)(uintptr_t)a,n);return 1;}
#define dm_guest_read_mapped(a,b,c) abort()
"""
start = src.index("static void gw_put(", src.index("// apply pending gw_t writes"))
code += src[start:src.index('// Guest range',start)]
code += r"""
static int vka_tex_gw_read(uint64_t a,uint64_t n,void *out){
    vka_cpu_read_gpu(a,n,out);
    if(corrupt) ((uint8_t *)out)[0]^=1;
    return vka_tex_gw_overlay(a,n,out);
}
#include "vka_cb100.h"
static uint8_t guest[65536], expected[65536], out[65536], data[65536];
static vka_ub_q q;
static uint64_t addr;
static unsigned rng=42;
static unsigned pick(void){return rng=rng*1664525u+1013904223u;}
static void reset(void){
    vka_ub_reset(&q); bits=g_ngw=g_ngw_atom=0;
    memcpy(expected,guest,sizeof guest); memset(out,0xcd,sizeof out);
}
static void add(unsigned off,unsigned n,unsigned kind){
    int i=g_ngw++;
    bits|=1ull<<i; g_ngw_atom=g_ngw;
    g_gw[i]=(gw_t){.lo=addr+off,.hi=addr+off+n,.kind=kind,.data=data+i,.value=0x34567897};
    if(kind==GW_UPDATE){
        assert(vka_ub_defer(&q,addr+off,n,data+i,NULL));
        memcpy(expected+off,data+i,n);
    }else if(kind==GW_FILL){
        for(unsigned j=0;j<n;++j)expected[off+j]=((uint8_t *)&g_gw[i].value)[j%4];
    }
}
int main(void){
    addr=(uintptr_t)guest;
    for(unsigned i=0;i<65536;i++){guest[i]=pick()>>24;data[i]=pick()>>24;}
    mode100=1;
    reset();add(0,65536,GW_UPDATE);
    assert(read100(&q,addr,out,&epoch,7,1) && cb100.full==1 && !memcmp(out,data,65536));
    for(int i=0;i<5000;i++){
        reset();
        unsigned n=1+pick()%12;
        for(unsigned j=0;j<n;j++){
            unsigned off=pick()%65536, len=1+pick()%(65536-off);
            if(len>65520)len=65520;
            add(off,len,j && pick()%4==0 ? GW_FILL:GW_UPDATE);
        }
        assert(read100(&q,addr,out,&epoch,7,1));
        assert(!memcmp(out,expected,sizeof out));
    }
    assert(cb100.partial && cb100.skipped && cb100.checked==12 && cb100.direct==5001);
    reset();add(0,128,GW_UPDATE);
    g_ngw_atom=0; assert(!read100(&q,addr,out,&epoch,7,0));
    g_ngw_atom=1; g_gw[0].fence=1; assert(!read100(&q,addr,out,&epoch,7,0));
    g_gw[0].fence=0;g_gw[0].hi--;
    assert(!read100(&q,addr,out,&epoch,7,0)); // one byte missing
    reset();add(0,256,GW_UPDATE);add(32,10,GW_OPAQUE);
    assert(!read100(&q,addr,out,&epoch,7,0));
    reset();add(0,256,GW_OPAQUE);add(0,256,GW_UPDATE);
    assert(read100(&q,addr,out,&epoch,7,0));
    assert(!read100(&q,addr,out,&epoch,6,0));
    remap=1;assert(!read100(&q,addr,out,&epoch,7,0));remap=0;
    assert(cb100.remap==2);
    reset();add(1024,128,GW_UPDATE);mode100=2;corrupt=1;
    assert(!read100(&q,addr,out,&epoch,8,0) && disabled100 && cb100.mismatch==1);
    assert(!read100(&q,addr,out,&epoch,8,0));
    vka_ub_free(&q);free(g_gwcov.r);
}
"""
with tempfile.TemporaryDirectory() as d:
    for flags in (['-O2'], ['-O1','-no-pie','-fsanitize=address,undefined','-fno-sanitize-recover=all']):
        exe=Path(d)/'cb100'
        subprocess.run(['cc','-std=c11','-Wall','-Werror','-pthread',*flags,'-I',vk,'-x','c','-','-o',exe],
                       input=code,text=True,check=True)
        subprocess.run([exe],check=True)
print("V100: 5000 randomized CB3 ranges, full coverage, holes, opaque writes, remaps and mismatch shutdown passed")
