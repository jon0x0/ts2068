/* SPDX-License-Identifier: MIT
 * Compile lossless 256x192-to-512x192 pixel writes. Cache six frame colours
 * in BC/DE/HL; repeated pixels need only OUTs. Interrupts preserve registers. */
#include <stdint.h>
#include "display.h"
void dd_mode9_cache(const uint8_t *p,uint8_t cache[6]){
 uint16_t counts[256]={0};for(unsigned i=0;i<256*192;i++)counts[p[i]]++;
 for(unsigned k=0;k<6;k++){
  unsigned at=0;for(unsigned i=1;i<256;i++)if(counts[i]>counts[at])at=i;
  cache[k]=(uint8_t)at;counts[at]=0;
 }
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
