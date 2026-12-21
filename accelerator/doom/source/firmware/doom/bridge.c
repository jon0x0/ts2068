/* SPDX-License-Identifier: MIT
 * Core 1 runs only the cartridge bus. Core 0 renders and publishes immutable
 * packets; the Z80 acknowledges each one before its bytes can be reused. */
#include "bridge.h"
#include "display.h"
#include "../../build/doom/generated/client_addresses.h"
#include <string.h>
#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "hardware/adc.h"
#include "hardware/clocks.h"
#include "hardware/structs/sio.h"
#include "hardware/sync.h"
#include "pico/scanvideo.h"
#include "doom/doomstat.h"
#include "d_loop.h"
#ifndef PICOCART_OVERCLOCK_KHZ
#define PICOCART_OVERCLOCK_KHZ 150000
#endif
#include "../../tools/picocart_clock_profiles.h"
uint8_t doom_dock_low[16384],doom_dock_high[16384];
static uint8_t pixels[256*192];
static dd_display converter;
static uint8_t rgb[768],rgb_std[768];
static unsigned initialized,sequence,palette_mode=255;
static dd_osd setting_osd;
volatile uint32_t doom_client_epoch;
static unsigned history_mode,history_epoch,history_valid[2];
static unsigned solid_valid[2];
static uint8_t solid_color[2][24];
static uint8_t lift7[1024],lift3[1024],source_y[200];
static uint16_t source_x[256];
volatile uint32_t doom_metrics[6];
extern const uint8_t doom_cart_start[],doom_cart_end[];
#define HOST ((volatile uint8_t *)doom_dock_high+0x3100)
#define MD (255u<<16)
#define RD (1u<<26)
#define WR (1u<<27)
#define ROSCS (1u<<24)
#define MREQ (1u<<25)
static void power_alarm(unsigned alarm);
static void __not_in_flash_func(bus_core_stock)(void){
 save_and_disable_interrupts();
 for(;;){
  uint32_t g=sio_hw->gpio_in;
  if(!(g&(ROSCS|MREQ|RD))){
   unsigned a=g&65535;uint8_t d=255;
   if(a<0x4000)d=((volatile uint8_t *)doom_dock_low)[a];
   else if(a>=0x8000&&a<0xc000)d=((volatile uint8_t *)doom_dock_high)[a-0x8000];
   sio_hw->gpio_clr=MD;sio_hw->gpio_set=(uint32_t)d<<16;sio_hw->gpio_oe_set=MD;
   while(!(sio_hw->gpio_in&(RD|ROSCS))){}
   sio_hw->gpio_oe_clr=MD;
  }else if(!(g&(ROSCS|MREQ|WR))){
   unsigned a=g&65535;
   for(volatile unsigned i=0;i<4;i++){}
   uint8_t d=(uint8_t)(sio_hw->gpio_in>>16);
   if(a>=0xb104&&a<=0xb107)((volatile uint8_t *)doom_dock_high)[a-0x8000]=d;
   if(a==0xb10b&&d==0x5a){doom_client_epoch++;__dmb();}
   if(a==0xb10b||(a>=0xb112&&a<=0xb113)||(a>=0xb115&&a<=0xb117))((volatile uint8_t *)doom_dock_high)[a-0x8000]=d;
   while(!(sio_hw->gpio_in&(WR|ROSCS))){}
  }
 }
}
static void __attribute__((noinline,noclone)) __not_in_flash_func(bus_core_clocked)(void){
 save_and_disable_interrupts();
 for(;;){
  uint32_t g=sio_hw->gpio_in;
  if(!(g&(ROSCS|MREQ|RD))){
   g=sio_hw->gpio_in;if(g&(ROSCS|MREQ|RD))continue;
   unsigned a=g&65535;uint8_t d=255;
   if(a<0x4000)d=((volatile uint8_t *)doom_dock_low)[a];
   else if(a>=0x8000&&a<0xc000)d=((volatile uint8_t *)doom_dock_high)[a-0x8000];
   sio_hw->gpio_clr=MD;sio_hw->gpio_set=(uint32_t)d<<16;
   if(sio_hw->gpio_in&(ROSCS|MREQ|RD))continue;
   sio_hw->gpio_oe_set=MD;
   while(!(sio_hw->gpio_in&(ROSCS|MREQ|RD))){}
   sio_hw->gpio_oe_clr=MD;
  }else if(!(g&(ROSCS|MREQ|WR))){
   g=sio_hw->gpio_in;if(g&(ROSCS|MREQ|WR))continue;
   unsigned a=g&65535;uint8_t d;
   do{d=(uint8_t)(g>>16);g=sio_hw->gpio_in;}while(!(g&(ROSCS|MREQ|WR)));
   if(a==0xb10b&&d==0x5a){doom_client_epoch++;__dmb();}
   if((a>=0xb104&&a<=0xb107)||a==0xb10b||(a>=0xb112&&a<=0xb113)||(a>=0xb115&&a<=0xb117))((volatile uint8_t *)doom_dock_high)[a-0x8000]=d;
  }
 }
}
void doom_bus_init(void){
 gpio_init(32);gpio_put(32,1);gpio_set_dir(32,GPIO_OUT);
 picocart_clock_startup();
 for(unsigned p=0;p<32;p++){gpio_init(p);gpio_set_dir(p,GPIO_IN);gpio_disable_pulls(p);if(p>=16&&p<24)gpio_set_slew_rate(p,GPIO_SLEW_RATE_FAST);}
 adc_init();adc_gpio_init(40);adc_select_input(0);
 doom_bus_prepare();multicore_launch_core1(picocart_overclock_running?bus_core_clocked:bus_core_stock);
 hardware_alarm_claim(0);hardware_alarm_set_callback(0,power_alarm);
 hardware_alarm_set_target(0,delayed_by_us(get_absolute_time(),1000));
}
void doom_bus_prepare(void){
 memset(doom_dock_low,0,sizeof doom_dock_low);memset(doom_dock_high,255,sizeof doom_dock_high);
 hard_assert(doom_cart_end-doom_cart_start==16384);
 memcpy(doom_dock_high,doom_cart_start,16384);
 memcpy(doom_dock_high+0x3100,"DMP1",4);for(unsigned i=4;i<16;i++)HOST[i]=0;
 doom_dock_high[0x3113]=0;doom_dock_high[0x3120]=0;memset(doom_dock_high+0x3121,0,11);doom_dock_high[0x3128]=63;
 HOST[20]=HOST[21]=HOST[22]=HOST[23]=0;
 doom_client_epoch=history_mode=history_epoch=history_valid[0]=history_valid[1]=0;
 solid_valid[0]=solid_valid[1]=0;
 for(unsigned c=0;c<256;c++){
  rgb[c*3]=(uint8_t)((((c>>2)&7)*255+3)/7);rgb[c*3+1]=(uint8_t)(((c>>5)*255+3)/7);rgb[c*3+2]=(uint8_t)((c&3)*85);
 }
 /* Lift the brightest component, then scale the others by the same gain.
  * Independent channel gamma washes muted browns into near-neutral grey. */
 memcpy(rgb_std,rgb,768);
 for(unsigned i=0;i<256;i++){
  unsigned r=(i>>2)&7,g=i>>5,b=((i&3)*7+1)/3;
  if(r==g&&b+1>=r&&b<=r+1)rgb_std[i*3+2]=rgb_std[i*3];
 }
 for(unsigned m=0;m<32;m++){
  unsigned v=m*255/31,lift=0;while(lift*lift<v*255)lift++;
  for(unsigned c=0;c<32;c++){
   unsigned value=m?(c*lift+m/2)/m:0;if(value>255)value=255;
   lift7[m*32+c]=(uint8_t)((value*7+127)/255);
   lift3[m*32+c]=(uint8_t)((value*3+127)/255);
  }
 }
 memset(source_y,255,sizeof source_y);
 for(unsigned y=0;y<192;y++)source_y[((2*y+1)*200)/384]=(uint8_t)y;
 for(unsigned x=0;x<256;x++)source_x[x]=(uint16_t)(((2*x+1)*320)/512);
 initialized=1;
}
static void power_alarm(unsigned alarm){
 /* Same dock voltage thresholds as the stock firmware. Debounce turn-on and
  * disconnect the data buffer immediately when TS2068 power disappears. */
 static unsigned good,on;
 doom_input_sample();
 doom_sound_tick(time_us_32());
 unsigned sample=adc_read(); /* 2:1 divider, 3.3 V ADC reference. */
 if(sample<2482){good=on=0;gpio_put(32,1);}
 else if(sample>2730&&!on&&++good>=10){on=1;gpio_put(32,0);}
 hardware_alarm_set_target(alarm,delayed_by_us(get_absolute_time(),1000));
}
void doom_bus_poll(void){
 static uint32_t sampled;
 uint32_t now=time_us_32();if((uint32_t)(now-sampled)>=1000){sampled=now;doom_input_sample();}
 tight_loop_contents();
}
void doom_video_row(unsigned y,const uint16_t *row){
 unsigned dy=source_y[y];if(dy==255)return;
 uint8_t *out=pixels+dy*256;
 for(unsigned x=0;x<256;x++){
  uint16_t c=row[source_x[x]];
  unsigned r=PICO_SCANVIDEO_R8_FROM_PIXEL(c)>>3,g=PICO_SCANVIDEO_G8_FROM_PIXEL(c)>>3,b=PICO_SCANVIDEO_B8_FROM_PIXEL(c)>>3;
  unsigned m=r>g?r:g;if(b>m)m=b;m<<=5;
  out[x]=(uint8_t)((lift7[m+r]<<2)|(lift7[m+g]<<5)|lift3[m+b]);
 }

}
void doom_bus_publish(unsigned mode,unsigned part,unsigned last,unsigned bytes){
 while(HOST[4]||HOST[11]!=0x5a)doom_bus_poll();
 HOST[8]=(uint8_t)mode;HOST[9]=(uint8_t)part;HOST[10]=(uint8_t)last;HOST[13]=(uint8_t)++sequence;
 HOST[14]=(uint8_t)bytes;HOST[15]=(uint8_t)(bytes>>8);
 __dmb();HOST[4]=1;
 /* The final packet is independent of the private render buffers. */
 if(last)return;
 while(HOST[4])doom_bus_poll();
 __dmb();
}
void doom_video_present(void){
 if(!initialized)return;
 doom_metrics[0]=gametic;doom_metrics[1]=gamestate;
 if(gamestate==GS_LEVEL&&players[0].mo){
  doom_metrics[2]=(uint32_t)players[0].mo->xy.x;doom_metrics[3]=(uint32_t)players[0].mo->xy.y;
  doom_metrics[4]=mobj_angle(players[0].mo);doom_metrics[5]=(uint32_t)players[0].ammo[0];
 }
 while(HOST[4]||HOST[11]!=0x5a)doom_bus_poll();
 __dmb();
 unsigned mode=HOST[5];if(mode>5)mode=0;
 if(HOST[23]==1)dd_osd_draw(&setting_osd,pixels,mode,HOST[19],doom_client_epoch,time_us_32());
 unsigned window=(mode==2||mode==5)&&HOST[21];HOST[20]=(uint8_t)window;
 if(!window||history_mode!=mode||history_epoch!=doom_client_epoch){
  history_valid[0]=history_valid[1]=0;history_mode=window?mode:0;history_epoch=doom_client_epoch;
  solid_valid[0]=solid_valid[1]=0;
 }
 if(mode!=2&&mode!=5){
  unsigned palette=mode==0?(HOST[19]==2?4:DD_ECM):mode==3?3:DD_ECM_ULA;
  if(palette_mode!=palette){
   if(palette==3)dd_palette_block64(&converter,rgb);
   else if(mode==0)dd_palette_ecm_sierra(&converter,rgb_std,HOST[19]==2);
   else dd_palette(&converter,rgb,palette);
   palette_mode=palette;
  }
  unsigned bytes=12288;
  if(mode==0){
   dd_ecm_sierra(&converter,pixels,doom_dock_low,HOST[19]==1);
  }else if(mode==3){dd_ecm_block64(&converter,pixels,doom_dock_low);bytes=6144;}
  else if(mode==4)dd_ecm_block128(&converter,pixels,doom_dock_low);
  else dd_ecm_fast(&converter,pixels,256,192,256,doom_dock_low);
  memcpy(doom_dock_high+0x3000,converter.palette,64);
  HOST[20]=2;
  unsigned parts=bytes/3072;
  for(unsigned part=0;part<parts;part++){
   unsigned compiled=dd_ecm_push(doom_dock_low,part,mode==3,doom_dock_high+0x800,DOOM_PUSH_SAVED_SP,DOOM_PUSH_RETURN);
   doom_bus_publish(mode,part,part==parts-1,compiled);
  }
 }else{
  uint8_t cache[6];if(mode==5)dd_mode9_cache_small(pixels,cache);else dd_mode9_cache(pixels,cache);
  unsigned parts=mode==5?12:24;
  for(unsigned part=0;part<parts;part++){
   unsigned first=mode==5?4:20,bytes;
   if(window&&history_epoch!=doom_client_epoch){history_valid[0]=history_valid[1]=solid_valid[0]=solid_valid[1]=0;history_epoch=doom_client_epoch;}
   if(window&&mode==2&&part>=first){
    unsigned page=HOST[22]&1,bit=1u<<(part-first),width=mode==5?128:256;
    bytes=dd_mode9_push_cached(pixels,part,mode==5,cache,doom_dock_high+0x800,DOOM_PUSH_SAVED_SP,DOOM_PUSH_RETURN,
      doom_dock_low+page*8192+(part-first)*width*8,history_valid[page]&bit);
    history_valid[page]|=bit;
   }else if(window&&(part==0||mode==5)){
    /* The frontend reports the target page while consuming packet zero.
       Always draw it; later packets see the acknowledged page report. */
    bytes=dd_mode9_push(pixels,part,mode==5,cache,doom_dock_high+0x800,DOOM_PUSH_SAVED_SP,DOOM_PUSH_RETURN);
   }else if(window){
    unsigned page=HOST[22]&1,bit=1u<<part;int color=dd_mode9_band_solid(pixels,part,mode==5);
    if(color>=0&&(solid_valid[page]&bit)&&solid_color[page][part]==(unsigned)color)
     bytes=dd_push_end(doom_dock_high+0x800,DOOM_PUSH_SAVED_SP,DOOM_PUSH_RETURN);
    else bytes=dd_mode9_push(pixels,part,mode==5,cache,doom_dock_high+0x800,DOOM_PUSH_SAVED_SP,DOOM_PUSH_RETURN);
    if(color>=0){solid_valid[page]|=bit;solid_color[page][part]=(uint8_t)color;}else solid_valid[page]&=~bit;
   }else bytes=mode==5?dd_mode9_code_small(pixels,part,cache,doom_dock_low):dd_mode9_code(pixels,part,cache,doom_dock_low);
   doom_bus_publish(mode,part,part==parts-1,bytes);
  }
 }
}
