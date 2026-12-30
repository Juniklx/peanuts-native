"""Exercise the production CB3 analyzer on validated vertex modules."""
from pathlib import Path
import subprocess
import tempfile

vk=Path(__file__).resolve().parents[2]/"engine/gfx/vk_android"
code=r"""
#include <stdio.h>
#include <assert.h>
#include "vka_reach97.h"
int main(int argc,char **argv) {
    assert(argc==3);
    uint32_t w[2048]; size_t n=fread(w,4,2048,stdin);
    unsigned reason, limit=reach97_scan(w,n,7,&reason);
    if (limit!=atoi(argv[1]) || reason!=atoi(argv[2])) {
        fprintf(stderr,"got %u/%u expected %s/%s\n",limit,reason,argv[1],argv[2]);
        return 1;
    }
    assert(!reach97_scan(w,n,8,&reason));
    for (size_t j=0;j<n;j++) (void)reach97_scan(w,j,7,&reason);
    w[5]=0; assert(!reach97_scan(w,n,7,&reason));
    w[5]=0xffff0000; assert(!reach97_scan(w,n,7,&reason));
    w[3]=UINT32_MAX; assert(!reach97_scan(w,n,7,&reason));
}
"""
source="""OpCapability Shader
OpMemoryModel Logical GLSL450
OpEntryPoint Vertex %main "main" %input
OpDecorate %input Location 0
OpDecorate %arr ArrayStride 16
OpDecorate %block Block
OpMemberDecorate %block 0 Offset 0
OpDecorate %ubo DescriptorSet 0
OpDecorate %ubo Binding 7
%void = OpTypeVoid
%fn = OpTypeFunction %void
%u = OpTypeInt 32 0
%f = OpTypeFloat 32
%vec = OpTypeVector %f 4
%zero = OpConstant %u 0
%three = OpConstant %u 3
%mask = OpConstant %u 31
%end = OpConstant %u 4095
%count = OpConstant %u 4096
%spec = OpSpecConstant %u 8
%arr = OpTypeArray %vec %count
%block = OpTypeStruct %arr
%p = OpTypePointer Uniform %block
%pv = OpTypePointer Uniform %vec
%pf = OpTypePointer Uniform %f
%pi = OpTypePointer Input %u
%input = OpVariable %pi Input
%ubo = OpVariable %p Uniform
%main = OpFunction %void None %fn
%start = OpLabel
%x = OpLoad %u %input
%y = OpBitwiseAnd %u %x %mask
INDEX
%addr = OpAccessChain %pv %ubo %zero IDX
%value = OpLoad %vec %addr
EXTRA
OpReturn
OpFunctionEnd
"""
def case(index,extra="",expr=""):
    return source.replace("INDEX",expr).replace("IDX",index).replace("EXTRA",extra)

base=case("%three")
cases=[
    (base,256,5),
    (case("%mask"),512,5),
    (case("%end"),0,4),
    (case("%x"),0,2),
    (case("%spec"),0,2),
    (case("%y"),512,5),
    (case("%idx",expr="%idx = OpIAdd %u %y %three"),768,5),
    (case("%idx",expr="%idx = OpIMul %u %y %three"),1536,5),
    (case("%idx",expr="%idx = OpShiftRightLogical %u %x %mask"),256,5),
    (case("%idx",expr="%idx = OpUMod %u %x %mask"),512,5),
    (case("%idx",expr="%idx = OpIAdd %u %x %three"),0,2),
    (case("%idx",expr="%idx = OpUMod %u %x %spec"),0,2),
    (case("%three","%b = OpAccessChain %pv %ubo %zero %x"),0,2),
    (case("%three","%b = OpInBoundsAccessChain %pf %ubo %zero %mask %three\n%v = OpLoad %f %b"),512,5),
    (case("%three","%b = OpAccessChain %pf %ubo %zero %mask %x"),0,2),
    (case("%three","%b = OpCopyObject %pv %addr"),0,3),
    (case("%three","%b = OpCopyObject %p %ubo"),0,3),
    (base.replace("DescriptorSet 0","DescriptorSet 1"),0,1),
    (base.replace("Offset 0","Offset 16"),0,1),
    (base.replace("Stride 16","Stride 32"),0,1),
]
with tempfile.TemporaryDirectory() as tmp:
    exe=Path(tmp)/"reach"
    for flags in (["-O2"],["-O1","-no-pie","-fsanitize=address,undefined","-fno-sanitize-recover=all"]):
        subprocess.run(["cc","-Wall","-Werror","-std=c11",*flags,"-I",vk,"-x","c","-","-o",exe],input=code,text=True,check=True)
        for module,limit,reason in cases:
            subprocess.run(["spirv-as","--target-env","vulkan1.1","-o","in.spv","-"],input=module,text=True,cwd=tmp,check=True)
            subprocess.run(["spirv-val","--target-env","vulkan1.1","in.spv"],cwd=tmp,check=True)
            subprocess.run([exe,str(limit),str(reason)],input=(Path(tmp)/'in.spv').read_bytes(),check=True)
print(f"V97: {len(cases)} CB3 cases passed optimized and sanitized builds")
