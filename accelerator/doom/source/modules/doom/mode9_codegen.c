/* SPDX-License-Identifier: MIT
 * Compile exact bounded Z80 screen writes. PUSH packets cache repeated words;
 * the pixel-port fallback caches six frame colours in BC/DE/HL. */
#include <stdint.h>
#include "display.h"
/* A 3 KiB screen band fits even when every word requires LD HL,nn/PUSH HL.
 * BC/DE cache all-zero/all-one words; HL retains the last other word. */
unsigned dd_ecm_push(const uint8_t *p,unsigned part,unsigned attrs,uint8_t *out,
                     unsigned saved_sp,unsigned return_pc){
 if(!p||!out||part>=(attrs?2u:4u))return 0;
 unsigned n=0,previous=65536;
 unsigned sp=(attrs||part>=2?0x6000:0x4000)+(part%2+1)*3072;
 out[n++]=0x01;out[n++]=0;out[n++]=0;
 out[n++]=0x11;out[n++]=255;out[n++]=255;
 out[n++]=0x31;out[n++]=(uint8_t)sp;out[n++]=(uint8_t)(sp>>8);
 p+=part*3072;
 for(unsigned i=3072;i;i-=2){
  unsigned word=p[i-2]|((unsigned)p[i-1]<<8);
  if(!word)out[n++]=0xc5;
  else if(word==65535)out[n++]=0xd5;
  else{
   if(word!=previous){out[n++]=0x21;out[n++]=(uint8_t)word;out[n++]=(uint8_t)(word>>8);previous=word;}
   out[n++]=0xe5;
  }
 }
 out[n++]=0xed;out[n++]=0x7b;out[n++]=(uint8_t)saved_sp;out[n++]=(uint8_t)(saved_sp>>8);
 out[n++]=0xc3;out[n++]=(uint8_t)return_pc;out[n++]=(uint8_t)(return_pc>>8);
 return n;
}
unsigned dd_mode9_push(const uint8_t *p,unsigned part,unsigned small,const uint8_t cache[6],
                      uint8_t *out,unsigned saved_sp,unsigned return_pc){
 if(!p||!cache||!out||part>=(small?12u:24u))return 0;
 unsigned n=0,previous=cache[2];
 for(unsigned k=0;k<3;k++){out[n++]=(uint8_t)(1+k*16);out[n++]=cache[k];out[n++]=cache[k];}
 for(unsigned y=0;y<8;y++){
  unsigned row=(small?48:0)+part*8+y;
  unsigned sp=(row%32)*512+(small?384:512);
  out[n++]=0x31;out[n++]=(uint8_t)sp;out[n++]=(uint8_t)(sp>>8);
  const uint8_t *s=p+(small?((part*8+y)*2+1)*256:(part*8+y)*256);
  for(unsigned x=small?128:256;x--;){
   unsigned v=s[small?x*2+1:x];
   if(v==cache[0])out[n++]=0xc5;
   else if(v==cache[1])out[n++]=0xd5;
   else{
    if(v!=previous){out[n++]=0x21;out[n++]=(uint8_t)v;out[n++]=(uint8_t)v;previous=v;}
    out[n++]=0xe5;
   }
  }
 }
 out[n++]=0xed;out[n++]=0x7b;out[n++]=(uint8_t)saved_sp;out[n++]=(uint8_t)(saved_sp>>8);
 out[n++]=0xc3;out[n++]=(uint8_t)return_pc;out[n++]=(uint8_t)(return_pc>>8);
 return n;
}
/* Exact per-page band history; no hashes, approximation or extra framebuffer. */
unsigned dd_push_end(uint8_t *out,unsigned saved_sp,unsigned return_pc){
 out[0]=0xed;out[1]=0x7b;out[2]=(uint8_t)saved_sp;out[3]=(uint8_t)(saved_sp>>8);
 out[4]=0xc3;out[5]=(uint8_t)return_pc;out[6]=(uint8_t)(return_pc>>8);return 7;
}
int dd_mode9_band_solid(const uint8_t *p,unsigned part,unsigned small){
 if(!p||part>=(small?12u:24u))return -1;
 unsigned width=small?128:256;
 unsigned color=p[(small?(part*16+1):part*8)*256+(small?1:0)];
 for(unsigned y=0;y<8;y++)for(unsigned x=0;x<width;x++)
  if(p[(small?((part*8+y)*2+1):(part*8+y))*256+(small?x*2+1:x)]!=color)return -1;
 return (int)color;
}
unsigned dd_mode9_push_cached(const uint8_t *p,unsigned part,unsigned small,const uint8_t cache[6],
                     uint8_t *out,unsigned saved_sp,unsigned return_pc,uint8_t *history,unsigned valid){
 if(!p||!cache||!out||!history||part>=(small?12u:24u))return 0;
 unsigned same=valid,width=small?128:256;
 for(unsigned y=0;y<8;y++)for(unsigned x=0;x<width;x++){
  unsigned at=y*width+x;
  uint8_t v=p[(small?((part*8+y)*2+1):(part*8+y))*256+(small?x*2+1:x)];
  if(history[at]!=v)same=0;
  history[at]=v;
 }
 if(!same)return dd_mode9_push(p,part,small,cache,out,saved_sp,return_pc);
 return dd_push_end(out,saved_sp,return_pc);
}
static void select_cache(uint16_t counts[256],uint8_t cache[6]){
 for(unsigned k=0;k<6;k++){
  unsigned at=0;for(unsigned i=1;i<256;i++)if(counts[i]>counts[at])at=i;
  cache[k]=(uint8_t)at;counts[at]=0;
 }
}
void dd_mode9_cache(const uint8_t *p,uint8_t cache[6]){
 uint16_t counts[256]={0};for(unsigned i=0;i<256*192;i++)counts[p[i]]++;
 select_cache(counts,cache);
}
void dd_mode9_cache_small(const uint8_t *p,uint8_t cache[6]){
 uint16_t counts[256]={0};
 for(unsigned y=1;y<192;y+=2)for(unsigned x=1;x<256;x+=2)counts[p[y*256+x]]++;
 select_cache(counts,cache);
}
unsigned dd_mode9_code(const uint8_t *p,unsigned part,const uint8_t cache[6],uint8_t *out){
 if(!p||!cache||!out||part>=24)return 0;
 unsigned n=0,previous=256;
 for(unsigned k=0;k<3;k++){out[n++]=(uint8_t)(1+k*16);out[n++]=cache[k*2+1];out[n++]=cache[k*2];}
 p+=part*2048;
 for(unsigned i=0;i<2048;i++){
  unsigned v=p[i];if(v!=previous){
   if(!v)out[n++]=0xaf;
   else{
    unsigned k=0;while(k<6&&cache[k]!=v)k++;
    if(k<6)out[n++]=(uint8_t)(0x78+k);else{out[n++]=0x3e;out[n++]=(uint8_t)v;}
   }
   previous=v;
  }
  out[n++]=0xd3;out[n++]=0xe0;out[n++]=0xd3;out[n++]=0xe0;
 }
 out[n++]=0xc9;return n;
}

