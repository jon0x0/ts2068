// GPL-3.0. Browser verification uses the exact same decoder and ECM fit as APC.
#include <emscripten.h>
#define VIDEO_GENERIC 1
#include "../../modules/video_h264.cpp"
static uint8_t output[12288],output_palette[64],control[64];
static ac_call call;
extern "C" {
EMSCRIPTEN_KEEPALIVE uint8_t *pv_palette(){return selected_palette;}
EMSCRIPTEN_KEEPALIVE uint8_t *pv_rgb(){return &selected_rgb[0][0];}
EMSCRIPTEN_KEEPALIVE uint8_t *pv_nearest(){return selected_nearest;}
EMSCRIPTEN_KEEPALIVE uint8_t *pv_input(){return packet;}
EMSCRIPTEN_KEEPALIVE uint8_t *pv_frame(){return output;}
EMSCRIPTEN_KEEPALIVE unsigned pv_used(){return used;}
EMSCRIPTEN_KEEPALIVE unsigned pv_capacity(){return sizeof heap;}
EMSCRIPTEN_KEEPALIVE void pv_publish(){control[1]=0;call.input_bytes=64;entry(nullptr,&call);call.input_bytes=4;}
EMSCRIPTEN_KEEPALIVE void pv_begin(){
 call={};call.event=AC_INIT;call.frame=output;call.palette=output_palette;
 call.frame_bytes=sizeof output;call.palette_bytes=64;call.input=control;call.input_bytes=4;
 entry(nullptr,&call);call.event=AC_RUN;
}
EMSCRIPTEN_KEEPALIVE int pv_config(unsigned width,unsigned height,unsigned hdmi){
 memcpy(packet,hdmi?"PVC2":"PVC1",4);packet[4]=width;packet[5]=width>>8;packet[6]=height;packet[7]=height>>8;
 memcpy(packet+8,selected_palette,64);filled=72;control[1]=4;entry(nullptr,&call);return broken?-1:0;
}
EMSCRIPTEN_KEEPALIVE int pv_hdmi_band(unsigned band){
 control[1]=8;control[2]=3;control[3]=0;control[4]=band;control[5]=0;control[6]=0xc0;call.input_bytes=7;entry(nullptr,&call);call.input_bytes=4;return broken?-1:0;
}
EMSCRIPTEN_KEEPALIVE int pv_decode(unsigned n){
 if(!n||n>sizeof packet)return -2;
 filled=n;control[1]=3;entry(nullptr,&call);return broken?-1:int(serial);
}
}
