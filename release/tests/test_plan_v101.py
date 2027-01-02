"""Exercise V101 records, including wraparound and fallback. Mock driver and wakeups, two real threads."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[2]
s=(root/'engine/gfx/vk_android/vka_enc.c').read_text()
def part(a,b):return s[s.index(a):s.index(b,s.index(a))]
def line(a):return next(x for x in s.splitlines() if a in x)+'\n'
code=r"""
#include <assert.h>
#include <stdio.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sched.h>
#include <vulkan/vulkan_core.h>
enum { RING=16384, RING_ROOM=4096, E_WRAP=0, E_vkCmdPushDescriptorSetKHR, N=100000 };
static uint8_t *g_ring;
static uint64_t g_ph,g_n_calls;
static _Atomic uint64_t head,g_tail;
static uint64_t mono_ns(void){static uint64_t tick;return ++tick;}
static void publish(void){atomic_store_explicit(&head,g_ph,memory_order_release);}
static inline void flush_pub(void);
static void wait_tail(uint64_t want){flush_pub();while(atomic_load_explicit(&g_tail,memory_order_acquire)<want)sched_yield();}
#define DIRECT(...) ((void)0)
#define FALLBACK(...) abort()
"""
code+=line('} hdr;')+line('#define A8(')+part('// V106. Producer only.','// ---------- The records')
code+=part('void vka_enc_sync(void) {','// The replay thread starts recording cb')
code+=line('#define CB_FIELD')+line('} r_push;')+line('static inline uint8_t *cpy')+line('#define BEGIN(')+line('#define END(')
code+=part('static int is_img(', 'static void VKAPI_CALL e_vkCmdSetVertexInputEXT')
code+=r"""
static unsigned received;
static unsigned binding(unsigned i,unsigned k) {
    // Many short-lived layouts at the end force bounded-cache fallback.
    return i>=70000 ? i%60000 : i%47==0 ? k+65536 : k;
}
static void receive(VkCommandBuffer cb,VkPipelineBindPoint bp,VkPipelineLayout l,uint32_t set,uint32_t n,const VkWriteDescriptorSet *w){
    unsigned i=received++;
    assert(!cb && bp==VK_PIPELINE_BIND_POINT_GRAPHICS && l==88+i%5 && set==i%2 && n==1+i%33);
    for(unsigned k=0;k<n;k++){
        assert(w[k].sType==VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET && !w[k].pNext);
        assert(w[k].dstBinding==binding(i,k) && w[k].descriptorCount==1 && w[k].dstArrayElement==k%7);
        assert(w[k].dstSet==(i%83==0 ? 1u:0u));
        assert(!!w[k].pImageInfo+!!w[k].pBufferInfo+!!w[k].pTexelBufferView==1);
        VkDescriptorType t=(VkDescriptorType)((k+i)%11);
        assert(w[k].descriptorType==t);
        if(is_img(t)){
            assert(w[k].pImageInfo->sampler==i+2 && w[k].pImageInfo->imageView==i+3+k);
            assert(w[k].pImageInfo->imageLayout==VK_IMAGE_LAYOUT_GENERAL);
        }else if(is_texel(t))assert(*w[k].pTexelBufferView==i+k+8);
        else {
            assert(w[k].pBufferInfo->buffer==i+1 && w[k].pBufferInfo->offset==k+i);
            assert(w[k].pBufferInfo->range==65536-i%1024);
        }
    }
}
static struct {PFN_vkCmdPushDescriptorSetKHR vkCmdPushDescriptorSetKHR;} R={receive};
static void consume(const hdr *h){
#define C(T) const T *r=(const T *)h
    switch(h->id){
"""
code+=part('    case E_vkCmdPushDescriptorSetKHR:', '    case E_vkCmdSetVertexInputEXT:')
code+=r"""
    default:abort();
    }
}
static void *consumer(void *arg){
    (void)arg;
    uint64_t pos=UINT64_C(1)<<32;
    while(received<N){
        uint64_t limit=atomic_load_explicit(&head,memory_order_acquire);
        while(pos<limit){
            const hdr *h=(void *)(g_ring+pos%RING);
            assert(h->size && h->size<=RING-pos%RING && h->size%8==0);
            if(h->id!=E_WRAP)consume(h);
            pos+=h->size;
            atomic_store_explicit(&g_tail,pos,memory_order_release);
        }
        sched_yield();
    }
    return NULL;
}
int main(int argc,char **argv){
    assert(argc==2);
    int mode=atoi(argv[1]);
    credit106=mode!=0;
    assert(!policy107(1,1) && !policy107(2,1) && !policy107(0,0) && !policy107(-1,0));
    for (unsigned w=0;w<64;++w) {
        unsigned pos=w%16;
        assert(next107(1,w)==(pos>=4 && pos<12 ? 12288u : 4096u));
        assert(next107(2,w)==12288u);
    }
    trial107=policy107(mode==4 ? 1 : mode==5 ? 2 : 0,0);
    // Start with an empty queue. Test tiny batches and a batch larger than
    // the ring (forced publication while the producer waits for space).
    g_batch=mode==2 ? RING*2 : mode==1 ? 0 : 4096;
    pthread_t t; g_ring=calloc(1,RING+RING_ROOM);assert(g_ring);
    g_ph=g_pub=safe106=UINT64_C(1)<<32;
    atomic_store(&head,g_ph);
    atomic_store(&g_tail,g_ph);
    assert(!pthread_create(&t,NULL,consumer,NULL));
    g_enc_single73=1;
    for(unsigned i=0;i<N;i++){
        if (trial107 && i%193==0) {
            flush_pub();
            assert(g_pub==g_ph && g_batch==4096);
            window107=i/193;
        }
        if (mode==3 && i%313==0) {
            vka_enc_sync();
            assert(g_tail==g_ph);
            safe106=g_ph;
        }
        VkWriteDescriptorSet w[33];VkDescriptorBufferInfo b[33];
        VkDescriptorImageInfo im[33];VkBufferView views[33];
        unsigned n=1+i%33;g_pack99=i%4!=0;g_plan101=g_pack99 && i%7!=0;
        for(unsigned k=0;k<n;k++){
            b[k]=(VkDescriptorBufferInfo){i+1,k+i,65536-i%1024};
            im[k]=(VkDescriptorImageInfo){i+2,i+3+k,VK_IMAGE_LAYOUT_GENERAL};
            views[k]=i+k+8;
            w[k]=(VkWriteDescriptorSet){.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,.dstBinding=binding(i,k),
                 .dstSet=i%83==0 ? 1u:0u, .dstArrayElement=k%7,
                 .descriptorType=(VkDescriptorType)((k+i)%11),.descriptorCount=1,
                 .pBufferInfo=&b[k],.pImageInfo=&im[k],.pTexelBufferView=&views[k]};
        }
        uint64_t before=g_pub;
        unsigned threshold=g_batch;
        e_vkCmdPushDescriptorSetKHR(NULL,VK_PIPELINE_BIND_POINT_GRAPHICS,88+i%5,i%2,n,w);
        if (trial107) {
            assert(g_ph-g_pub<g_batch);
            if (g_ph-before>=threshold) assert(g_pub==g_ph || g_pub>before);
        }
        memset(b,0,sizeof b);memset(im,0,sizeof im);memset(views,0,sizeof views);
    }
    vka_enc_sync();assert(!pthread_join(t,NULL));
    assert(g_n_total==N && received==N && g_tail==g_ph);
    if (trial107) {
        assert(pubs107.large && pubs107.small && pubs107.forced);
        assert(pubs107.bytes==g_ph-(UINT64_C(1)<<32));
        printf("V107 mode=%d first/short=%llu large=%llu forced=%llu bytes=%llu\n",
               mode,pubs107.small,pubs107.large,pubs107.forced,pubs107.bytes);
    }
    if (mode) {
        assert(ring106.checks>N && ring106.refresh && ring106.refresh<ring106.checks);
        if (mode==2) assert(ring106.waits);
        if (mode==3) assert(ring106.syncs==321);
    } else assert(!ring106.checks && !ring106.refresh);
    printf("V106 mode=%d checks=%llu refresh=%llu waits=%llu\n",mode,ring106.checks,ring106.refresh,ring106.waits);
    assert(hits101>30000 && made101 && made101<=PLANS101 && full101 && other101);
    printf("V101 received=%u reused=%llu created=%llu collisions=%llu unsupported=%llu wraps=%llu\n",
        received,(unsigned long long)hits101,(unsigned long long)made101,(unsigned long long)full101,
        (unsigned long long)other101,(unsigned long long)((g_ph-(UINT64_C(1)<<32))/RING));
    free(g_ring);
}
"""
with tempfile.TemporaryDirectory() as d:
 for flags in [['-O2'],['-O1','-no-pie','-fsanitize=address,undefined','-fno-sanitize-recover=all']]:
    subprocess.run(['cc','-pthread','-std=c11','-Wall','-Werror',*flags,'-DVK_USE_64_BIT_PTR_DEFINES=0','-I',root/'third_party/vulkan-headers/include','-x','c','-','-o',d+'/test'],input=code,text=True,check=True)
    for mode in ('0','1','2','3','4','5'):
        subprocess.run([d+'/test',mode],timeout=30,check=True)
