"""Exercise the production snapshot allocator with a fake Vulkan driver."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
src = (root/"engine/gfx/vk_android/vka_tex_desc.c").read_text()
code = r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <vulkan/vulkan_core.h>
static struct { VkDevice dev; VkPhysicalDevice pd; VkPhysicalDeviceProperties props; int driver_id; } V;
typedef struct { int dm; } vka_imem;
typedef struct { VkImage img; VkImageView view; vka_imem m; } csa_res;
static int mock_enabled=1, format=1, stage, calls, images, views, memory, color, small;
static VkResult err;
#define VKA_ENV(k,d) mock_enabled
#define VLOG(...) do { if(0) printf(__VA_ARGS__); } while(0)
#define feats(f) (format ? VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT : 0)
#define vka_mem_type(a,b,c) 1u
static VkResult caps(VkPhysicalDevice pd, VkFormat fmt, VkImageType t, VkImageTiling tiling,
                     VkImageUsageFlags usage, VkImageCreateFlags flags, VkImageFormatProperties *p) {
    assert(usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    *p=(VkImageFormatProperties){{4096,4096,1},1,1,small?2:1,UINT64_MAX};
    return stage==1 ? err : VK_SUCCESS;
}
static VkResult create(VkDevice dev,const VkImageCreateInfo *ci,const VkAllocationCallbacks *a,VkImage *out) {
    calls++;
    color=!!(ci->usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    assert(ci->usage==(VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT|
                       (color?VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT:0)));
    *out=(VkImage)1;
    if(stage==2 && color) return err;
    images++; return VK_SUCCESS;
}
static void req(VkDevice d,VkImage im,VkMemoryRequirements *mr) { mr->size=4096; }
static VkResult vka_imem_bind(VkImage im,uint32_t mt,VkMemoryRequirements *mr,vka_imem *m) {
    if(stage==3 && color) return err;
    m->dm=1; memory++; return VK_SUCCESS;
}
static VkResult view(VkDevice d,const VkImageViewCreateInfo *vi,const VkAllocationCallbacks *a,VkImageView *out) {
    assert(!!vi->pNext==color && vi->components.r==VK_COMPONENT_SWIZZLE_G);
    if(color) assert(((const VkImageViewUsageCreateInfo*)vi->pNext)->usage==VK_IMAGE_USAGE_SAMPLED_BIT);
    *out=(VkImageView)1;
    if(stage==4 && color) return err;
    views++; return VK_SUCCESS;
}
static struct {
    PFN_vkGetPhysicalDeviceImageFormatProperties vkGetPhysicalDeviceImageFormatProperties;
    PFN_vkCreateImage vkCreateImage;
    PFN_vkGetImageMemoryRequirements vkGetImageMemoryRequirements;
    PFN_vkCreateImageView vkCreateImageView;
} vk={caps,create,req,view};
static void csa_free(csa_res *n) {
    images-=!!n->img; views-=!!n->view; memory-=n->m.dm; free(n);
}
"""
code += src[src.index("static csa_res *snapshot94"):src.index("// FG-V36. Slots")]
code += r"""
static void run(unsigned slot,unsigned w,int expected,int count) {
    calls=0;
    csa_res *n=snapshot94(slot,w,1125,VK_FORMAT_R8G8B8A8_UNORM,(VkComponentMapping){.r=VK_COMPONENT_SWIZZLE_G});
    assert(calls==count && !!n==(expected>=0));
    if(n) { assert(color==expected); csa_free(n); }
    assert(!images && !views && !memory);
}
int main(void) {
    V.props.vendorID=0x144d; V.driver_id=VK_DRIVER_ID_MESA_RADV;
    run(3,2000,1,1); run(0,2000,1,1); run(6,2000,0,1); run(4,128,0,1); run(5,5000,0,1);
    V.driver_id=0; run(3,2000,0,1); V.driver_id=VK_DRIVER_ID_MESA_RADV;
    V.props.vendorID=0x1002; run(3,2000,0,1); V.props.vendorID=0x144d;
    mock_enabled=0; run(3,2000,0,1); mock_enabled=1;
    format=0; run(3,2000,0,1); format=1;
    small=1; run(3,2000,0,1); small=0;
    for(stage=1;stage<=4;stage++) {
        err=VK_ERROR_FORMAT_NOT_SUPPORTED; run(3,2000,0,stage==1?1:2);
        err=VK_ERROR_OUT_OF_DEVICE_MEMORY; run(3,2000,0,stage==1?1:2);
        err=VK_ERROR_OUT_OF_HOST_MEMORY; run(3,2000,0,stage==1?1:2);
        err=VK_ERROR_DEVICE_LOST; run(3,2000,-1,stage==1?0:1);
    }
}
"""
with tempfile.TemporaryDirectory() as tmp:
    for flags in (["-O2"], ["-O1","-no-pie","-fsanitize=address,undefined","-fno-sanitize-recover=all"]):
        exe = Path(tmp)/"snapshot"
        subprocess.run(["cc","-std=c11","-Wall","-Werror",*flags,"-I",root/"third_party/vulkan-headers/include",
                        "-x","c","-","-o",exe],input=code,text=True,check=True)
        subprocess.run([exe],check=True)
