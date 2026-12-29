"""Validate V91 with assembled fragment modules and a mock Vulkan driver."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
vk = root / "engine/gfx/vk_android"
shader = (vk / "vka_shader.c").read_text()
code = r"""
#include <assert.h>
#include <stdio.h>
#include <vulkan/vulkan_core.h>
#include "vka_read91.h"
#define DMSH_VK_STAGE_FS 1
#define VKA_ENV(k,d) mode91
#define VLOG(...) do { if(0) printf(__VA_ARGS__); } while(0)
static int mode91=1, calls, reject;
static struct { VkDevice dev; } V;
static const uint32_t *orig;
static VkResult mock(VkDevice dev, const VkShaderModuleCreateInfo *ci,
                     const VkAllocationCallbacks *a, VkShaderModule *mod) {
    (void)dev; (void)a;
    ++calls;
    if (ci->pCode!=orig) {
        assert(calls==1 && mode91==1);
        if(reject) return VK_ERROR_UNKNOWN;
    }
    *mod=(VkShaderModule)1;
    return VK_SUCCESS;
}
static struct { PFN_vkCreateShaderModule vkCreateShaderModule; } vk={mock};
"""
code += shader[shader.index('static VkResult create91('):shader.index('static VkShaderModule spv_module(')]
code += r"""
int main(int argc,char **argv) {
    assert(argc==4);
    uint32_t w[4096], out[4096], backup[4096];
    FILE *f=fopen(argv[1],"rb"); assert(f);
    size_t n=fread(w,4,4096,f); fclose(f); assert(n>5 && n<4096);
    memcpy(backup,w,n*4);
    read91_stats s;
    size_t used;
    unsigned expected=(unsigned)atoi(argv[3]);
    assert(read91_run(w,n,out,&used,&s) && s.replaced==expected);
    assert(!memcmp(w,backup,4*n));
    if(!expected) assert(n==used && !memcmp(w,out,n*4));
    else assert(used<n);
    f=fopen(argv[2],"wb"); assert(f && fwrite(out,4,used,f)==used); fclose(f);
    assert(read91_run(w,n,NULL,&used,&s) && s.replaced==expected);
    orig=w;
    VkShaderModule mod=VK_NULL_HANDLE;
    VkShaderModuleCreateInfo ci={.sType=VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,.pCode=w,.codeSize=n*4};
    uint64_t key=UINT64_C(0x1b7a33a867bfa797);
    assert(read91_target(key)==1 && read91_target(UINT64_C(0xecb4242efaf4042b))==12);
    reject=1;
    assert(!create91(&ci,&mod,1,key,"module") && mod && calls==(expected?2:1));
    calls=0; assert(!create91(&ci,&mod,0,key,"module") && calls==1);
    calls=0; assert(!create91(&ci,&mod,1,key+1,"module") && calls==1);
    for(mode91=0;mode91<=2;mode91+=2) {
        calls=0; assert(!create91(&ci,&mod,1,key,"module") && calls==1);
    }
    assert(!memcmp(w,backup,4*n));
    w[5]=0; assert(!read91_run(w,n,out,&used,&s));
    w[5]=0xffff0000u; assert(!read91_run(w,n,out,&used,&s));
    assert(!read91_run(w,4,NULL,&used,&s));
}
"""
body = """
OpCapability Shader
OpMemoryModel Logical GLSL450
OpEntryPoint Fragment %main "main" %out
OpExecutionMode %main OriginUpperLeft
OpDecorate %out Location 0
OpDecorate %tex DescriptorSet 0
OpDecorate %tex Binding 1
DECORATION
%void = OpTypeVoid
%ft = OpTypeFunction %void
%float = OpTypeFloat 32
%int = OpTypeInt 32 1
%i0 = OpConstant %int 0
%iv2 = OpTypeVector %int 2
%xy = OpConstantComposite %iv2 %i0 %i0
%v2 = OpTypeVector %float 2
%v4 = OpTypeVector %float 4
%zero = OpConstant %float 0
%one = OpConstant %float 1
%uv = OpConstantComposite %v2 %zero %one
%vu = OpConstantComposite %v2 %one %zero
%img = OpTypeImage %float 2D 0 0 0 1 Unknown
%combined = OpTypeSampledImage %img
%ptr = OpTypePointer UniformConstant %combined
%tex = OpVariable %ptr UniformConstant
%po = OpTypePointer Output %v4
%out = OpVariable %po Output
%main = OpFunction %void None %ft
%start = OpLabel
%s = OpLoad %combined %tex
%im = OpImage %img %s
%a = FIRST
MIDDLE
%b = SECOND
%sum = OpFAdd %v4 %a %b
OpStore %out %sum
OpReturn
OpFunctionEnd
"""
implicit = "OpImageSampleImplicitLod %v4 %s %uv"
explicit = "OpImageSampleExplicitLod %v4 %s %uv Lod %zero"
fetch = "OpImageFetch %v4 %im %xy Lod %i0"
cases = [
    (implicit,implicit,"","",1),
    (explicit,explicit,"","",1),
    (fetch,fetch,"","",1),
    (implicit,implicit.replace("%uv","%vu"),"","",0),
    (explicit,explicit.replace("%zero","%one"),"","",0),
    (implicit,explicit,"","",0),
    (implicit,implicit,"OpStore %out %a","",0),
    (implicit,implicit,"OpBranch %next\n%next = OpLabel","",0),
    (implicit,implicit,"","OpDecorate %a RelaxedPrecision",0),
    (implicit,implicit,"","OpDecorate %b RelaxedPrecision",0),
]
with tempfile.TemporaryDirectory() as tmp:
    exe=Path(tmp)/"test91"
    for flags in (["-O2"],["-O1","-no-pie","-fsanitize=address,undefined","-fno-sanitize-recover=all"]):
        subprocess.run(["cc","-std=c11","-Wall","-Wextra","-Werror",*flags,
                        "-I",root/"third_party/vulkan-headers/include","-I",vk,
                        "-x","c","-","-o",exe],input=code,text=True,check=True)
        for first,second,middle,decor,count in cases:
            asm=body.replace("FIRST",first).replace("SECOND",second).replace("MIDDLE",middle).replace("DECORATION",decor)
            subprocess.run(["spirv-as","--target-env","vulkan1.1","-o","in.spv","-"],input=asm,text=True,cwd=tmp,check=True)
            subprocess.run(["spirv-val","--target-env","vulkan1.1","in.spv"],cwd=tmp,check=True)
            subprocess.run([exe,"in.spv","out.spv",str(count)],cwd=tmp,check=True)
            subprocess.run(["spirv-val","--target-env","vulkan1.1","out.spv"],cwd=tmp,check=True)
print("V91: validated original and transformed shaders, overrides and fallback")
