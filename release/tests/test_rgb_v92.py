"""Exercise V92 with real SPIR-V assembly, validation and a mock Vulkan driver."""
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
#include "vka_rgb92.h"
#define DMSH_VK_STAGE_FS 1
#define VKA_ENV(k,d) (!strcmp(k,"DM_VK_RGB_V92") ? mode92 : mode91)
#define VLOG(...) do { if(0) printf(__VA_ARGS__); } while(0)
static int mode91,mode92=1,calls,reject,changes;
static struct { VkDevice dev; } V;
static const uint32_t *orig;
static VkResult mock(VkDevice dev, const VkShaderModuleCreateInfo *ci,
                     const VkAllocationCallbacks *a, VkShaderModule *mod) {
    (void)dev; (void)a;
    ++calls;
    if (ci->pCode!=orig) {
        ++changes;
        assert(calls==1 && (mode92==1 || mode92==3));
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
    assert(argc==5);
    mode92=atoi(argv[4]);
    uint32_t w[4096], backup[4096];
    FILE *f=fopen(argv[1],"rb"); assert(f);
    size_t n=fread(w,4,4096,f); fclose(f); assert(n>5 && n<4096);
    memcpy(backup,w,n*4);
    rgb92_stats stats; size_t used;
    unsigned expected=(unsigned)atoi(argv[3]);
    uint32_t *o=rgb92_patch(w,n,&used,&stats,mode92>=3);
    assert(stats.reason);
    if(expected && !o) fprintf(stderr,"reason=%s op=%u operand=%u reads=%u inserts=%u consumer=%u refs=%u\n",stats.reason,stats.opcode,stats.operand,stats.reads94,stats.inserts94,stats.consumer94,stats.refs);
    if(expected) assert(!strcmp(stats.reason,"eligible"));
    if(stats.opcode==61) assert(!strcmp(stats.reason,"output_read") && stats.operand==3);
    assert(!!o==!!expected && used==n+3*expected);
    f=fopen(argv[2],"wb"); assert(f && fwrite(o?o:w,4,used,f)==used); fclose(f);
    free(o);
    orig=w;
    VkShaderModule mod=VK_NULL_HANDLE;
    VkShaderModuleCreateInfo ci={.sType=VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,.pCode=w,.codeSize=n*4};
    uint64_t key=UINT64_C(0x1b7a33a867bfa797);
    reject=1;
    assert(!create92(&ci,&mod,1,key,"module") && mod && calls==(expected?2:1));
    calls=changes=0; reject=0;
    assert(!create92(&ci,&mod,1,key,"module") && calls==1 && changes==!!expected);
    calls=changes=0;
    assert(!create92(&ci,&mod,0,key,"module"));
    assert(!create92(&ci,&mod,1,UINT64_C(0xbd7ffdd435c6c3bc),"module"));
    assert(!create92(&ci,&mod,1,UINT64_C(0xecb4242efaf4042b),"module"));
    mode92++; assert(!create92(&ci,&mod,1,key,"module"));
    mode92=0; assert(!create92(&ci,&mod,1,key,"module"));
    mode91=2; mode92=1; assert(!create92(&ci,&mod,1,key,"module"));
    assert(!changes && calls==6 && !memcmp(w,backup,n*4));
    mode92=3; for(size_t i=0;i<n;i++) free(rgb92_patch(w,i,&used,&stats,mode92>=3));
    w[5]=0; assert(!rgb92_patch(w,n,&used,&stats,mode92>=3));
    w[5]=0xffff0000u; assert(!rgb92_patch(w,n,&used,&stats,mode92>=3));
}
"""
body = """
OpCapability Shader
%glsl = OpExtInstImport "GLSL.std.450"
OpMemoryModel Logical GLSL450
OpEntryPoint Fragment %main "main" %out %depth
OpExecutionMode %main OriginUpperLeft
OpExecutionMode %main DepthReplacing
OpDecorate %out Location 0
OpDecorate %depth BuiltIn FragDepth
OpDecorate %tex DescriptorSet 0
OpDecorate %tex Binding 1
DECORATION
%void = OpTypeVoid
%ft = OpTypeFunction %void
%float = OpTypeFloat 32
%int = OpTypeInt 32 1
%i0 = OpConstant %int 0
%i3 = OpConstant %int 3
%zero = OpConstant %float 0
%one = OpConstant %float 1
%v2 = OpTypeVector %float 2
%v4 = OpTypeVector %float 4
%img = OpTypeImage %float 2D 0 0 0 1 Unknown
%combined = OpTypeSampledImage %img
%ptr = OpTypePointer UniformConstant %combined
%tex = OpVariable %ptr UniformConstant
%po = OpTypePointer Output %v4
%pf = OpTypePointer Output %float
%out = OpVariable %po Output
%depth = OpVariable %pf Output
%main = OpFunction %void None %ft
%start = OpLabel
%a = OpFMul %float %one %one
%b = OpFAdd %float %a %one
%c = OpExtInst %float %glsl Fma %b %zero %one
%d = OpFSub %float %c %one
%alpha = OpFMul %float %zero %one
EXTRA
%rgba = OpCompositeConstruct %v4 %d %one %zero %alpha
STORE
OpReturn
OpFunctionEnd
"""
tests = [
    (body,3),
    (body.replace("%v4 = OpTypeVector", "%v3 = OpTypeVector %float 3\n%v4 = OpTypeVector")
         .replace("%rgba = OpCompositeConstruct %v4 %d %one %zero %alpha",
                  "%rgb = OpCompositeConstruct %v3 %d %one %zero\n%scaled = OpVectorTimesScalar %v3 %rgb %one\n%rgba = OpCompositeConstruct %v4 %scaled %alpha"),3),
    (body.replace("DECORATION","OpDecorate %d NoContraction"),0),
    (body.replace("DECORATION","OpDecorate %c RelaxedPrecision"),1),
    (body.replace("DECORATION","OpDecorate %out Invariant"),0),
    (body.replace("Location 0","Location 1"),0),
    (body.replace("%zero %alpha","%zero %d"),0),
    (body.replace("EXTRA","OpStore %depth %d"),0),
    (body.replace("EXTRA","OpStore %depth %c"),1),
    (body.replace("EXTRA","%r = OpLoad %v4 %out"),0),
    (body.replace("EXTRA","%s = OpLoad %combined %tex\n%uv = OpCompositeConstruct %v2 %d %one\n%v = OpImageSampleImplicitLod %v4 %s %uv"),0),
    (body.replace("OpFSub","OpFDiv"),0),
    (body.replace("%rgba = OpCompositeConstruct %v4 %d %one %zero %alpha\nSTORE",
                  "%red = OpAccessChain %pf %out %i0\nOpStore %red %d"),3),
    (body.replace("%rgba = OpCompositeConstruct %v4 %d %one %zero %alpha\nSTORE",
                  "%last = OpAccessChain %pf %out %i3\nOpStore %last %d"),0),
]
base = body.split("EXTRA")[0]
tail = "OpReturn\nOpFunctionEnd"
insert = base + """%old = OpLoad %v4 %out
%new = OpCompositeInsert %v4 %d %old 1
OpStore %out %new
""" + tail
cases94 = [
    (insert,3),
    (insert.replace("%old 1","%old 3"),0),
    (insert.replace("OpStore %out %new","OpStore %out %new\nOpStore %depth %d"),0),
    (insert.replace("OpStore %out %new","OpStore %out %new\nOpStore %out %new"),0),
    (insert.replace("%new =", "%x = OpCompositeExtract %float %old 0\n%new ="),0),
    (body.replace("EXTRA","%old = OpLoad %v4 %out\n%x = OpCompositeExtract %float %old 3"),3),
    (body.replace("EXTRA","%old = OpLoad %v4 %out\n%x = OpCompositeExtract %float %old 0"),0),
]
with tempfile.TemporaryDirectory() as tmp:
    exe=Path(tmp)/"test92"
    for flags in (["-O2"],["-O1","-no-pie","-fsanitize=address,undefined","-fno-sanitize-recover=all"]):
        subprocess.run(["cc","-std=c11","-Wall","-Wextra","-Werror",*flags,
                        "-I",root/"third_party/vulkan-headers/include","-I",vk,
                        "-x","c","-","-o",exe],input=code,text=True,check=True)
        for src,count,mode in ([(src,n,m) for src,n in tests for m in (1,3)] +
                               [(src,n if m==3 else 0,m) for src,n in cases94 for m in (1,3)]):
            asm=src.replace("DECORATION","").replace("EXTRA","").replace("STORE","OpStore %out %rgba")
            subprocess.run(["spirv-as","--target-env","vulkan1.1","-o","in.spv","-"],input=asm,text=True,cwd=tmp,check=True)
            subprocess.run(["spirv-val","--target-env","vulkan1.1","in.spv"],cwd=tmp,check=True)
            subprocess.run([exe,"in.spv","out.spv",str(count),str(mode)],cwd=tmp,check=True)
            subprocess.run(["spirv-val","--target-env","vulkan1.1","out.spv"],cwd=tmp,check=True)
            def disassemble(path):
                return subprocess.check_output(["spirv-dis","--raw-id","--no-header",path],cwd=tmp,text=True).splitlines()
            before,after=disassemble("in.spv"),disassemble("out.spv")
            assert len(after)-len(before)==count
            assert [x for x in after if " RelaxedPrecision" not in x]==[x for x in before if " RelaxedPrecision" not in x]
            if not count:
                assert (Path(tmp)/'in.spv').read_bytes()==(Path(tmp)/'out.spv').read_bytes()
print("V92: final RGB, protected alpha/depth/coordinates, precision, fallback and limits passed")
