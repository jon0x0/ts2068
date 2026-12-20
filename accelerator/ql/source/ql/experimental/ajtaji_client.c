#include "ajtaji_service.h"
static const aj_service *core_api;
int ajtaji_bind(const ac_services *services){
 const acx_services *ext=acx_services_available(services);uint32_t n=0;
 core_api=ext?ext->query(ACX_EXPERIMENTAL_AJTAJI,1,&n):0;
 unsigned minimum=
#ifdef QL_TRACKED_SPANS
 sizeof(*core_api);
#else
 offsetof(aj_service,video_spans);
#endif
 return core_api && n>=minimum && core_api->version==1 && core_api->size>=minimum && core_api->cpu_bytes==sizeof(M68kCpu)
#ifdef QL_TRACKED_SPANS
 && core_api->video_spans && core_api->video_ack && core_api->video_mark
#endif
 ;
}
void m68k_init(M68kCpu*c,void*p,unsigned n){core_api->init(c,p,n);}
void m68k_map_ql(M68kCpu*c,uint8_t*r,uint8_t*m){core_api->map_ql(c,r,m);}
void m68k_reset(M68kCpu*c){core_api->reset(c);}
void m68k_set_irq(M68kCpu*c,int n){core_api->irq(c,n);}
void m68k_step(M68kCpu*c){core_api->step(c);}
unsigned m68k_run_chunk(M68kCpu*c,unsigned n,unsigned b){return core_api->run(c,n,b);}
#ifdef QL_TRACKED_SPANS
int m68k_video_spans(M68kCpu*c,const aj_video_request*q){return core_api->video_spans(c,q);}
int m68k_video_ack(M68kCpu*c,unsigned page){return core_api->video_ack(c,page);}
void m68k_video_mark(M68kCpu*c,unsigned word){core_api->video_mark(c,word);}
#endif
