#include <stdio.h>
#include <stdlib.h>
#if defined(_WIN32) || defined(__CYGWIN__)
#include <fcntl.h>
#include <io.h>
#endif
#include "../modules/fire_v2.c"
static uint8_t photo_asset[12288];
static void supply_photo(ac_call *c){
 if(c->palette[13]!=3||c->palette[14]!=0xa5)return;
 uint8_t packet[64]={0,0xf2},*previous=(uint8_t *)c->input;unsigned old_bytes=c->input_bytes;
 for(unsigned off=0;off<12288;off+=48){
  packet[2]=off&255;packet[3]=off>>8;
  for(unsigned j=0;j<48;j++)packet[8+j]=photo_asset[off+j];
  c->input=packet;c->input_bytes=64;entry(0,c);
 }
 c->input=previous;c->input_bytes=old_bytes;entry(0,c);
}
int main(int argc,char **argv){
#if defined(_WIN32) || defined(__CYGWIN__)
 setmode(fileno(stdout),O_BINARY);
#endif
 FILE *asset=fopen("modules/castle_photo.ecm","rb");if(!asset||fread(photo_asset,1,12288,asset)!=12288)return 2;fclose(asset);
 static uint8_t frame[12288],palette[64],input[9];
 ac_call c={0};c.frame=frame;c.palette=palette;c.frame_bytes=12288;c.palette_bytes=64;c.event=AC_INIT;entry(0,&c);c.event=AC_RUN;c.dt_ms=33;
 if(argc>1){unsigned frames=atoi(argv[1]);for(unsigned i=0;i<frames;i++)entry(0,&c);supply_photo(&c);fwrite(frame,1,12288,stdout);fwrite(palette,1,64,stdout);return 0;}
 unsigned k,ms,d,f,a,v,p,h,s;
 while(scanf("%u %u %u %u %u %u %u %u %u",&k,&ms,&d,&f,&a,&v,&p,&h,&s)==9){
  c.keys=k;c.dt_ms=ms;input[0]=0xf1;input[1]=d;input[2]=f;input[3]=a;input[4]=v;input[5]=p;input[6]=h;input[7]=s&255;input[8]=s>>8;c.input=input;c.input_bytes=9;
  entry(0,&c);supply_photo(&c);fwrite(frame,1,12288,stdout);fwrite(palette,1,64,stdout);fflush(stdout);
 }
 return 0;
}
