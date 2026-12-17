#include "accelerator_v2.h"
#include "accelerator_io.h"
#include "core_sizes.h"
#include "unpack.h"
extern uint8_t core_arena[];
/* Kept before the overlapping packed/arena sections by the bootstrap linker. */
static ac_entry core_entry __attribute__((section(".data")))=0;
static uint32_t word(const uint8_t *p){return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint32_t hash(const uint8_t *p,unsigned n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
static int load_core(const ac_services *s,uint8_t *destination){
 const acx_services *x=acx_services_available(s);uint32_t bytes=0;
 const acx_storage_v1 *t=x?x->query(ACX_STORAGE,1,&bytes):0;
 if(!t||bytes<sizeof(*t)||t->base.size<sizeof(*t)||t->base.version!=ACX_VERSION)return 0;
 void *ctx=t->base.context;acx_handle lease=0,file=0;
 if(t->claim(ctx,ACX_STORAGE_READ,&lease))return 0;
 acx_storage_entry e;e.size=sizeof(e);
 int ok=!t->stat(ctx,lease,"/C64/C64CORE.DAT",&e)&&e.bytes==CORE_PACKED&&!(e.flags&ACX_STORAGE_DIRECTORY);
 if(ok){
  ok=!t->open(ctx,lease,"/C64/C64CORE.DAT",ACX_STORAGE_READ,&file);
  if(ok){
   for(unsigned offset=0;offset<CORE_PACKED;){
    unsigned n=CORE_PACKED-offset;if(n>512)n=512;uint32_t done=0;
    if(t->read(ctx,file,offset,destination+offset,n,&done)||done!=n){ok=0;break;}offset+=n;
   }
   if(t->close(ctx,file))ok=0;
  }
 }
 if(t->release(ctx,lease))ok=0;
 return ok;
}
__attribute__((section(".text.entry")))
void entry(const ac_services *s,ac_call *c){
 if(!s||!c||s->abi!=2||c->abi!=2)return;
 if(c->event==AC_INIT){
   core_entry=0;
   if(c->frame&&c->frame_bytes>=64)for(unsigned i=0;i<64;i++)c->frame[i]=0;
   uint8_t *scratch=core_arena+CORE_MEMORY+40-CORE_PACKED;
   if(!load_core(s,scratch))return;
   uint8_t *planes=scratch-CORE_RAW;
   if(!unpack(scratch,CORE_PACKED,planes,CORE_RAW))return;
   for(unsigned i=0;i<CORE_RAW/2;i++){core_arena[i*2]=planes[i];core_arena[i*2+1]=planes[CORE_RAW/2+i];}
   if(hash(core_arena,CORE_RAW)!=CORE_HASH)return;
   uint8_t *image=core_arena+40;
   if(word(core_arena)!=0x324e424d || word(core_arena+8)>CORE_RAW-40 || word(core_arena+12)!=CORE_MEMORY)return;
   unsigned bytes=word(core_arena+8),count=word(core_arena+20),entry=word(core_arena+16);
   if(!(entry&1)||(entry&~1u)>=bytes||40u+bytes+4u*count!=CORE_RAW)return;
   uint8_t *fixups=image+bytes;
   for(unsigned i=0;i<count;i++){
     unsigned offset=word(fixups+i*4);
     if(offset&3||offset>bytes-4)return;
     uint32_t *p=(uint32_t*)(image+offset);if(*p>=CORE_MEMORY)return;*p+=(uintptr_t)image;
   }
   for(unsigned i=bytes;i<CORE_MEMORY;i++)image[i]=0;
   __asm__ volatile("dsb\n\tisb" ::: "memory");
   core_entry=(ac_entry)(image+entry);
 }
 if(core_entry)core_entry(s,c);
}
