/* Streaming JPEG ABI-2 service. Coroutine suspends inside TJpgDec's input
 * callback; each packet returns to the generic runtime, keeping USB/bus alive.
 * No whole compressed-file buffer and no source-sized RGB allocation. */
#include "accelerator_v2.h"
#include "jpeg_image.h"
#include <string.h>
extern const ac_services *ac_runtime;
extern void ji_swap(uint32_t **,uint32_t *);
static ji_image image;
static uint8_t incoming[4092];
static uint32_t stack[1536] __attribute__((aligned(8)));
static uint32_t *caller,*worker;
static unsigned available,position,eof,state,error,mode,br,co,sa;
static uint32_t decode_us,convert_us;
static uint32_t hold_start,job_start;
static uint8_t first[16];
static unsigned cache_line,cache_x;
/* state: 0 idle, 1 needs JPEG bytes, 2 decoded, 3 converted, 4 failed. */
static size_t read_stream(void *unused,uint8_t *out,size_t n){
 (void)unused;size_t done=0;
 while(done<n){
  if(position==available){
   if(eof)break;
   state=1;ji_swap(&worker,caller);
  }
  unsigned take=available-position;if(take>n-done)take=n-done;
  if(out)memcpy(out+done,incoming+position,take);
  position+=take;done+=take;
 }
 return done;
}
static void decode(void){
 error=ji_decode(&image,read_stream,0,mode,br,co,sa);state=error?4:2;
 ji_swap(&worker,caller);
 for(;;){} /* Never resumed after completion. BEGIN builds a fresh stack. */
}
static void resume(void){uint32_t start=ac_runtime->micros();ji_swap(&caller,worker);decode_us+=ac_runtime->micros()-start;}
static void begin(void){
 memset(stack,0,sizeof(stack));worker=stack+1536-26;worker[25]=(uint32_t)decode;
 available=position=eof=error=decode_us=convert_us=0;state=1;resume();
}
static void hdmi_band(ac_call *c,unsigned band,unsigned sp){
 unsigned start=(band%3)*11,rows=band%3==2?10:11;
 uint8_t *p=c->frame;unsigned end=(start+rows)*512;
 *p++=0x31;*p++=end;*p++=end>>8;
 for(int row=(int)rows-1;row>=0;row--){
  const uint8_t *src=image.pixels+((band/3)*32+start+row)*512;
  for(int x=510;x>=0;x-=2){*p++=0x21;*p++=src[x];*p++=src[x+1];*p++=0xe5;}
 }
 *p++=0xed;*p++=0x7b;*p++=sp;*p++=sp>>8;
 *p++=0xc3;*p++=sp+2;*p++=(sp+2)>>8;
 memcpy(first,c->frame,16);
}
/* Dense executable 8K pages for MegaBank. A page can split a scanline;
 * its successor re-establishes the destination SP before continuing.
 * 80-byte header: palette[64], last-page flag, mode, reserved padding.
 * No absolute code addresses except the resident stack/return trampoline. */
