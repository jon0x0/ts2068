// GPL-3.0: integrates TinyH264 (see third_party/TinyH264/LICENSE).
// One complete Annex-B access unit per packet, supplied by the Z80 host.
#ifdef VIDEO_GENERIC
#define VIDEO_WIDTH 256
#define VIDEO_HEIGHT 192
#endif
#ifdef VIDEO_CONFIG
#include "video_config.h"
#endif
#ifndef VIDEO_WIDTH
#define VIDEO_WIDTH 128
#define VIDEO_HEIGHT 96
#endif
#define H264_MAX_WIDTH VIDEO_WIDTH
#define H264_MAX_HEIGHT VIDEO_HEIGHT
#define H264_MAX_REF_FRAMES 1
#define H264_MAX_NAL_SIZE 16384
#include <new>
#include <cstring>
#include <TinyH264Decoder.h>
#ifndef _Static_assert
#define _Static_assert static_assert
#endif
#include "accelerator_v2.h"
#ifdef VIDEO_GENERIC
static uint8_t selected_palette[64],selected_rgb[64][3],selected_nearest[4096];
static unsigned clip_width=128,clip_height=96;
static bool configured;
static bool hdmi_output;
static uint8_t flat_pair[512];
static bool palette_cache_valid,flat_cache_valid;
#elif defined(VIDEO_PALETTE)
#include "video_palette.inc"
#endif
#ifndef VIDEO_GENERIC
static constexpr unsigned clip_width=VIDEO_WIDTH,clip_height=VIDEO_HEIGHT;
#endif

