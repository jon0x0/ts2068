/* A native game's memory workload: two packed Williams pages + 64 KiB data.
 * Nothing here reserves guest QL RAM or ROM. Persistent allocations span RUNs. */
#include "accelerator_ext.h"
static acx_handle handles[3];
static unsigned phase;
static acx_result result;
static void put(uint8_t *p,uint32_t value){for(unsigned i=0;i<4;i++)p[i]=value>>(8*i);}
__attribute__((section(".text.entry")))
void entry(const ac_services *s,ac_call *c){
 if(c->abi!=2||c->frame_bytes<80)return;
 const acx_services *ext=acx_services_available(s);if(!ext)return;
 uint32_t size=0;const acx_memory_v1 *mem=ext->query(ACX_MEMORY,1,&size);
 if(!mem||size<sizeof *mem)return;
 const unsigned lengths[3]={38912,38912,65536};
 if(c->event==AC_INIT){
  phase=0;result=ACX_OK;
  for(unsigned i=0;i<3;i++){
   handles[i]=0;acx_result r=mem->allocate(mem->base.context,1,lengths[i],16,&handles[i]);
   if(r){result=r;break;}
   void *pointer=0;r=mem->map(mem->base.context,handles[i],0,lengths[i],&pointer);
   if(r){result=r;break;}
   uint8_t *p=pointer;for(unsigned j=0;j<lengths[i];j++)p[j]=(uint8_t)(j*13u+i*71u);
   r=mem->unmap(mem->base.context,handles[i],pointer);if(r){result=r;break;}
  }
 }else if(c->event==AC_RUN){
  phase++;
  for(unsigned i=0;i<3&&result==ACX_OK;i++){
   uint8_t value=0;acx_ticket ticket=99;
   unsigned at=(phase*997u)%lengths[i];
   acx_result r=mem->read(mem->base.context,handles[i],at,&value,1,&ticket);
   if(r||ticket||value!=(uint8_t)(at*13u+i*71u)){result=r?r:ACX_CONFLICT;break;}
   /* Exercise the persistent direct path as well as checked read copies. */
   void *pointer=0;r=mem->map(mem->base.context,handles[i],0,lengths[i],&pointer);
   if(r){result=r;break;}
   if(((uint8_t *)pointer)[lengths[i]-1]!=(uint8_t)((lengths[i]-1)*13u+i*71u))result=ACX_CONFLICT;
   r=mem->unmap(mem->base.context,handles[i],pointer);if(r)result=r;
  }
 }
 acx_pool_info pool;pool.size=sizeof pool;
 acx_result r=mem->pool(mem->base.context,0,&pool);if(r)result=r;
 for(unsigned i=0;i<c->frame_bytes;i++)c->frame[i]=0;
 c->frame[0]='M';c->frame[1]='P';c->frame[2]='0';c->frame[3]='1';
 put(c->frame+4,(uint32_t)result);put(c->frame+8,pool.total_bytes);
 put(c->frame+12,pool.free_bytes);put(c->frame+16,pool.max_allocation);
 put(c->frame+20,pool.live_allocations);put(c->frame+24,phase);
 for(unsigned i=0;i<3;i++)put(c->frame+28+i*4,handles[i]);
 put(c->frame+40,143360);put(c->frame+44,pool.max_allocations);
 if(c->event==AC_INIT)for(unsigned i=0;i<64;i++)c->palette[i]=0;
}
