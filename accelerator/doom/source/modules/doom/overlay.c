/* SPDX-License-Identifier: MIT */
#include "display.h"
#include <string.h>
/* Same compact alphabet used by the cartridge fire demos. */
static const uint8_t font[36][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
 {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
 {14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
 {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
 {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
 {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},
 {14,17,17,14,17,17,14},{14,17,17,15,1,1,14}};
int dd_osd_draw(dd_osd *state,uint8_t *p,unsigned mode,unsigned style,unsigned epoch,uint32_t now){
 if(!state||!p||mode>5)return 0;
 if(style>2)style=0;
 unsigned key=mode*3+(mode==0?style:0);
 if(!state->ready||state->key!=key||state->epoch!=epoch){
  state->ready=1;state->key=key;state->epoch=epoch;state->changed=now;
 }
 if((uint32_t)(now-state->changed)>=3000000u)return 0;
 const char *lines[3];
 unsigned sx=1,sy=1;
 if(mode==0){
  lines[0]=style==2?"ECM BRIGHT":style==1?"ECM BLOCK":"ECM SIERRA";
  lines[1]="256X192";lines[2]=style==1?"128X192 SRC":"256X192 SRC";
  if(style==1)sx=2;
 }else if(mode==2||mode==5){
  lines[0]=mode==5?"MODE 9 FAST":"MODE 9";
  lines[1]=mode==5?"256X96 WIN":"512X192";
  lines[2]=mode==5?"128X96 SRC":"256X192 SRC";
  if(mode==5)sx=sy=2;
 }else{
  lines[0]="ECM ULA+";lines[1]="256X192";
  lines[2]=mode==3?"64X192 SRC":mode==4?"128X192 SRC":"256X192 SRC";
  sx=mode==3?4:mode==4?2:1;
 }
 unsigned width=0;
 for(unsigned line=0;line<3;line++){unsigned n=(unsigned)strlen(lines[line]);if(n>width)width=n;}
 width=(width*6+4)*sx;
 for(unsigned y=0;y<28*sy;y++)memset(p+y*256,0,width);
 for(unsigned line=0;line<3;line++)for(unsigned col=0;lines[line][col];col++){
  unsigned ch=(unsigned char)lines[line][col];
  for(unsigned y=0;y<7;y++){
   unsigned bits=ch>='A'&&ch<='Z'?font[ch-'A'][y]:ch>='0'&&ch<='9'?font[26+ch-'0'][y]:ch=='+'?(y==3?14:(y==2||y==4?4:0)):0;
   for(unsigned x=0;x<5;x++)if(bits&(16>>x))for(unsigned yy=0;yy<sy;yy++)
    memset(p+((2+line*8+y)*sy+yy)*256+(2+col*6+x)*sx,255,sx);
  }
 }
 return 1;
}
