/* SPDX-License-Identifier: MIT */
#include "display.h"
#include <limits.h>
#include <string.h>
static unsigned difference(const uint8_t *a,const uint8_t *b){
 int r=(a[0]>>3)-(b[0]>>3),g=(a[1]>>3)-(b[1]>>3),v=(a[2]>>3)-(b[2]>>3);
 return (unsigned)(r*r+g*g+v*v);
}
static uint8_t packed(const uint8_t *p){
 return (uint8_t)((((unsigned)p[1]*7+127)/255<<5)|(((unsigned)p[0]*7+127)/255<<2)|((unsigned)p[2]*3+127)/255);
}
static void unpack(unsigned c,uint8_t *p){
 unsigned b=c&3;p[0]=(uint8_t)(((c>>2)&7)*255/7);p[1]=(uint8_t)((c>>5)*255/7);
 p[2]=(uint8_t)(((b<<1)|(b?1:0))*255/7);
}
static void cache_colors(dd_display *d,const uint8_t rgb[768],const uint8_t colors[64][3]){
 memset(d->cell_valid,0,sizeof d->cell_valid);
 d->cell_kind=0;
 for(unsigned i=0;i<256;i++)for(unsigned j=0;j<64;j++)d->distance[i][j]=(uint16_t)difference(rgb+i*3,colors[j]);
 unsigned count=d->mode==DD_ECM?32:64;
 for(unsigned i=0;i<256;i++){
  unsigned best=0;for(unsigned j=1;j<count;j++)if(d->distance[i][j]<d->distance[i][best])best=j;
  d->nearest[i]=(uint8_t)best;
  for(unsigned half=0;half<count/8;half++){
   unsigned base=half*8,at=base;for(unsigned j=base+1;j<base+8;j++)if(d->distance[i][j]<d->distance[i][at])at=j;
   d->halves[i][half]=(uint8_t)at;
  }
 }
}
int dd_palette(dd_display *d,const uint8_t rgb[768],unsigned mode){
 if(!d||!rgb||mode>DD_MODE9)return -1;
 d->mode=mode;
 for(unsigned i=0;i<256;i++)d->direct[i]=packed(rgb+i*3);
 uint8_t colors[64][3];
 if(mode!=DD_ECM){
  /* Farthest-point selection over the current DOOM palette, quantized to the
   * ULA+ DAC. Deterministic; interleave lightness ranks among the four banks. */
  uint8_t selected[64];unsigned nearest[256];
  for(unsigned i=0;i<256;i++)nearest[i]=UINT_MAX;
  for(unsigned k=0;k<64;k++){
   unsigned at=0;for(unsigned i=1;i<256;i++)if(nearest[i]>nearest[at])at=i;
   if(k&&nearest[at]==0){for(unsigned j=k;j<64;j++)selected[j]=selected[j%k];break;}
   selected[k]=d->direct[at];uint8_t c[3];unpack(selected[k],c);
   for(unsigned i=0;i<256;i++){
    uint8_t q[3];unpack(d->direct[i],q);unsigned error=difference(q,c);
    if(error<nearest[i])nearest[i]=error;
   }
  }
  for(unsigned i=1;i<64;i++)for(unsigned j=i;j;j--){
   uint8_t a[3],b[3];unpack(selected[j-1],a);unpack(selected[j],b);
   if(3*a[0]+6*a[1]+a[2]<=3*b[0]+6*b[1]+b[2])break;
   uint8_t t=selected[j-1];selected[j-1]=selected[j];selected[j]=t;
  }
  /* Spread every bank across lightness, and alternate ranks between ink and
   * paper. Putting all dark colours in ink and all light colours in paper
   * prevents legal pairs of nearby shades, destroying dark wall textures. */
  for(unsigned i=0;i<64;i++){
   unsigned rank=i/4,at=(i%4)*16+(rank/2)+(rank&1)*8;
   d->palette[at]=selected[i];unpack(selected[i],colors[at]);
  }
 }else{
  for(unsigned i=0;i<64;i++){
   unsigned level=(i&16)?255:205,c=i&7;
   colors[i][0]=(uint8_t)((c&2)?level:0);colors[i][1]=(uint8_t)((c&4)?level:0);colors[i][2]=(uint8_t)((c&1)?level:0);
   d->palette[i]=packed(colors[i]);
  }
 }
 cache_colors(d,rgb,colors);
 return 0;
}
int dd_palette_block64(dd_display *d,const uint8_t rgb[768]){
 if(dd_palette(d,rgb,DD_ECM_ULA))return -1;
 uint8_t colors[64][3];
 /* Duplicate eight colours within each bank. A fixed F0 bitmap can then
  * display the same colour on both halves, without stripes on flat surfaces.
  * This attribute-only mode has 32 global colours, not arbitrary 64-colour pairs. */
 for(unsigned bank=0;bank<4;bank++)for(unsigned c=0;c<8;c++){
  uint8_t v=d->palette[bank*16+c+((c&1)?8:0)];
  d->palette[bank*16+c]=d->palette[bank*16+8+c]=v;
 }
 /* Reserve a neutral bank and a grey/primary bank. Selecting only every
  * other colour from the full palette discarded common DOOM greys. */
 static const uint8_t anchors[2][8]={{0x00,0x25,0x49,0x6d,0x92,0xb6,0xdb,0xff},
                                  {0x49,0x6d,0x1c,0x03,0xfc,0x4c,0x00,0xff}};
 for(unsigned bank=0;bank<2;bank++)for(unsigned c=0;c<8;c++)d->palette[bank*16+c]=d->palette[bank*16+8+c]=anchors[bank][c];
 for(unsigned i=0;i<64;i++)unpack(d->palette[i],colors[i]);
 cache_colors(d,rgb,colors);return 0;
}
static int valid(const uint8_t *p,unsigned w,unsigned h,unsigned stride){
 /* Bound multiplications and the largest row offset on 32-bit native builds. */
 return p&&w&&h&&w<=65535&&h<=65535&&stride>=w&&stride<=UINT_MAX/h;
}
int dd_ecm(const dd_display *d,const uint8_t *p,unsigned w,unsigned h,unsigned stride,uint8_t *out){
 if(!d||!out||d->mode>DD_ECM_ULA||!valid(p,w,h,stride))return -1;
 for(unsigned y=0;y<192;y++){
  const uint8_t *row=p+(((2*y+1)*h)/384)*stride;
  unsigned at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2);
  for(unsigned cell=0;cell<32;cell++){
   uint8_t samples[8];for(unsigned x=0;x<8;x++)samples[x]=row[((2*(cell*8+x)+1)*w)/512];
   unsigned best=UINT_MAX,attribute=0,bits=0;
   for(unsigned a=0;a<(d->mode==DD_ECM?128u:256u);a++){
    unsigned bank=(a>>6)*16,ink=bank+(a&7),paper=bank+8+((a>>3)&7),error=0,mask=0;
    for(unsigned x=0;x<8;x++){
     unsigned di=d->distance[samples[x]][ink],dp=d->distance[samples[x]][paper];
     if(di<dp){error+=di;mask|=128>>x;}else error+=dp;
    }
    if(error<best){best=error;attribute=a;bits=mask;if(!error)break;}
   }
   out[at+cell]=(uint8_t)bits;out[6144+at+cell]=(uint8_t)attribute;
  }
 }
 return 0;
}
int dd_mode9_row(const dd_display *d,const uint8_t *p,unsigned w,unsigned h,unsigned stride,unsigned y,uint8_t *out){
 if(!d||!out||d->mode!=DD_MODE9||y>=192||!valid(p,w,h,stride))return -1;
 const uint8_t *row=p+(((2*y+1)*h)/384)*stride;
 for(unsigned x=0;x<512;x++)out[x]=d->direct[row[((2*x+1)*w)/1024]];
 return 0;
}
static unsigned closest(const dd_display *d,unsigned source,unsigned count){
 (void)count;return d->nearest[source];
}
int dd_ecm_fast(dd_display *d,const uint8_t *p,unsigned w,unsigned h,unsigned stride,uint8_t *out){
 if(!d||!out||d->mode>DD_ECM_ULA||!valid(p,w,h,stride))return -1;
 if(d->cell_kind!=0){memset(d->cell_valid,0,sizeof d->cell_valid);d->cell_kind=0;}
 unsigned banks=d->mode==DD_ECM?2:4;
 for(unsigned y=0;y<192;y++){
  const uint8_t *row=p+(((2*y+1)*h)/384)*stride;
  unsigned at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2);
  for(unsigned cell=0;cell<32;cell++){
   uint8_t s[8];unsigned same=1;uint32_t key0,key1;
   if(w==256){
    memcpy(s,row+cell*8,8);memcpy(&key0,s,4);memcpy(&key1,s+4,4);
    same=key0==key1&&key0==(uint32_t)s[0]*0x01010101u;
   }else{
    for(unsigned x=0;x<8;x++){s[x]=row[((2*(cell*8+x)+1)*w)/512];if(s[x]!=s[0])same=0;}
    memcpy(&key0,s,4);memcpy(&key1,s+4,4);
   }
   unsigned slot=(key0^(key0>>11)^key1^(key1>>17))&1023;
   if(d->cell_valid[slot]&&d->cell_keys[slot][0]==key0&&d->cell_keys[slot][1]==key1){
    unsigned value=d->cell_values[slot];out[at+cell]=(uint8_t)value;out[6144+at+cell]=(uint8_t)(value>>8);continue;
   }
   unsigned a=closest(d,s[0],banks*16),attribute,bits;
   if(same){
    attribute=(a/16)*64+((a&15)<8?(a&7):((a&7)<<3));
    bits=(a&15)<8&&d->distance[s[0]][a]<d->distance[s[0]][(a/16)*16+8]?255:0;
   }else{
    unsigned far=0;for(unsigned x=1;x<8;x++)if(d->distance[s[x]][a]>d->distance[s[far]][a])far=x;
    unsigned best=UINT_MAX;attribute=bits=0;
    for(unsigned bank=0;bank<banks;bank++)for(unsigned orientation=0;orientation<2;orientation++){
     unsigned ink=d->halves[s[orientation?far:0]][bank*2];
     unsigned paper=d->halves[s[orientation?0:far]][bank*2+1];
     unsigned error=0,mask=0;
     for(unsigned x=0;x<8;x++){
      unsigned di=d->distance[s[x]][ink],dp=d->distance[s[x]][paper];
      if(di<dp){error+=di;mask|=128>>x;}else error+=dp;
     }
     if(error<best){best=error;attribute=bank*64+(ink&7)+(paper&7)*8;bits=mask;}
    }
   }
   out[at+cell]=(uint8_t)bits;out[6144+at+cell]=(uint8_t)attribute;
   d->cell_keys[slot][0]=key0;d->cell_keys[slot][1]=key1;
   d->cell_values[slot]=(uint16_t)(bits|(attribute<<8));d->cell_valid[slot]=1;
  }
 }
 return 0;
}

