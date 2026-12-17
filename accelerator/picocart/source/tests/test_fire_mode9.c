/* Native colour oracle and bounded executable-packet fixtures for real Z80 tests. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../modules/fire_mode9.c"
static uint8_t buffer[12288],pal[64],original[256*176],input[8]={0,0xf9,0,0xdf,1,0,0,0};
static ac_call ctx;
static void initialize(void){ctx=(ac_call){0};ctx.frame=buffer;ctx.palette=pal;ctx.frame_bytes=sizeof(buffer);ctx.palette_bytes=64;ctx.event=AC_INIT;entry(0,&ctx);ctx.event=AC_RUN;ctx.dt_ms=33;ctx.input=input;ctx.input_bytes=8;}
static unsigned photo_pixel(unsigned x,unsigned y){return original[y*256+x];}
int main(void){
 FILE*f=fopen("build/castle-photo-mode9.grb","rb");assert(f&&fread(original,1,sizeof original,f)==sizeof original);fclose(f);
 unsigned cases=0,maximum=0;
 for(unsigned mode=1;mode<=2;mode++)for(unsigned scene=0;scene<5;scene++){
  initialize();holiday=scene;scene_palette(&ctx);for(unsigned i=0;i<140;i++)step();
  selected=5;ui_ms=3000;sound_message=0;input[4]=(uint8_t)mode;input[5]=0;
  for(unsigned phase=0;phase<3;phase++){
   if(phase==1)ui_ms=0;
   char name[100];snprintf(name,sizeof name,"build/fire9-%u-%u-%u.bin",mode,scene,phase);
   FILE*out=fopen(name,"wb+");assert(out);uint8_t header[8]={(uint8_t)mode,(uint8_t)scene,(uint8_t)phase,0,0,0,0,0};fwrite(header,1,8,out);unsigned packets=0;
   input[5]=0;
   do{
    unsigned before=ticks;entry(0,&ctx);if(input[5])assert(ticks==before);
    assert(buffer[0]=='F'&&buffer[1]=='9'&&buffer[2]=='C'&&buffer[3]==1);
    unsigned bytes=buffer[10]|(unsigned)buffer[11]<<8;assert(bytes>32&&bytes<=12288);if(bytes>maximum)maximum=bytes;
    fwrite(buffer,1,12288,out);packets++;assert(packets<=128);input[5]=1;
   }while(!buffer[4]);
   for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x++){
    unsigned v=(scene==1&&y<176&&!castle_open(x,y))?photo_pixel(x,y):f9pixel(x,y);
    fputc(v,out);fputc(v,out);
   }
   fseek(out,4,SEEK_SET);fputc(packets&255,out);fputc(packets>>8,out);fclose(out);cases++;
  }
 }
 initialize();for(unsigned i=0;i<100;i++)step();paused=1;
 float retained=heat[(H-3)*W+30];input[4]=1;input[5]=0;
 do{entry(0,&ctx);input[5]=1;}while(!buffer[4]);
 input[4]=0;input[5]=0;entry(0,&ctx);assert(!fire9_active&&heat[(H-3)*W+30]==retained);
 input[4]=1;entry(0,&ctx);assert(fire9_active&&heat[(H-3)*W+30]==retained);
 /* Maximum fire and escaped source embers must not alter the mantel/decor. */
 initialize();holiday=SCENE_FESTIVE;ui_ms=0;
 for(unsigned i=0;i<N;i++)heat[i]=0;
 for(unsigned j=0;j<24;j++)embers[j].life=0;
 f9snapshot();static uint8_t cold[256*176];
 for(unsigned y=0;y<176;y++)for(unsigned x=0;x<256;x++)cold[y*256+x]=(uint8_t)f9pixel(x,y);
 for(unsigned i=0;i<N;i++)heat[i]=2.2f;
 for(unsigned j=0;j<24;j++){embers[j].x=20+j*9;embers[j].y=j*7;embers[j].life=1;}
 f9snapshot();unsigned changed=0;
 for(unsigned y=0;y<176;y++)for(unsigned x=0;x<256;x++){
  unsigned hot=f9pixel(x,y);
  if(x<32||x>=224||y<58||y>=170)assert(hot==cold[y*256+x]);
  else changed+=hot!=cold[y*256+x];
 }
 assert(changed>100);
 /* Exhaustive old-ramp compatibility, including all 16 dither phases. */
 initialize();holiday=0;ui_ms=0;memset(ember_bits,0,sizeof ember_bits);
 for(unsigned value=0;value<993;value++){
  for(unsigned j=0;j<N;j++)image_heat[j]=(uint16_t)value;
  float t=value/992.f;
  unsigned r=(uint8_t)clamp(t*21*16,0,112),g=(uint8_t)clamp((t-.22f)*11*16,0,112),b=(uint8_t)clamp((t-.78f)*14*16,0,48);
  for(unsigned dy=0;dy<4;dy++)for(unsigned dx=0;dx<4;dx++){
   unsigned d=bayer[dy*4+dx],expected=(((g+d)>>4)<<5)|(((r+d)>>4)<<2)|((b+d)>>4);
   assert(f9pixel(32+dx,4+dy)==expected);
  }
 }
 printf("Mode9: %u native oracle fixtures, bounded packets max %u bytes, frozen continuation snapshots PASS\n",cases,maximum);
 return 0;
}
