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
enum { RING_ROOM=4096 };
#define A8(n) (((size_t)(n) + 7) & ~(size_t)7)
typedef struct {
    VkCommandBuffer cb;
    VkPipelineBindPoint bp;
    uint32_t values101;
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
static VkWriteDescriptorSet received[32];
static void receive(VkCommandBuffer cb,VkPipelineBindPoint bp,VkPipelineLayout l,
                    uint32_t set,uint32_t n,const VkWriteDescriptorSet *w) {
    assert(!cb && bp==VK_PIPELINE_BIND_POINT_GRAPHICS && l==88 && set==3 && n<=32);
    memcpy(received,w,n*sizeof *w);
}
enum { E_vkCmdPushDescriptorSetKHR };
static struct { PFN_vkCmdPushDescriptorSetKHR vkCmdPushDescriptorSetKHR; } R={receive};
static void consume(const r_push *h) {
#define C(T) const T *r = h
    switch (E_vkCmdPushDescriptorSetKHR) {
"""
pos=src.index('    case E_vkCmdPushDescriptorSetKHR:')
code += src[pos:src.index('    case E_vkCmdSetVertexInputEXT:',pos)]
code += r"""
    }
}
static void run(unsigned n, int array, int mode) {
    VkDescriptorImageInfo images[2] = {{.imageView=12}, {.imageView=23}};
    VkDescriptorBufferInfo buffers[2] = {{.offset=56}, {.offset=78}};
    VkBufferView views[2] = {34, 45};
    VkWriteDescriptorSet w[33];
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
    g_enc_single73 = mode & 1;
    g_pack99 = (mode >> 1) & 1;
    VkPipelineBindPoint bp = mode >= 4 ? VK_PIPELINE_BIND_POINT_GRAPHICS : VK_PIPELINE_BIND_POINT_COMPUTE;
    published = 0;
    e_vkCmdPushDescriptorSetKHR(NULL, bp, 88, 3, n, w);
    if (mode==7 && n<=32 && !array) {
        assert(published==1 && !fallback && !rec.w && bytes==n*sizeof(packed99) && bytes<size);
        // Relocate the record and destroy the caller data before consuming it.
        r_push *record=malloc(A8(sizeof rec)+bytes);
        *record=rec;
        uint8_t *base=(uint8_t *)record+A8(sizeof rec);
        memcpy(base,mem,bytes); free(mem);
        memset(w,0,sizeof w); memset(images,0,sizeof images);
        memset(buffers,0,sizeof buffers); memset(views,0,sizeof views);
        g_pack99=0;
        consume(record);
        for (unsigned i=0;i<n;++i) {
            const VkWriteDescriptorSet *d=received+i;
            assert(d->sType==VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET && !d->pNext && d->dstSet==100+i);
            assert(d->dstBinding==i && d->dstArrayElement==i%3 && d->descriptorCount==1);
            assert(d->descriptorType==(VkDescriptorType)((i+n)%11));
            assert(!!d->pImageInfo+!!d->pBufferInfo+!!d->pTexelBufferView==1);
            size_t len;
            const uint8_t *ptr=info_of(d,&len);
            assert(ptr>=base && ptr+len<=base+bytes);
            if(is_img(d->descriptorType)) assert(d->pImageInfo->imageView==12);
            else if(is_texel(d->descriptorType)) assert(*d->pTexelBufferView==34);
            else assert(d->pBufferInfo->offset==56);
        }
        free(record);
        return;
    }
    assert(published==1 && !fallback && bytes==size && rec.n==n && rec.l==88 &&
           rec.set==3 && rec.bp==bp && rec.w==(void *)mem);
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
    for (int mode=0; mode<=7; ++mode)
        for (unsigned n=1; n<=33; ++n)
            for (int array=0; array<=1; ++array) run(n,array,mode);
    published = 0;
    assert(calls99==32 && entries99==528 && saved99 && legacy99);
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
print('FG-V73/V99 encoder: 528 records and two fallback cases passed in both builds')
