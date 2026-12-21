/* SPDX-License-Identifier: MIT */
#include "display.h"
#include <limits.h>
#include <string.h>
/* All 36 unordered bright pairs (including solids), plus 28 distinct normal
 * pairs. Normal endpoints also represent normal solids, for 64 total fits. */
static const uint8_t attributes[64]={64,72,80,88,96,104,112,120,73,81,89,97,105,113,121,82,90,98,106,114,122,91,99,107,115,123,100,108,116,124,109,117,125,118,126,127,8,16,24,32,40,48,56,17,25,33,41,49,57,26,34,42,50,58,35,43,51,59,44,52,60,53,61,62};
static void endpoints(unsigned pair,int a[3],int b[3]){
 unsigned attr=attributes[pair],ink=attr&7,paper=(attr>>3)&7,level=attr&64?31:25;
 a[0]=ink&2?level:0;a[1]=ink&4?level:0;a[2]=ink&1?level:0;
 b[0]=paper&2?level:0;b[1]=paper&4?level:0;b[2]=paper&1?level:0;
}
int dd_palette_ecm_sierra(dd_display *d,const uint8_t rgb[768],unsigned brighter){
 if(dd_palette(d,rgb,DD_ECM))return -1;
 /* Reuse the cell-cache storage for the source RGB lookup. The pair cache
    below uses only slots 256..767, keeping these 256 entries immutable. */
 for(unsigned i=0;i<256;i++){
  unsigned r=rgb[i*3],g=rgb[i*3+1],b=rgb[i*3+2];
  if(brighter){
   unsigned hi=r>g?r:g;if(b>hi)hi=b;
   unsigned lift=0;while(lift*lift<hi*255)lift++;
   lift=(2*lift+hi+1)/3;
   if(hi){r=(r*lift+hi/2)/hi;g=(g*lift+hi/2)/hi;b=(b*lift+hi/2)/hi;}
  }
  r=(r*31+127)/255;g=(g*31+127)/255;b=(b*31+127)/255;
  d->cell_keys[i][0]=r|(g<<8)|(b<<16);
  for(unsigned pair=0;pair<64;pair++){
   int a[3],z[3];endpoints(pair,a,z);
   int v[3]={z[0]-a[0],z[1]-a[1],z[2]-a[2]};
   int length=v[0]*v[0]+v[1]*v[1]+v[2]*v[2];
   int dot=((int)r-a[0])*v[0]+((int)g-a[1])*v[1]+((int)b-a[2])*v[2];
   int t=length?(dot*16+length/2)/length:0;if(t<0)t=0;if(t>16)t=16;
   int dr=(int)r-(a[0]*16+v[0]*t+8)/16;
   int dg=(int)g-(a[1]*16+v[1]*t+8)/16;
   int db=(int)b-(a[2]*16+v[2]*t+8)/16;
   d->distance[i][pair]=(uint16_t)(dr*dr+dg*dg+db*db);
  }
  /* Four leading mixture fits, used with the cell mean and its endpoints. */
  uint64_t used=0;
  for(unsigned k=0;k<4;k++){
   unsigned best=UINT_MAX,at=0;
   for(unsigned pair=0;pair<64;pair++)if(!(used&((uint64_t)1<<pair))&&d->distance[i][pair]<best){best=d->distance[i][pair];at=pair;}
   d->halves[i][k]=(uint8_t)at;used|=(uint64_t)1<<at;
  }
 }
 d->cell_kind=6;return 0;
}
static unsigned sample(const uint8_t *p,unsigned x,unsigned half){
 if(!half)return p[x];
 unsigned a=p[x*2],b=p[x*2+1];
 return (((((a>>2)&7)+((b>>2)&7)+1)/2)<<2)|((((a>>5)+(b>>5)+1)/2)<<5)|(((a&3)+(b&3)+1)/2);
}
int dd_ecm_sierra(dd_display *d,const uint8_t *p,uint8_t *out,unsigned half){
 if(!d||!p||!out||d->mode!=DD_ECM||d->cell_kind<6||d->cell_kind>8)return -1;
 unsigned kind=half?8:7;if(d->cell_kind!=kind){memset(d->cell_valid,0,sizeof d->cell_valid);d->cell_kind=kind;}
 /* One row, Q2 fixed point. A slot is consumed before it is reused for next
    row's down/down-left errors. Padding safely absorbs the left edge. */
 int16_t errors[258][3]={{0}};
 unsigned units=half?4:8;
 for(unsigned y=0;y<192;y++){
  unsigned at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2);
  int carry[3]={0,0,0};errors[0][0]=errors[0][1]=errors[0][2]=0;
  const uint8_t *row=p+y*256;
  for(unsigned cell=0;cell<32;cell++){
   uint8_t s[8]={0};
   for(unsigned x=0;x<units;x++)s[x]=(uint8_t)sample(row,cell*units+x,half);
   uint32_t key0,key1;memcpy(&key0,s,4);memcpy(&key1,s+4,4);
   unsigned slot=256+((key0^(key0>>11)^key1^(key1>>17))&511),pair;
   if(d->cell_valid[slot]&&d->cell_keys[slot][0]==key0&&d->cell_keys[slot][1]==key1)pair=d->cell_values[slot];
   else{
    unsigned r=0,g=0,b=0,far=0,spread=0;
    for(unsigned x=0;x<units;x++){
     r+=(s[x]>>2)&7;g+=s[x]>>5;b+=s[x]&3;
     unsigned first=d->cell_keys[s[0]][0],v=d->cell_keys[s[x]][0];
     int dr=(int)(v&255)-(int)(first&255),dg=(int)((v>>8)&255)-(int)((first>>8)&255),db=(int)(v>>16)-(int)(first>>16);
     unsigned delta=(unsigned)(dr*dr+dg*dg+db*db);if(delta>spread){spread=delta;far=x;}
    }
    unsigned mean=(((r+units/2)/units)<<2)|(((g+units/2)/units)<<5)|((b+units/2)/units);
    unsigned best=UINT_MAX;pair=0;
    for(unsigned k=0;k<8;k++){
     unsigned candidate=k<4?d->halves[mean][k]:d->halves[s[k<6?0:far]][k&1];
     unsigned score=0;for(unsigned x=0;x<units;x++)score+=d->distance[s[x]][candidate];
     if(score<best){best=score;pair=candidate;}
    }
    d->cell_keys[slot][0]=key0;d->cell_keys[slot][1]=key1;d->cell_values[slot]=(uint16_t)pair;d->cell_valid[slot]=1;
   }
   int a[3],z[3];endpoints(pair,a,z);
   int v[3]={z[0]-a[0],z[1]-a[1],z[2]-a[2]};
   int threshold=2*(z[0]*z[0]+z[1]*z[1]+z[2]*z[2]-a[0]*a[0]-a[1]*a[1]-a[2]*a[2]);
   unsigned bits=0;
   for(unsigned x=0;x<units;x++){
    unsigned col=cell*units+x,index=col+1,rgb=d->cell_keys[s[x]][0];int t[3];
    for(unsigned c=0;c<3;c++){
     t[c]=(int)((rgb>>(8*c))&255)*4+errors[index][c]+carry[c];
     if(t[c]<0)t[c]=0;
     if(t[c]>124)t[c]=124;
     errors[index][c]=0;
    }
    unsigned paper=t[0]*v[0]+t[1]*v[1]+t[2]*v[2]>=threshold;
    if(!paper)bits|=half?3u<<(6-2*x):128u>>x;
    for(unsigned c=0;c<3;c++){
     int error=t[c]-4*(paper?z[c]:a[c]);
     carry[c]=error/2;int left=error/4;
     errors[index-1][c]=(int16_t)(errors[index-1][c]+left);
     errors[index][c]=(int16_t)(error-carry[c]-left);
    }
   }
   out[at+cell]=(uint8_t)bits;out[6144+at+cell]=attributes[pair];
  }
 }
 return 0;
}