static unsigned used;
#ifdef VIDEO_GENERIC
// Full 256x192 intra-only: one YUV picture + macroblock metadata, no DPB
// copy. Smaller inter streams keep one reference within the same pool.
alignas(16) static unsigned char heap[104448];
#else
alignas(16) static unsigned char heap[VIDEO_WIDTH*VIDEO_HEIGHT*7/2+4096];
#endif
template<class T> struct Arena {
 using value_type=T;
 T* allocate(size_t n) noexcept {
  n=(n*sizeof(T)+15)&~size_t(15);
  if(n>sizeof(heap)-used)return nullptr;
  auto p=reinterpret_cast<T*>(heap+used);used+=n;return p;
 }
 void deallocate(T*,size_t) noexcept {}
};
using Decoder=tinyh264::TinyH264Decoder<Arena<uint8_t>>;
alignas(Decoder) static unsigned char storage[sizeof(Decoder)];
static Decoder *decoder;
static uint8_t packet[16384];
static unsigned filled;
static uint32_t serial;
static bool broken;
static uint8_t black_bits,black_attr;
static uint8_t first_pixels[16];static bool picture_valid;
static uint32_t load_clock_us;static bool clock_started;
static int clamp(int v){return v<0?0:v>255?255:v;}
static void rgb(unsigned,unsigned,int &,int &,int &);
#ifdef VIDEO_GENERIC
// One 11/11/10-row HDMI band as immediate-load/PUSH code. It fits the existing
// 12 KiB raw publication buffer; no firmware opcode or larger arena is needed.
static void hdmi_band(ac_call *c,unsigned band,unsigned sp_addr){
 if(!hdmi_output||!serial||band>=18||sp_addr<0xc000||sp_addr>=0xd800){broken=true;return;}
 unsigned start=(band%3)*11,rows=band%3==2?10:11;
 uint8_t *p=c->frame;unsigned end=(start+rows)*512,last=256;
 *p++=0x31;*p++=end;*p++=end>>8;
 for(int row=int(rows)-1;row>=0;--row){unsigned y=((band/3)*32+start+unsigned(row))*clip_height/192;
  for(int x=255;x>=0;--x){int r,g,b;rgb(unsigned(x),y,r,g,b);
   unsigned col=(selected_nearest[g]<<5)|(selected_nearest[r]<<2)|selected_nearest[256+b];
   if(col!=last){*p++=0x21;*p++=col;*p++=col;last=col;}*p++=0xe5;
  }
 }
 *p++=0xed;*p++=0x7b;*p++=sp_addr;*p++=sp_addr>>8;
 *p++=0xc3;*p++=sp_addr+2;*p++=(sp_addr+2)>>8;
 memcpy(first_pixels,c->frame,16);picture_valid=true;
}
#endif
// Fixed 64 GRB332 entries, grouped into four legal ULA+ banks.
// Each bank spans luminance: 8 paper colours and 8 ink colours.
static void palette(uint8_t *p){
#if defined(VIDEO_PALETTE) || defined(VIDEO_GENERIC)
 memcpy(p,selected_palette,64);return;
#endif
 for(unsigned bank=0;bank<4;bank++)for(unsigned c=0;c<16;c++){
  unsigned k=c&7,r,g,b;
  if(bank==0){r=g=k;b=(k*3+3)/7;}
  else {unsigned lo=bank==1?0:bank==2?0:2,hi=bank==1?7:bank==2?4:6;
   r=(k&2)?hi:lo;g=(k&4)?hi:lo;b=((k&1)?hi:lo)*3/7;}
  p[bank*16+c]=(g<<5)|(r<<2)|b;
 }
}
static void rgb(unsigned x,unsigned y,int &r,int &g,int &b){
 int yy=decoder->getY(x,y)-16,u=decoder->getU(x,y)-128,v=decoder->getV(x,y)-128;
 r=clamp((298*yy+409*v+128)>>8);g=clamp((298*yy-100*u-208*v+128)>>8);b=clamp((298*yy+516*u+128)>>8);
}
static void black_pair(const uint8_t *pal){
 unsigned best=~0u,at=0;for(unsigned k=0;k<64;k++){
  unsigned p=pal[k],r=((p>>2)&7)*255/7,g=(p>>5)*255/7,b=(p&3)*85,e=r*r+g*g+b*b;
  if(e<best){best=e;at=k;}
 }
 black_bits=(at&15)<8?255:0;black_attr=((at/16)<<6)|((at&15)<8?(at&7):((at&7)<<3));
}
#ifdef VIDEO_GENERIC
// Pick legal, low-contrast colour mixtures once. RGB332 has too few neutral
// greys for undithered photographs; a fixed screen-space pattern avoids shimmer.
static void __attribute__((optimize("Os"))) build_flat_pairs(){
 for(unsigned q=0;q<512;q++){
  int target[3]={int(q>>6)*32+16,int((q>>3)&7)*32+16,int(q&7)*32+16};
  unsigned best=~0u,chosen=0;
  for(unsigned bank=0;bank<4;bank++)for(unsigned i=0;i<8;i++)for(unsigned p=0;p<8;p++){
   const auto a=selected_rgb[bank*16+i],b=selected_rgb[bank*16+8+p];int dot=0,den=0;
   for(unsigned t=0;t<3;t++){int d=b[t]-a[t];dot+=(target[t]-a[t])*d;den+=d*d;}
   int n=den?(dot*8+den/2)/den:0;n=n<0?0:n>8?8:n;unsigned e=0;
   for(unsigned t=0;t<3;t++){int d=target[t]*8-a[t]*(8-n)-b[t]*n;e+=d*d;}
   if(n&&n<8)e+=den; // prefer a small colour step over noisy distant pairs
   if(e<best){best=e;chosen=(bank<<6)|(p<<3)|i;}
  }
  flat_pair[q]=chosen;
 }
}
static bool __attribute__((optimize("Os"))) mix_flat(const int *rgb,unsigned q,unsigned pure_error,unsigned y,unsigned &bits,unsigned &attr){
 unsigned candidate=flat_pair[q],bank=candidate>>6;const auto a=selected_rgb[bank*16+(candidate&7)],b=selected_rgb[bank*16+8+((candidate>>3)&7)];
 int dot=0,den=0;for(unsigned t=0;t<3;t++){int d=b[t]-a[t];dot+=(rgb[t]-a[t])*d;den+=d*d;}
 int n=den?(dot*8+den/2)/den:0;if(n<=0||n>=8)return false;
 unsigned e=den;for(unsigned t=0;t<3;t++){int d=rgb[t]*8-a[t]*(8-n)-b[t]*n;e+=d*d;}
 if(e>=pure_error*64)return false;
 static const uint8_t rank[8]={0,4,1,5,6,2,7,3};bits=0;
 for(unsigned x=0;x<8;x++)bits=(bits<<1)|(rank[(y&1)*4+(x&3)]>=n);
 attr=candidate;return true;
}
#endif
static void picture(Decoder&,void *opaque){
 auto c=static_cast<ac_call*>(opaque);
 if(decoder->width()!=clip_width||decoder->height()!=clip_height){broken=true;return;}
#ifdef VIDEO_GENERIC
 if(hdmi_output){serial++;picture_valid=false;return;}
#endif
 memset(c->frame,0,16); // discard the previous control reply before drawing
 // Stable two-cluster fit, followed by a legal pair search across banks.
 for(unsigned y=0;y<clip_height;y++)for(unsigned cell=0;cell<clip_width/8;cell++){
  int px[8][3];for(unsigned x=0;x<8;x+=2){
   int u=decoder->getU(cell*8+x,y)-128,v=decoder->getV(cell*8+x,y)-128;
   int rr=409*v+128,gg=-100*u-208*v+128,bb=516*u+128;
   for(unsigned j=0;j<2;j++){int yy=298*(decoder->getY(cell*8+x+j,y)-16);
    px[x+j][0]=clamp((yy+rr)>>8);px[x+j][1]=clamp((yy+gg)>>8);px[x+j][2]=clamp((yy+bb)>>8);}
  }
  unsigned best=~0u,bits=0,attr=0;
  bool solid=true;for(unsigned x=1;x<8;x++)for(unsigned t=0;t<3;t++)if(px[x][t]!=px[0][t])solid=false;
  if(solid){
   if(!(px[0][0]|px[0][1]|px[0][2])){bits=black_bits;attr=black_attr;}
   else{
    unsigned at=0;
#if defined(VIDEO_PALETTE) || defined(VIDEO_GENERIC)
    unsigned q=((px[0][0]>>5)<<6)|((px[0][1]>>5)<<3)|(px[0][2]>>5);
    for(unsigned g=0;g<8;g++){unsigned candidates=selected_nearest[g*512+q];for(unsigned j=0;j<2;j++){
     unsigned k=g*8+((candidates>>(j*3))&7),e=0;for(unsigned t=0;t<3;t++){int d=px[0][t]-selected_rgb[k][t];e+=d*d;}if(e<best){best=e;at=k;}
    }}
#else
    for(unsigned k=0;k<64;k++){unsigned p=c->palette[k];int col[3]={int((p>>2)&7)*255/7,int(p>>5)*255/7,int(p&3)*85};unsigned e=0;for(unsigned t=0;t<3;t++){int d=px[0][t]-col[t];e+=d*d;}if(e<best){best=e;at=k;}}
#endif
    bits=(at&15)<8?255:0;attr=((at/16)<<6)|((at&15)<8?(at&7):((at&7)<<3));
#ifdef VIDEO_GENERIC
    if(clip_width==256)mix_flat(px[0],q,best,y,bits,attr);
#endif
   }
  }else{
  int lum[8],low=99999,high=0;
  for(unsigned x=0;x<8;x++){lum[x]=px[x][0]+2*px[x][1]+px[x][2];if(lum[x]<low)low=lum[x];if(lum[x]>high)high=lum[x];}
  int center[2][3]={{0}},count[2]={0};
  for(unsigned x=0;x<8;x++){unsigned k=lum[x]>(low+high)/2;count[k]++;for(unsigned j=0;j<3;j++)center[k][j]+=px[x][j];}
  for(unsigned k=0;k<2;k++)for(unsigned j=0;j<3;j++)center[k][j]=count[k]?center[k][j]/count[k]:px[0][j];
  for(unsigned bank=0;bank<4;bank++){
   unsigned pick[2]={0,0};int col[2][3];
#if defined(VIDEO_PALETTE) || defined(VIDEO_GENERIC)
   for(unsigned j=0;j<2;j++){
    unsigned q=((center[j][0]>>5)<<6)|((center[j][1]>>5)<<3)|(center[j][2]>>5);
    unsigned candidates=selected_nearest[(bank*2+j)*512+q];
    unsigned a=candidates&7,b=(candidates>>3)&7,ea=0,eb=0;
    for(unsigned t=0;t<3;t++){
     int da=center[j][t]-selected_rgb[bank*16+j*8+a][t],db=center[j][t]-selected_rgb[bank*16+j*8+b][t];
     ea+=da*da;eb+=db*db;
    }
    pick[j]=eb<ea?b:a;
    for(unsigned t=0;t<3;t++)col[j][t]=selected_rgb[bank*16+j*8+pick[j]][t];
   }
#else
   for(unsigned j=0;j<2;j++){unsigned err=~0u;for(unsigned k=0;k<8;k++){
    unsigned p=c->palette[bank*16+k+j*8];int cc[3]={int((p>>2)&7)*255/7,int(p>>5)*255/7,int(p&3)*85};unsigned e=0;
    for(unsigned t=0;t<3;t++){int d=center[j][t]-cc[t];e+=d*d;}
    if(e<err){err=e;pick[j]=k;for(unsigned t=0;t<3;t++)col[j][t]=cc[t];}
   }}
#endif
   unsigned error=0,mask=0;for(unsigned x=0;x<8;x++){
    unsigned e[2]={0,0};for(unsigned j=0;j<2;j++)for(unsigned t=0;t<3;t++){int d=px[x][t]-col[j][t];e[j]+=d*d;}
    bool i=e[0]<e[1];error+=i?e[0]:e[1];mask=(mask<<1)|i;
   }
   if(error<best){best=error;bits=mask;attr=(bank<<6)|(pick[1]<<3)|pick[0];}
  }
  }
  unsigned repeat=clip_width==256&&clip_height==96?2:1;
  for(unsigned row=0;row<repeat;row++){
   unsigned yy=y*repeat+row+(192-clip_height*repeat)/2,off=((yy&192)<<5)|((yy&7)<<8)|((yy&56)<<2);
   off+=cell+(256-clip_width)/16;c->frame[off]=bits;c->frame[6144+off]=attr;
  }
 }
 serial++;
 memcpy(first_pixels,c->frame,16);picture_valid=true;
}
static void video_run(ac_call *c){
 if(c->event==AC_INIT){used=filled=serial=0;broken=picture_valid=clock_started=false;decoder=new(storage) Decoder();decoder->setMaxRefFrames(1);decoder->setMaxDimension(VIDEO_WIDTH,VIDEO_HEIGHT);
#ifdef VIDEO_GENERIC
 configured=hdmi_output=false;palette_cache_valid=flat_cache_valid=false;clip_width=128;clip_height=96;
#endif
 palette(c->palette);black_pair(c->palette);memset(c->frame,0,12288);return;}
 // input[0] is reserved for runtime keys. op 1 resets, op 2 appends,
 // op 3 decodes an access unit. bytes 2..3 = payload length.
 if(c->input_bytes<4)return;
 unsigned op=c->input[1],n=c->input[2]|(unsigned(c->input[3])<<8);
 if(op==1){decoder->end();used=filled=serial=0;broken=picture_valid=clock_started=false;
#ifdef VIDEO_GENERIC
 configured=false;
#endif
 return;}
 if(op==2){if(n>c->input_bytes-4||n>sizeof(packet)-filled){broken=true;return;}memcpy(packet+filled,c->input+4,n);filled+=n;return;}
#ifdef VIDEO_GENERIC
 if(op==4){
  if(filled!=72||(memcmp(packet,"PVC1",4)&&memcmp(packet,"PVC2",4))){broken=true;filled=0;return;}
  unsigned w=packet[4]|(unsigned(packet[5])<<8),h=packet[6]|(unsigned(packet[7])<<8);
  if(!((w==128&&h==96)||(w==176&&h==144)||(w==256&&(h==96||h==192)))){broken=true;filled=0;return;}
  decoder->end();used=0;decoder->setIntraOnly(w==256&&h==192);decoder->setMaxDimension(w,h);clip_width=w;clip_height=h;
  hdmi_output=packet[3]=='2';
  if(hdmi_output){
   if(w!=256){broken=true;filled=0;return;}
   for(unsigned value=0;value<256;value++){
    unsigned r=0,b=0;while(r<7&&value>=packet[8+r])r++;while(b<3&&value>=packet[15+b])b++;
    selected_nearest[value]=r;selected_nearest[256+value]=b;
   }
   palette_cache_valid=flat_cache_valid=false;
   filled=serial=0;configured=true;broken=picture_valid=clock_started=false;return;
  }
  bool rebuild=!palette_cache_valid||memcmp(selected_palette,packet+8,64);
  memcpy(selected_palette,packet+8,64);
  if(rebuild){
  for(unsigned k=0;k<64;k++){unsigned p=selected_palette[k];selected_rgb[k][0]=((p>>2)&7)*255/7;selected_rgb[k][1]=(p>>5)*255/7;selected_rgb[k][2]=(p&3)*85;}
  for(unsigned g=0;g<8;g++)for(unsigned q=0;q<512;q++){
   int rgb[3]={int((q>>6)&7)*32+16,int((q>>3)&7)*32+16,int(q&7)*32+16};unsigned best=~0u,second=~0u,chosen=0,other=0;
   for(unsigned k=0;k<8;k++){unsigned e=0;for(unsigned t=0;t<3;t++){int d=rgb[t]-selected_rgb[g*8+k][t];e+=d*d;}if(e<best){second=best;other=chosen;best=e;chosen=k;}else if(e<second){second=e;other=k;}}
   selected_nearest[g*512+q]=chosen|(other<<3);
  }
  palette_cache_valid=true;flat_cache_valid=false;black_pair(selected_palette);
  }
  memcpy(c->palette,selected_palette,64);memset(c->frame,0,12288);
  if(clip_width==256&&!flat_cache_valid){build_flat_pairs();flat_cache_valid=true;}
  filled=serial=0;configured=true;broken=picture_valid=clock_started=false;return;
 }
 if(op==3&&!configured){broken=true;return;}
 if(op==8){if(!configured||n!=3||c->input_bytes<7){broken=true;return;}hdmi_band(c,c->input[4],c->input[5]|unsigned(c->input[6])<<8);return;}
#endif
 if(op==3&&!broken){decoder->setCallback(picture,c);unsigned before=serial;decoder->write(packet,filled);filled=0;if(decoder->hasError()||serial!=before+1)broken=true;}
}
extern "C" __attribute__((section(".text.entry"))) void entry(const ac_services *services,ac_call *c){
 video_run(c);
 // Bulk calls return private status in the first sixteen bytes. The normal
 // 64-byte no-op RUN is the publication boundary: restore real pixels before
 // the generic PUSH compiler reads the frame (including full-screen row 0).
 if(c->event==AC_RUN&&c->input_bytes==64&&c->input[1]==0&&picture_valid){memcpy(c->frame,first_pixels,16);return;}
#ifdef VIDEO_GENERIC
 memcpy(c->frame,"VSV1",4);c->frame[5]=configured;c->frame[6]=clip_width;c->frame[7]=clip_height;
#else
 memcpy(c->frame,"VDS1",4);
#endif
 c->frame[4]=broken;
 memcpy(c->frame+8,&serial,4);memcpy(c->frame+12,&used,4);
 if(c->event==AC_RUN&&c->input_bytes>=4&&(c->input[1]==6||c->input[1]==7)&&services&&services->micros){
  uint32_t now=services->micros();if(!clock_started){load_clock_us=now;clock_started=true;}
  uint32_t elapsed=(now-load_clock_us)/(c->input[1]==6?1000000u:1000u);
  c->frame[6]='T';c->frame[7]=c->input[1]==6?'M':'m';memcpy(c->frame+8,&elapsed,4);
 }
}
