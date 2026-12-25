#!/usr/bin/env python3
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[1]/"vk_android"
s="\n".join((root/p).read_text() for p in ["vka_tex.c","vka_tex_int.h","vka_tex_upload.c","vka_tex_desc.c","vka_tex_sync.c"])
assert 'VKA_ENV("DM_VK_UI_ATLAS_2X_V96",0)?2:1' in s
assert 'g_v95[i].scale==scale' in s
assert 'v96_mask2x(work,work+PIX,(uint8_t *)span.ptr,512,1024)' in s
assert '.extent={aw,ah,1}' in s
assert 'VkBufferImageCopy cp={span.off,aw,ah' in s
assert 'v95_bc4_atlas(raw,(uint8_t *)span.ptr)' in s
assert 'm.a==VK_COMPONENT_SWIZZLE_R' in s
src=r'''
#include "vka_mask2x_v96.h"
#include <assert.h>
#include <string.h>
int main(void) {
    uint8_t s[12],t[24],o[48];
    for(unsigned v=0;v<256;v++) {
        memset(s,v,sizeof s);v96_mask2x(s,t,o,4,3);
        for(unsigned i=0;i<48;i++) assert(o[i]==v);
    }
    for(unsigned y=0;y<3;y++)for(unsigned x=0;x<4;x++)s[y*4+x]=x<2?0:255;
    v96_mask2x(s,t,o,4,3);
    const uint8_t expected[8]={0,0,0,52,203,255,255,255};
    for(unsigned y=0;y<6;y++) assert(!memcmp(o+y*8,expected,8));
    for(unsigned a=0;a<256;a+=17)for(unsigned b=0;b<256;b+=17)
    for(unsigned c=0;c<256;c+=17)for(unsigned d=0;d<256;d+=17)
    for(int p=0;p<2;p++){
        unsigned v=v96_cubic(a,b,c,d,p);
        assert(v>=(b<c?b:c)&&v<=(b>c?b:c));
    }
    s[0]=219;v96_mask2x(s,t,o,1,1);
    for(unsigned i=0;i<4;i++)assert(o[i]==219);
    return 0;
}
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td);(p/"t.c").write_text(src)
 subprocess.run(["cc","-std=c11","-Wall","-Wextra","-Werror","-I",str(root),str(p/"t.c"),"-o",str(p/"t")],check=True)
 subprocess.run([str(p/"t")],check=True)
print("V96 mask upscale and integration guards passed")
