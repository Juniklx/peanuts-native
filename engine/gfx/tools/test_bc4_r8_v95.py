#!/usr/bin/env python3
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[1]/"vk_android"
s="\n".join((root/p).read_text() for p in ["vka_tex.c","vka_tex_int.h","vka_tex_upload.c","vka_tex_desc.c","vka_tex_sync.c"])
assert 'VKA_ENV("DM_VK_BC4_R8_V95",0)' in s
assert 'v95_bc4_atlas(raw,(uint8_t *)span.ptr)' in s
assert 'm.a==VK_COMPONENT_SWIZZLE_R' in s
assert 'vt==VK_IMAGE_VIEW_TYPE_2D_ARRAY' in s
assert 'memcmp(g_v95[i].source,raw,RAW)' in s
assert 'if(actual) *actual=VK_FORMAT_R8_UNORM' in s
assert 'v95_invalidate(im);' in s
assert 'v95_atlas_match(im,t,vka_up_cur(cb))' in s
assert 'im->mode==ST_FILL && !strict' in s
assert 'DM_VK_UI_ATLAS_SECONDARY_V100' in s
src=r'''
#include "vka_bc4_r8_v95.h"
#include <assert.h>
#include <string.h>
#include <stdlib.h>
static void setidx(uint8_t *b) {
    uint64_t v=0;for(unsigned i=0;i<16;i++) v|=(uint64_t)(i%8)<<(3*i);
    for(unsigned i=0;i<6;i++) b[i+2]=(uint8_t)(v>>(8*i));
}
int main(void) {
    uint8_t b[8]={0,100},o[32];setidx(b);memset(o,0xcc,sizeof o);
    const uint8_t p[8]={0,100,20,40,60,80,0,255};
    v95_bc4_block(b,o,8);
    for(unsigned y=0;y<4;y++)for(unsigned x=0;x<4;x++) {
        assert(o[y*8+x]==p[(y*4+x)%8]);assert(o[y*8+x+4]==0xcc);
    }
    b[0]=210;b[1]=0;const uint8_t q[8]={210,0,180,150,120,90,60,30};
    v95_bc4_block(b,o,8);
    for(unsigned y=0;y<4;y++)for(unsigned x=0;x<4;x++)assert(o[y*8+x]==q[(y*4+x)%8]);
    uint8_t *raw=calloc(1,262144),*dst=malloc(524288);assert(raw&&dst);
    for(size_t i=0;i<262144;i+=8)raw[i]=123;
    v95_bc4_atlas(raw,dst);for(size_t i=0;i<524288;i++)assert(dst[i]==123);
    free(raw);free(dst);return 0;
}
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/"t.c").write_text(src)
 subprocess.run(["cc","-std=c11","-Wall","-Wextra","-Werror","-I",str(root),str(p/"t.c"),"-o",str(p/"t")],check=True)
 subprocess.run([str(p/"t")],check=True)
print("V95 BC4 conventional decoding and guards passed")
