/* SPDX-License-Identifier: MIT */
#include "display.h"
#include <limits.h>
#include <string.h>
static uint8_t average(const uint8_t *p,unsigned n){
 unsigned r=0,g=0,b=0;for(unsigned i=0;i<n;i++){r+=(p[i]>>2)&7;g+=p[i]>>5;b+=p[i]&3;}
 return (uint8_t)((((r+n/2)/n)<<2)|(((g+n/2)/n)<<5)|((b+n/2)/n));
}
int dd_ecm_block64(const dd_display *d,const uint8_t *p,uint8_t *attrs){
 if(!d||!p||!attrs||d->mode!=DD_ECM_ULA)return -1;
 for(unsigned y=0;y<192;y++){
  unsigned at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2);
  for(unsigned cell=0;cell<32;cell++){
   const uint8_t *s=p+y*256+cell*8;unsigned left=average(s,4),right=average(s+4,4);
   unsigned best=UINT_MAX,attr=0;
   for(unsigned bank=0;bank<4;bank++){
    unsigned ink=d->halves[left][bank*2],paper=d->halves[right][bank*2+1];
    unsigned error=d->distance[left][ink]+d->distance[right][paper];
    if(error<best){best=error;attr=bank*64+(ink&7)+(paper&7)*8;}
   }
   attrs[at+cell]=(uint8_t)attr;
  }
 }
 return 0;
}
int dd_ecm_block128(dd_display *d,const uint8_t *p,uint8_t *out){
 if(!d||!p||!out||d->mode>DD_ECM_ULA)return -1;
 if(d->cell_kind!=1){memset(d->cell_valid,0,sizeof d->cell_valid);d->cell_kind=1;}
 unsigned banks=d->mode==DD_ECM?2:4;
 for(unsigned y=0;y<192;y++){
  unsigned at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2);
  for(unsigned cell=0;cell<32;cell++){
   uint8_t s[4];for(unsigned x=0;x<4;x++)s[x]=p[y*256+cell*8+x*2+1];
   uint32_t key;memcpy(&key,s,4);unsigned slot=(key^(key>>11)^(key>>17))&1023;
   if(d->cell_valid[slot]&&d->cell_keys[slot][0]==key){
    unsigned value=d->cell_values[slot];out[at+cell]=(uint8_t)value;out[6144+at+cell]=(uint8_t)(value>>8);continue;
   }
   unsigned a=d->nearest[s[0]],far=0;for(unsigned x=1;x<4;x++)if(d->distance[s[x]][a]>d->distance[s[far]][a])far=x;
   unsigned best=UINT_MAX,attr=0,bits=0;
   unsigned bank_a=d->nearest[s[0]]/16,bank_b=d->nearest[s[far]]/16;
   for(unsigned candidate=0;candidate<2;candidate++){
    unsigned bank=candidate?bank_b:bank_a;if(candidate&&bank==bank_a)continue;
    if(bank>=banks)continue;
    for(unsigned flip=0;flip<2;flip++){
    unsigned ink=d->halves[s[flip?far:0]][bank*2],paper=d->halves[s[flip?0:far]][bank*2+1],error=0,mask=0;
    for(unsigned x=0;x<4;x++){
     unsigned di=d->distance[s[x]][ink],dp=d->distance[s[x]][paper];
     if(di<dp){error+=di;mask|=0xc0>>(x*2);}else error+=dp;
    }
    if(error<best){best=error;attr=bank*64+(ink&7)+(paper&7)*8;bits=mask;}
   }
   }
   out[at+cell]=(uint8_t)bits;out[6144+at+cell]=(uint8_t)attr;
   d->cell_keys[slot][0]=key;d->cell_values[slot]=(uint16_t)(bits|(attr<<8));d->cell_valid[slot]=1;
  }
 }
 return 0;
}
