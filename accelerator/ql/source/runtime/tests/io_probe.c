#include "accelerator_io.h"
static acx_handle lease,file;
static uint32_t cursor;
static uint8_t code[32];
static void put(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=v>>(i*8);}
__attribute__((section(".text.entry")))
void entry(const ac_services *api,ac_call *c){
 if(c->event==AC_INIT){lease=file=cursor=0;return;}
 const acx_services *x=acx_services_available(api);uint32_t bytes;
 const acx_storage_v1 *s=x?x->query(ACX_STORAGE,1,&bytes):0;
 const acx_module_push_v1 *p=x?x->query(ACX_MODULE_PUSH,1,&bytes):0;
 api->fill(c->frame,0,64);api->copy(c->frame,"IOP1",4);
 int r=ACX_UNSUPPORTED;uint32_t n=0,token=0;
 if(!s||!p){put(c->frame+4,r);return;}
 switch(c->input[1]){
 case 0:{acx_storage_limits sl={.size=sizeof sl};acx_push_limits pl={.size=sizeof pl};r=s->limits(0,&sl);p->limits(0,&pl);put(c->frame+8,sl.max_transfer);put(c->frame+12,pl.max_code);break;}
 case 1:r=s->claim(0,c->input[2],&lease);put(c->frame+8,lease);break;
 case 2:{acx_storage_entry info={.size=sizeof info};r=s->list(0,lease,"/QL",&cursor,&info);api->copy(c->frame+64,&info,sizeof info);put(c->frame+8,cursor);break;}
 case 3:r=s->open(0,lease,"/QL/SAMPLE.BIN",1,&file);put(c->frame+8,file);break;
 case 4:{uint32_t off=0;for(unsigned i=0;i<4;i++)off|=(uint32_t)c->input[2+i]<<(i*8);r=s->read(0,file,off,c->frame+64,c->input[6],&n);put(c->frame+8,n);break;}
 case 5:r=s->close(0,file);break;
 case 6:r=s->release(0,lease);break;
 case 7:{
  unsigned sp=c->input[2]|(unsigned)c->input[3]<<8;if(!sp)sp=0xc100;
  const uint8_t body[]={0xf3,0x31,0x02,0x40,0x01,0x34,0x12,0xc5,0xed,0x7b,sp,sp>>8,0xc3,sp+2,(sp+2)>>8};
  api->copy(code,body,sizeof body);r=p->submit(0,code,sizeof body,sp,&token);put(c->frame+8,token);
  put(c->frame+12,p->submit(0,code,sizeof body,sp,&n));break;
 }
 case 8:{acx_push_status status={.size=sizeof status};r=p->status(0,&status);api->copy(c->frame+64,&status,sizeof status);break;}
 case 9:api->fill(code,0,sizeof code);r=p->submit(0,code,8,0xc100,&token);break;
 }
 put(c->frame+4,r);
}
