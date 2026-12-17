#include "accelerator_ext.h"
static void put(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=v>>(8*i);}
__attribute__((section(".text.entry")))
void entry(const ac_services *s,ac_call *c){
 if(c->abi!=2||c->frame_bytes<64)return;
 const acx_services *ext=acx_services_available(s);if(!ext)return;
 uint32_t size=0;const acx_system_v1 *sys=ext->query(ACX_SYSTEM,1,&size);
 if(!sys||size<sizeof *sys)return;
 acx_limits limits;limits.size=sizeof limits;
 acx_invocation info;info.size=sizeof info;
 if(sys->limits(sys->base.context,&limits)||sys->invocation(sys->base.context,&info))return;
 for(unsigned i=0;i<c->frame_bytes;i++)c->frame[i]=0;
 c->frame[0]='R';c->frame[1]='S';c->frame[2]='C';c->frame[3]='1';
 put(c->frame+4,limits.max_module_file_bytes);put(c->frame+8,limits.module_arena_bytes);
 put(c->frame+12,limits.legacy_input_bytes);put(c->frame+16,limits.legacy_output_bytes);
 put(c->frame+20,info.invocation_id);put(c->frame+24,info.session_id);
 put(c->frame+28,(uint32_t)(info.deadline_us-info.host_now_us));
 put(c->frame+32,ext->query(ACX_VIDEO,1,&size)==0);
 put(c->frame+36,s->size);put(c->frame+40,limits.max_jobs);
 if(c->event==AC_INIT)for(unsigned i=0;i<64;i++)c->palette[i]=0;
}