/* 128x96 logical image in a centred 256x96 physical Mode 9 window.
 * Row addressing skips the black margins; only one quarter as many writes. */
unsigned dd_mode9_code_small(const uint8_t *p,unsigned part,const uint8_t cache[6],uint8_t *out){
 if(!p||!cache||!out||part>=12)return 0;
 unsigned n=0;for(unsigned k=0;k<3;k++){out[n++]=(uint8_t)(1+k*16);out[n++]=cache[k*2+1];out[n++]=cache[k*2];}
 for(unsigned y=0;y<8;y++){
  unsigned address=(48+part*8+y)*512+128;
  for(unsigned k=0;k<3;k++){out[n++]=0x3e;out[n++]=(uint8_t)(address>>(k*8));out[n++]=0xd3;out[n++]=(uint8_t)(0xe1+k);}
  unsigned previous=256;const uint8_t *row=p+((part*8+y)*2+1)*256;
  for(unsigned x=0;x<128;x++){
   unsigned v=row[x*2+1];if(v!=previous){
    if(!v)out[n++]=0xaf;
    else{unsigned k=0;while(k<6&&cache[k]!=v)k++;if(k<6)out[n++]=(uint8_t)(0x78+k);else{out[n++]=0x3e;out[n++]=(uint8_t)v;}}
    previous=v;
   }
   out[n++]=0xd3;out[n++]=0xe0;out[n++]=0xd3;out[n++]=0xe0;
  }
 }
 out[n++]=0xc9;return n;
}
