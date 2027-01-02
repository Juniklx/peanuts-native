"""Compare the FG-V75 index and real render-pass hazard checks with linear scans."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
vk = root / "engine/gfx/vk_android"
draw = (vk / "vka_draw.c").read_text()
bind = (vk / "vka_bind.h").read_text()
code = r"""
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#define VKA_NSTAGE 8
#define DMSH_VK_BF_RW 1
#define DMSH_VK_BF_ATOMIC 2
#define VKA_POOL_READS 1
typedef struct { int gs_fx; } vka_shader;
typedef struct { int rast_discard; } vka_dstate;
static int vka_tex_id_in_pass_rec(int id, uint8_t dim) { return (abs(id)+dim)%3; }
"""
code += bind[bind.index("enum {\n    VKA_R_NULL"):bind.index("} vka_res;")+len("} vka_res;")]
code += """
static struct { int n[8],pool[8]; vka_res r[8][4096]; } g_wk;
"""
code += bind[bind.index("enum { IMAGE_WALK_LIMIT"):bind.index("// Prepared before publishing")]
code += "static image_walk75 g_images75[VKA_NSTAGE];\n"
code += draw[draw.index("static inline int image_slot75"):draw.index("static void walk_all(")]
code += draw[draw.index("static int draw_writes("):draw.index("// depth feedback loops kept in the pass")]
code += r"""
int main(void) {
    srand(75);
    int sizes[] = {-1,0,1,6,17,32,63,64,65,4096};
    vka_shader s[8] = {0}, *sh[8] = {0};
    for (unsigned step=0; step<30000; ++step) {
        int st = rand()%8, n = sizes[step%10];
        if (n==4096 && step>100) n = rand()%65;
        vka_dstate d = {.rast_discard=rand()%2};
        sh[st] = &s[st];
        s[st].gs_fx = rand()%9==0;
        g_wk.n[st] = n;
        g_wk.pool[st] = rand()%12==0;
        vka_res *r = g_wk.r[st];
        int rw = 0, count = 0, slots[4096];
        for (int i=0; i<n; ++i) {
            r[i] = (vka_res){.what=rand()%11, .tid=rand()%9-2, .dim=rand()%8,
                              .flags=rand()%20==0 ? rand()%4 : 0};
            if (r[i].what==VKA_R_IMG && (r[i].flags & 3) && r[i].tid>0) rw=1;
            if (!r[i].tid) continue;
            switch (r[i].what) {
                case VKA_R_TBUF: case VKA_R_IMG: case VKA_R_TEX: slots[count++]=i;
            }
        }
        image_walk75 *x = &g_images75[st];
        image_index75(x,r,n,0);
        int writes = draw_writes(sh,&d), hazard = bar_hazard(sh,&d), depth = depth_sampled(sh,&d);
        image_index75(x,r,n,st!=5);
        assert(x->indexed == (st!=5 && n>0 && n<=64));
        if (x->indexed) {
            assert(x->rw_image==rw && x->count==count);
            for (int j=0; j<count; ++j) assert(image_slot75(x,j)==slots[j]);
        } else {
            assert(x->count==n);
            for (int j=0; j<n; ++j) assert(image_slot75(x,j)==j);
        }
        assert(draw_writes(sh,&d)==writes && bar_hazard(sh,&d)==hazard && depth_sampled(sh,&d)==depth);
        sh[st] = NULL;
    }
}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / 'image_walk'
    for flags in (['-O2'], ['-O1', '-no-pie', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all']):
        subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', *flags,
                        '-x', 'c', '-', '-o', binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print('FG-V75: 30000 stage walks passed with optimized and sanitized builds')