static void cache_page(ac_call *c,unsigned reset,unsigned sp){
 unsigned pairs=mode==JI_HDMI?256:16,lines=mode==JI_HDMI?192:384;
 if(reset){cache_line=0;cache_x=pairs-1;}
 uint8_t *p=c->frame,*limit=c->frame+8192-7;
 memset(p,0,8192);memcpy(p,image.palette,64);p[65]=mode;p+=80;
 while(cache_line<lines){
  unsigned prefix=mode==JI_HDMI?16:3;
  if((unsigned)(limit-p)<prefix+4)break;
  unsigned y=mode==JI_HDMI?cache_line:cache_line/2;
  unsigned plane=cache_line&1;
  if(mode==JI_HDMI){
   const uint8_t select[]={0x01,0x3b,0xbf,0x3e,0x52,0xed,0x79,0x06,0xff,0x3e,(uint8_t)(y/32+1),0xed,0x79};
   memcpy(p,select,sizeof(select));p+=sizeof(select);
  }
  unsigned at=mode==JI_HDMI?(y%32)*512:
   0x4000+((y&192)<<5)+((y&7)<<8)+((y&56)<<2)+plane*8192;
  at+=(cache_x+1)*2;*p++=0x31;*p++=at;*p++=at>>8;
  for(;;){
   const uint8_t *src=image.pixels+(mode==JI_HDMI?y*512:y*64+plane*32)+cache_x*2;
   *p++=0x21;*p++=src[0];*p++=src[1];*p++=0xe5;
   if(!cache_x){cache_line++;cache_x=pairs-1;break;}
   cache_x--;
   if((unsigned)(limit-p)<4)goto full;
  }
 }
full:
 c->frame[64]=cache_line==lines;
 *p++=0xed;*p++=0x7b;*p++=sp;*p++=sp>>8;
 *p++=0xc3;*p++=(sp+2);*p++=(sp+2)>>8;
 memcpy(first,c->frame,16);
}
__attribute__((section(".text.entry"))) void entry(const ac_services *services,ac_call *c){
 ac_runtime=services;
 if(c->event==AC_INIT){state=error=0;memset(c->frame,0,c->frame_bytes);return;}
 if(c->input_bytes<4)return;
 unsigned op=c->input[1],n=c->input[2]|((unsigned)c->input[3]<<8);
 if(n>c->input_bytes-4){error=JDR_PAR;state=4;}
 else if(op==1){
  if(n!=4||c->input[4]>2||c->input[5]>100||c->input[6]>100||c->input[7]>100){error=JDR_PAR;state=4;}
  else{mode=c->input[4];br=c->input[5];co=c->input[6];sa=c->input[7];job_start=services->micros();begin();}
 }else if(op==2){
  if(state!=1||n>sizeof(incoming)){error=JDR_PAR;state=4;}
  else{memcpy(incoming,c->input+4,n);available=n;position=0;eof=!n;resume();}
 }else if(op==3){
  if(state!=2){error=JDR_PAR;state=4;}
  else{uint32_t t=services->micros();ji_convert(&image);convert_us=services->micros()-t;state=3;memcpy(c->palette,image.palette,64);}
 }else if(op==4){
  if(state!=3||mode==JI_HDMI){error=JDR_PAR;state=4;}
  else{
   for(unsigned y=0;y<192;y++){
    unsigned at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2);
    memcpy(c->frame+at,image.pixels+y*64,32);memcpy(c->frame+6144+at,image.pixels+y*64+32,32);
   }memcpy(first,c->frame,16);
  }
 }else if(op==8){
  unsigned sp=n==3?(c->input[5]|((unsigned)c->input[6]<<8)):0;
  if(state!=3||mode!=JI_HDMI||n!=3||c->input[4]>=18||sp<0xc000||sp>=0xd800){error=JDR_PAR;state=4;}
  else hdmi_band(c,c->input[4],sp);
 }else if(op==10){
  unsigned sp=n==3?(c->input[5]|((unsigned)c->input[6]<<8)):0;
  if(state!=3||n!=3||c->input[4]>1||sp<0xc000||sp>=0xe000||
     (!c->input[4]&&cache_line>=(mode==JI_HDMI?192u:384u))){error=JDR_PAR;state=4;}
  else cache_page(c,c->input[4],sp);
 }else if(op==7){hold_start=services->micros();}
 else if(op==0&&state==3){memcpy(c->frame,first,16);return;}
 else if(op==6||op==9){}
 else if(op!=5&&op!=0){error=JDR_PAR;state=4;}
 memcpy(c->frame,"JPG1",4);c->frame[4]=error;c->frame[5]=state;c->frame[6]=mode;c->frame[7]=1; /* dense PUSH-cache pages */
 memcpy(c->frame+8,&decode_us,4);memcpy(c->frame+12,&convert_us,4);
 if(op==6||op==9){uint32_t elapsed=(services->micros()-(op==6?hold_start:job_start))/1000;memcpy(c->frame+8,&elapsed,4);}
}
