"""Compare the V82 production header path against rebuilding a Vulkan write."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
vk = root / "engine/gfx/vk_android"
src = (vk / "vka_perf.c").read_text()
code = r"""
#include <assert.h>
#include <stdatomic.h>
#include <vulkan/vulkan_core.h>
#include "vka_write82.h"
#include "vka_ground81.h"
"""
code += src[src.index("static _Atomic int phase82;"):src.index("static _Atomic int phase81,")]
code += r"""
int main(void) {
    VkWriteDescriptorSet w={0};
    VkDescriptorBufferInfo bi[2];
    VkDescriptorImageInfo ii[2];
    VkBufferView bv[2];
    unsigned hits=0;
    for (unsigned i=0;i<100000;i++) {
        unsigned b=(i/13)%42, e=(i/29)%8, j=i%2;
        VkDescriptorType type=(VkDescriptorType)((i/9)%8);
        if (i%17==0) w.dstSet=44;
        int hit=write82_prepare(&w,b,e,type,i%5!=0);
        if (!(i%5) || !(i%17)) assert(!hit);
        hits+=hit;
        assert(w.sType==VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET && !w.pNext && !w.dstSet);
        assert(w.dstBinding==b && w.dstArrayElement==e && w.descriptorType==type && w.descriptorCount==1);
        if (i%31==0) continue; // failed resolution, no write consumed
        if (type<4) w.pImageInfo=&ii[j];
        else if (type<6) w.pTexelBufferView=&bv[j];
        else w.pBufferInfo=&bi[j];
        assert(w.pImageInfo==(type<4 ? &ii[j] : NULL));
        assert(w.pTexelBufferView==(type>=4 && type<6 ? &bv[j] : NULL));
        assert(w.pBufferInfo==(type>=6 ? &bi[j] : NULL));
    }
    assert(hits>50000 && hits<80000);
    ground81_state s={0};
    int prev=0;
    for(int i=0;i<69;i++) {
        phase82=ground81_step(&s,1);
        prev=vka_write82_begin(prev,100,prev==2?75:0);
    }
    assert(!prev && writes82[0]==3200 && writes82[1]==3200 && reused82==2400);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / "write82"
    for flags in (["-O2"], ["-O1", "-no-pie", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all"]):
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", *flags,
                        "-DVK_USE_64_BIT_PTR_DEFINES=0", "-I", root / "third_party/vulkan-headers/include",
                        "-I", vk, "-x", "c", "-", "-o", binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print("V82: 100000 descriptor writes, pointer changes, interruptions and counters passed")
