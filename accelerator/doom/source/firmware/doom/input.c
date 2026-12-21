/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "bridge.h"
#include "doomtype.h"
#include "doomkeys.h"
#include "d_event.h"
#include "doomstat.h"
#include "hardware/sync.h"
int novert;
void I_InputInit(void){}
void I_StartTextInput(int x,int y,int w,int h){(void)x;(void)y;(void)w;(void)h;}
void I_StopTextInput(void){}
void I_BindInputVariables(void){}
static volatile unsigned sampled,pending;
static unsigned old,delivered;
void doom_input_sample(void){
 uint32_t irq=save_and_disable_interrupts();
 unsigned held=doom_dock_high[0x3106]|((unsigned)doom_dock_high[0x3107]<<8)|((unsigned)(doom_dock_high[0x3112]&3)<<15);
 if(doom_dock_high[0x310b]!=0x5a)held=0;
 /* Preserve short fire/use/menu/weapon taps across a slow display transfer.
  * Keep them through any number of polls until G_BuildTiccmd consumes them. */
 pending|=(held&~sampled)&0x7ff0u;sampled=held;
 restore_interrupts(irq);
}
void doom_input_poll(void){
 doom_input_sample();uint32_t irq=save_and_disable_interrupts();
 unsigned held=sampled|pending;delivered|=pending;restore_interrupts(irq);
 /* Keyboard Enter and joystick fire share an action: confirm outside play,
  * attack during play. Translate before comparing with old so a held button
  * crossing the menu boundary releases its previous logical key. */
 if(held&(1u<<6))held|=1u<<4;
 held&=~(1u<<6);
 if((held&(1u<<4))&&(menuactive||gamestate!=GS_LEVEL)){
  held=(held&~(1u<<4))|(1u<<6);
 }
 const unsigned keys[]={KEY_UPARROW,KEY_DOWNARROW,KEY_LEFTARROW,KEY_RIGHTARROW,KEY_RCTRL,' ',KEY_ENTER,KEY_ESCAPE,'1','2','3','4','5','6','7',KEY_RSHIFT,KEY_RALT};
 for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);i++)if((held^old)&(1u<<i)){
  event_t event={0};event.type=(held&(1u<<i))?ev_keydown:ev_keyup;event.data1=(key_type_t)keys[i];event.data2=event.data3=keys[i];D_PostEvent(&event);
 }
 old=held;
}
void doom_input_commit(void){
 uint32_t irq=save_and_disable_interrupts();
 pending&=~delivered;delivered=0;
 restore_interrupts(irq);
}
void I_GetEvent(void){doom_input_poll();}
void I_GetEventTimeout(int timeout){(void)timeout;doom_input_poll();}
