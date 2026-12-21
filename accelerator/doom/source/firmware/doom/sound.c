/* SPDX-License-Identifier: GPL-2.0-or-later
 * Harmonic AY SFX at 60.1145 Hz. Never initialize upstream I2S pins,
 * which overlap the cartridge data/control bus. */
#include "i_sound.h"
#include "i_picosound.h"
#include "bridge.h"
#include "hardware/sync.h"
#include "pico/time.h"
#include <string.h>
#include "../../build/doom/generated/ay_assets.h"

static const uint8_t *voice;
static volatile unsigned remaining,handle;
static unsigned volume=127,serial;
static uint32_t next_update;
static unsigned find_sound(should_be_const sfxinfo_t *s){
 if(s->link)s=s->link;
 for(unsigned i=0;i<sizeof doom_ay_assets/sizeof doom_ay_assets[0];i++)if(!strcmp(s->name,doom_ay_assets[i].name))return i;
 return (unsigned)-1;
}
static unsigned scale_level(unsigned level,unsigned vol){
 static const uint16_t levels[16]={0,655,947,1380,2012,2985,4228,7035,8293,13434,19163,24440,32282,41637,52794,65535};
 unsigned target=levels[level&15]*vol/127,best=0,error=target;
 for(unsigned i=1;i<16;i++){unsigned e=levels[i]>target?levels[i]-target:target-levels[i];if(e<error){best=i;error=e;}}
 return best;
}
void doom_sound_tick(uint32_t now){
 if((int32_t)(now-next_update)<0)return;
 if((int32_t)(now-next_update)>50000)next_update=now;
 next_update+=16635; /* 60.1145 Hz; Z80 independently consumes at video IRQ. */
 volatile uint8_t *mail=doom_dock_high+0x3120;uint8_t seq=mail[0];
 mail[0]=(uint8_t)(seq+1);__dmb();
 for(unsigned r=0;r<11;r++){
  unsigned value=remaining?voice[r]:0;
  if(r==7)value=remaining?(value&63):63; /* Keep joystick port A as input. */
  if(r>=8)value=scale_level(value,volume);
  mail[1+r]=(uint8_t)value;
 }
 if(remaining){voice+=11;remaining--;}
 __dmb();mail[0]=(uint8_t)(seq+2);
}

isb_int8_t snd_pitchshift;
uint8_t restart_song_state;
void I_InitSound(boolean v){(void)v;}
void I_ShutdownSound(void){}
int I_GetSfxLumpNum(should_be_const sfxinfo_t *s){return (int)find_sound(s);}
void I_UpdateSound(void){}
void I_UpdateSoundParams(int a,int b,int c){(void)c;if((unsigned)a==handle)volume=b<0?0:b>127?127:(unsigned)b;}
int I_StartSound(should_be_const sfxinfo_t *s,int a,int b,int c,int d){
 (void)a;(void)c;(void)d;unsigned i=find_sound(s);if(i==(unsigned)-1)return -1;
 uint32_t irq=save_and_disable_interrupts();
 voice=DOOM_AY_FLASH+doom_ay_assets[i].offset;remaining=doom_ay_assets[i].frames;
 volume=b<0?0:b>127?127:(unsigned)b;handle=++serial;next_update=time_us_32();
 restore_interrupts(irq);return (int)handle;
}
void I_StopSound(int a){uint32_t irq=save_and_disable_interrupts();if((unsigned)a==handle)remaining=0;restore_interrupts(irq);}
boolean I_SoundIsPlaying(int a){return (unsigned)a==handle&&remaining!=0;}
void I_PrecacheSounds(should_be_const sfxinfo_t *s,int n){(void)s;(void)n;}
void I_InitMusic(void){}
void I_ShutdownMusic(void){}
void I_SetMusicVolume(int n){(void)n;}
void I_PauseSong(void){}
void I_ResumeSong(void){}
void *I_RegisterSong(should_be_const void *p,int n){(void)p;(void)n;return 0;}
void I_UnRegisterSong(void *p){(void)p;}
void I_PlaySong(void *p,boolean b){(void)p;(void)b;}
void I_StopSong(void){}
boolean I_MusicIsPlaying(void){return false;}
void I_BindSoundVariables(void){}
void I_SetOPLDriverVer(opl_driver_ver_t v){(void)v;}
void I_PicoSoundSetMusicGenerator(void (*f)(audio_buffer_t *)){(void)f;}
bool I_PicoSoundIsInitialized(void){return false;}
void I_PicoSoundFade(bool in){(void)in;}
bool I_PicoSoundFading(void){return false;}
