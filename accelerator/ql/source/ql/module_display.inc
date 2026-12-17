/* Optional module-owned display compiler. Native frame stays immutable until
 * all submitted pages are ACKed; previous pixels update only on COMMIT. */
#include "accelerator_io.h"
#include "../video/push_presenter.h"
static const acx_module_push_v1 *mp_api;
#ifdef QL_STORAGE
static uint8_t mp_previous[12288],mp_code[2048];
#else
static uint8_t mp_previous[12288],mp_code[4096];
#endif
static pp_plane mp_planes[2];
static pp_frame mp_frame;
static pp_cursor mp_cursor;
static uint32_t mp_ticket;
static uint16_t mp_saved_sp;
static uint8_t mp_active,mp_valid,mp_shape,mp_previous_shape,mp_refresh,mp_requested;
static int mp_bind(const ac_services *s){
 const acx_services *x=acx_services_available(s);uint32_t bytes=0;
 mp_api=x?x->query(ACX_MODULE_PUSH,1,&bytes):0;
 return mp_api&&bytes>=sizeof(*mp_api)&&mp_api->base.version==ACX_VERSION&&mp_api->base.size>=sizeof(*mp_api);
}
static void mp_fail(ac_call *c){mp_active=mp_valid=0;response(c,QL_BAD_PACKET,19,0);}
static int mp_acknowledged(void){
 acx_push_status status={.size=sizeof(status)};
 return mp_api->status(mp_api->base.context,&status)==ACX_OK&&!status.state&&status.completed_token==mp_ticket;
}
static void mp_compile(ac_call *c){
 pp_result result;
 if(pp_compile(&mp_frame,&mp_cursor,mp_code,sizeof(mp_code),2048,&result)<0||
    mp_api->submit(mp_api->base.context,mp_code,result.code_bytes,mp_saved_sp,&mp_ticket)!=ACX_OK){mp_fail(c);return;}
 c->palette[63]=mp_cursor.done;
}
static void mp_output(ac_call *c){
 audio_publish(c);
 if(!mp_requested)return;
 if(mp_active){mp_fail(c);return;}
 unsigned attrs=mp_shape==QL_PUSH_ATTRIBUTES,rows=attrs?24:192,stride=32,plane=attrs?768:6144;
 unsigned history=!attrs&&mp_valid&&mp_previous_shape==mp_shape;
 for(unsigned p=0;p<2;p++)mp_planes[p]=(pp_plane){c->frame+p*plane,
  history?mp_previous+p*plane:0,12288-p*plane,history?12288-p*plane:0,
  rows,32,stride,attrs?(p?0x7800:0x5800):(p?0x6000:0x4000),32,PP_LINEAR};
 unsigned force=!history;if(!attrs&&!(++mp_refresh&63u))force=1;
 mp_frame=(pp_frame){mp_planes,2,mp_saved_sp,force};
 if(pp_begin(&mp_frame,&mp_cursor)!=PP_OK){mp_fail(c);return;}
 mp_active=1;mp_compile(c);
}
static void mp_next(ac_call *c){
 if(!mp_active||!mp_acknowledged()||mp_cursor.done){mp_fail(c);return;}
 mp_compile(c);
}
static void mp_commit(ac_call *c){
 if(!mp_active||!mp_acknowledged()||!mp_cursor.done){mp_fail(c);return;}
 if(mp_shape!=QL_PUSH_ATTRIBUTES){api->copy(mp_previous,c->frame,12288);mp_previous_shape=mp_shape;mp_valid=1;}
 mp_active=0;
}