/* RGB332 input is already gamma lifted. Choose a hue per eight-pixel cell,
 * then preserve shadow intensity with a 4x4 ordered halftone. No palette fit
 * or exhaustive distance search is needed on the standard display. */
int dd_ecm_dither(const uint8_t *p,uint8_t *out){return dd_ecm_contrast(p,out,0);}
int dd_ecm_contrast(const uint8_t *p,uint8_t *out,unsigned strength){
 static uint8_t r_lut[256],g_lut[256],b_lut[256],luma[256];static unsigned prepared;
 if(!prepared){for(unsigned i=0;i<256;i++){
  r_lut[i]=(i>>2)&7;g_lut[i]=i>>5;b_lut[i]=(i&3)*7/3;
  luma[i]=(uint8_t)((3*r_lut[i]+6*g_lut[i]+b_lut[i]+5)/10);
 }prepared=1;}
 if(strength>2)strength=2;
 static const uint8_t bayer[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
 if(!p||!out)return -1;
 for(unsigned y=0;y<192;y++){
  unsigned at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2);
  for(unsigned cell=0;cell<32;cell++){
   const uint8_t *s=p+y*256+cell*8;unsigned r=0,g=0,b=0;
   for(unsigned x=0;x<8;x++){r+=r_lut[s[x]];g+=g_lut[s[x]];b+=b_lut[s[x]];}
   unsigned max=r>g?r:g;if(b>max)max=b;
   unsigned ink=0;if(max){
    /* Keep neutral greys neutral despite RGB332's coarser blue quantization.
     * The old 50% cutoff turned almost every muted brown into white. */
    if(r==g&&b+8>=r&&b<=r+8)ink=7;
    else{if(r*4>=max*3)ink|=2;if(g*4>=max*3)ink|=4;if(b*4>=max*3)ink|=1;}
   }
   unsigned channels=((ink&2)!=0)+((ink&4)!=0)+((ink&1)!=0),bits=0;
   for(unsigned x=0;x<8&&channels;x++){
    unsigned v=s[x],sum=0;if(ink&2)sum+=r_lut[v];if(ink&4)sum+=g_lut[v];if(ink&1)sum+=b_lut[v];
    int signal=(int)(sum*4);
    if(strength){
     unsigned col=cell*8+x;const uint8_t *row=p+y*256;
     int edge=4*luma[v]-luma[row[col?col-1:0]]-luma[row[col<255?col+1:255]]
              -luma[p[(y?y-1:y)*256+col]]-luma[p[(y<191?y+1:y)*256+col]];
     if(edge>4)edge=4;
     if(edge< -4)edge= -4;
     signal+=edge*(int)(channels*strength);
    }
    if(signal*8>=(int)((2*bayer[y&3][x&3]+1)*7*channels))bits|=128>>x;
   }
   out[at+cell]=(uint8_t)bits;out[6144+at+cell]=(uint8_t)(64|ink);
  }
 }
 return 0;
}
