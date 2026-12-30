"""Run the production support allocator against a simulated scratch arena."""
from pathlib import Path
import subprocess
import tempfile

src = (Path(__file__).resolve().parents[2]/"engine/gfx/vk_android/vka_draw.c").read_text()
code = r"""
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#define VKA_SUPPORT_SIZE 2048
#define DMSH_VK_F_ALPHA_TEST 1
#define NVN_ALPHA_FUNC_ALWAYS 8
#define VLOG(...) printf(__VA_ARGS__)
#define vka_frame() 120
typedef struct { unsigned buf; uint8_t *ptr; unsigned off; } vka_span;
typedef struct { unsigned buf,off,range; } VkDescriptorBufferInfo;
typedef struct { struct { int alpha_func; } color; float alpha_ref; } vka_dstate;
struct entry { int flags; } e={1};
typedef struct { struct entry *e; } vka_shader;
static struct { int on,rsc,full_w,full_h; } R={1,1,100,100};
static struct { int tx,w,h; } g_rsx[2];
static struct { int ub_align; } V={256};
static int g_drv_memo=1,vka_rs_q=5,used,fail;
static uint8_t arena[2048][2048],base[2048];
static vka_span g_support={1,base,0};
static int vka_scratch(int size,int align,vka_span *s) {
    assert(size==2048 && align==256 && used<2048);
    if(fail) return 0;
    *s=(vka_span){2,arena[used],used*2048u}; ++used; return 1;
}
"""
code += src[src.index("typedef struct { int valid, alpha;"):src.index("static int g_drv_memo")]
code += src[src.index("static int rs_support("):src.index("static uint64_t g_bs_frame")]
code += r"""
static vka_shader sh={&e};
static vka_dstate d={{1},0};
static VkDescriptorBufferInfo bi;
static int bind(int k) {
    d.alpha_ref=(float)k;
    return rs_support(&d,1,&sh,&bi);
}
int main(void) {
    memset(base,23,sizeof base);
    rs_begin93(1);
    for(int i=0;i<80;++i) assert(bind(i%8));
    assert(used==8 && rescued93==72);
    assert(bind(7) && same93==1);
    fail=1; assert(!bind(9)); assert(bind(7)); fail=0;
    rs_begin93(1); assert(bind(7) && used==9);
    rs_begin93(0);
    for(int i=0;i<80;++i) assert(bind(i%8));
    assert(used==89);
    static uint8_t expected[800][2048];
    for(int mode=0;mode<2;mode++) {
        used=0;
        for(int i=0;i<800;i++) {
            if(!(i%100)) rs_begin93(mode);
            vka_rs_q=5+i/49%3;
            g_rsx[1].tx=i/9%2;
            g_rsx[1].w=g_rsx[1].h=i/15%2?100:50;
            d.color.alpha_func=i/7%2;
            assert(bind(i%11) && bi.range==2048 && bi.buf==2 && bi.off/2048<(unsigned)used);
            if(mode) assert(!memcmp(expected[i],arena[bi.off/2048],2048));
            else memcpy(expected[i],arena[bi.off/2048],2048);
        }
    }
    rs_begin93(0); g_drv_memo=0; used=0;
    assert(bind(1) && bind(1) && used==2);
    return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    for flags in (["-O2"], ["-O1","-no-pie","-fsanitize=address,undefined","-fno-sanitize-recover=all"]):
        exe = Path(tmp)/"support"
        subprocess.run(["cc","-std=c11","-Wall","-Wextra","-Werror",*flags,"-x","c","-","-o",exe],
                       input=code,text=True,check=True)
        subprocess.run([exe],check=True)
