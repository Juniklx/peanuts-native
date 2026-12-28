"""Exercise the actual encoder push wrapper with a bounded in-memory record."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
src = (root / 'engine/gfx/vk_android/vka_enc.c').read_text()
code = r"""
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan_core.h>
#define A8(n) (((size_t)(n) + 7) & ~(size_t)7)
typedef struct {
    VkPipelineBindPoint bp;
    VkPipelineLayout l;
    uint32_t set, n;
    const VkWriteDescriptorSet *w;
} r_push;
static r_push rec;
static int published, fallback;
static uint8_t *mem;
static size_t bytes;
#define DIRECT(...) ((void)cb)
#define FALLBACK(...) do { ++fallback; return; } while (0)
#define BEGIN(T,id,extra) T *r = &rec; bytes = (extra); uint8_t *at = mem = malloc(bytes)
#define END() (++published)
"""
code += next(line for line in src.splitlines() if line.startswith('static inline uint8_t *cpy('))
code += '\n' + src[src.index('static int is_img('):src.index('static void VKAPI_CALL e_vkCmdSetVertexInputEXT')]
code += r"""
static void run(unsigned n, int array, int mode) {
    VkDescriptorImageInfo images[2] = {{.imageView=12}, {.imageView=23}};
    VkDescriptorBufferInfo buffers[2] = {{.offset=56}, {.offset=78}};
    VkBufferView views[2] = {34, 45};
    VkWriteDescriptorSet w[32];
    size_t size = A8(n*sizeof *w);
    for (unsigned i=0; i<n; ++i) {
        w[i] = (VkWriteDescriptorSet){
            .sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet=100+i,
            .dstBinding=i, .dstArrayElement=i%3, .descriptorCount=1+(array && i==n-1),
            .descriptorType=(VkDescriptorType)((i+n)%11),
            .pImageInfo=images, .pBufferInfo=buffers, .pTexelBufferView=views
        };
        size_t len;
        info_of(&w[i], &len);
        size += A8(len);
    }
    g_enc_single73 = mode;
    published = 0;
    e_vkCmdPushDescriptorSetKHR(NULL, VK_PIPELINE_BIND_POINT_COMPUTE, 88, 3, n, w);
    assert(published==1 && !fallback && bytes==size && rec.n==n && rec.l==88 &&
           rec.set==3 && rec.bp==VK_PIPELINE_BIND_POINT_COMPUTE && rec.w==(void *)mem);
    uint8_t *payload = mem+A8(n*sizeof *w);
    for (unsigned i=0; i<n; ++i) {
        const VkWriteDescriptorSet *d = &rec.w[i];
        assert(!d->pNext && d->sType==w[i].sType && d->dstSet==100+i && d->dstBinding==i &&
               d->dstArrayElement==i%3 && d->descriptorCount==w[i].descriptorCount &&
               d->descriptorType==w[i].descriptorType);
        assert(!!d->pImageInfo + !!d->pBufferInfo + !!d->pTexelBufferView == 1);
        size_t len, orig;
        const void *a = info_of(d,&len), *b = info_of(&w[i],&orig);
        assert(a==payload && len==orig && !memcmp(a,b,len));
        payload += A8(len);
    }
    assert(payload==mem+bytes);
    free(mem);
}
int main(void) {
    for (int mode=0; mode<=1; ++mode)
        for (unsigned n=1; n<=32; ++n)
            for (int array=0; array<=1; ++array) run(n,array,mode);
    published = 0;
    VkWriteDescriptorSet w = {.descriptorCount=1, .descriptorType=VK_DESCRIPTOR_TYPE_SAMPLER};
    e_vkCmdPushDescriptorSetKHR(NULL,0,0,0,1,&w);
    VkDescriptorImageInfo img = {0};
    w.pImageInfo=&img; w.pNext=&img;
    e_vkCmdPushDescriptorSetKHR(NULL,0,0,0,1,&w);
    assert(!published && fallback==2);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    binary = Path(tmp) / 'encoder'
    for flags in (['-O2'], ['-O1', '-no-pie', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all']):
        subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', *flags,
                        '-DVK_USE_64_BIT_PTR_DEFINES=0', '-I', root / 'third_party/vulkan-headers/include',
                        '-x', 'c', '-', '-o', binary], input=code, text=True, check=True)
        subprocess.run([binary], check=True)
print('FG-V73 encoder: 128 records and two fallback cases passed in both builds')
