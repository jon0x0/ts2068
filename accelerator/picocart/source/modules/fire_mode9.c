/* Optional mode-9 build. The standard v0.9 module is not changed by this build.
 * Raw output is a bounded, trusted Z80 drawing packet, executed by fire9 client.
 * A snapshot is frozen across packets; one page is updated with retained tiles. */
#define FIRE_COMPACT_EMBERS 1
static unsigned fire9_active;
#define FIRE_RENDER_HOOK(c) do { if(!fire9_active) render(c); } while(0)
#define entry fire_engine_entry
#include "fire_v2.c"
#undef entry
#define F9_TILE_W 16
#define F9_TILE_H 2
#define F9_COLUMNS (256/F9_TILE_W)
#define F9_TILES (F9_COLUMNS*(192/F9_TILE_H))
static uint32_t fire9_hash[F9_TILES];
static unsigned fire9_cursor,fire9_scene=99,fire9_mode,fire9_at,fire9_segment;
static unsigned fire9_sp,fire9_bytes,fire9_writes;
static uint32_t fire9_time;
static uint8_t fire9_text[32];
static inline uint8_t *f9word(uint8_t*out,unsigned op,unsigned n){*out++=(uint8_t)op;*out++=(uint8_t)n;*out++=(uint8_t)(n>>8);return out;}
static inline uint8_t *f9port(uint8_t*out,unsigned port,unsigned value){*out++=0x3e;*out++=(uint8_t)value;*out++=0xd3;*out++=(uint8_t)port;return out;}
static inline uint8_t *f9register(uint8_t*out,unsigned reg,unsigned value){
 out=f9word(out,0x01,0xbf3b);*out++=0x3e;*out++=(uint8_t)reg;*out++=0xed;*out++=0x79;
 *out++=0x06;*out++=0xff;*out++=0x3e;*out++=(uint8_t)value;*out++=0xed;*out++=0x79;return out;
}
#define f9b(c,b) (*out++=(uint8_t)(b))
#define f9w(c,op,n) (out=f9word(out,op,n))
#define f9out(c,port,n) (out=f9port(out,port,n))
#define f9reg(c,reg,n) (out=f9register(out,reg,n))
static void f9label(const char*s,unsigned col){while(*s&&col<32)fire9_text[col++]=(uint8_t)*s++;}
static void f9snapshot(void){
 for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
  float fade=clamp(y*.125f,0,1)*clamp(x*.25f,0,1)*clamp((W-1-x)*.25f,0,1);
  image_heat[y*W+x]=(uint16_t)clamp((heat[y*W+x]-.10f)*528*fade,0,992);
 }
 for(unsigned i=0;i<6144;i++)ember_bits[i]=0;
 for(unsigned j=0;j<24;j++)if(embers[j].life>0){
  unsigned x=(unsigned)embers[j].x,y=(unsigned)embers[j].y;
  if(x<256&&y<192){unsigned at=y*32+(x>>3);ember_bits[at]|=128>>(x&7);}
 }
 for(unsigned i=0;i<104;i++)snow_bits[i]=0;
 if(holiday==SCENE_STONE||holiday==SCENE_FESTIVE){
  int left=holiday==SCENE_STONE?204:228,right=holiday==SCENE_STONE?251:254,top=holiday==SCENE_STONE?30:44,bottom=holiday==SCENE_STONE?131:117;
  for(unsigned j=0;j<SNOW_N;j++){int x=(int)flakes[j].x,y=(int)flakes[j].y;
   if(x>left&&x<right&&y>top&&y<bottom){snow_bits[y-top]|=1ull<<(x-left);if(flakes[j].near&&y+1<bottom)snow_bits[y+1-top]|=1ull<<(x-left);}
  }
 }
 for(unsigned i=0;i<32;i++)fire9_text[i]=' ';
 if(!ui_ms)return;
 if(sound_message)f9label(sound_on==0?"SOUND OFF":sound_on==1?"EMBER POPS":"CRACKLE AND POPS",6);
 else{
  static const char*names[6]={"DRAFT","FUEL","AIR","TURBULENCE","SPEED","SCENE"};
  f9label(names[selected],2);
  if(selected==5)f9label(holiday==1?"ORIGINAL":holiday==2?"GENERATED":holiday==3?"STONE":holiday==4?"FESTIVE":"STANDARD",18);
  else{float v=selected==0?draft:selected==1?feed:selected==2?air:selected==3?curl:dynamics;unsigned n=(unsigned)(ab(v)*100+.5f);
   fire9_text[20]=v<0?'-':' ';fire9_text[21]='0'+n/100;fire9_text[22]='.';fire9_text[23]='0'+n/10%10;fire9_text[24]='0'+n%10;
  }
 }
}
__attribute__((optimize("O2")))
static unsigned f9heat(unsigned x,unsigned y){
 if(x<32||x>=224||y<4||y>=172)return 0;
 unsigned mx=map_x[x-32],my=map_y[y-4],ix=mx>>8,iy=my>>8,fx=mx&255,fy=my&255,k=iy*W+ix;
 unsigned a=image_heat[k]*(256-fx)+image_heat[k+1]*fx,b=image_heat[k+W]*(256-fx)+image_heat[k+W+1]*fx;
 unsigned v=(a*(256-fy)+b*fy)>>16;
 if(y>151&&y<169&&x>44&&x<212){int tilt=((x/52)&1)?(x%52)/9:5-(x%52)/9;
  if((int)y>155-tilt&&(int)y<163-tilt)return ((x*13+y*29)%23<3)?(v>400?400:v):0;
 }
 return v;
}
__attribute__((optimize("O2")))
static unsigned f9colour(int r,int g,int b,unsigned x,unsigned y){
 /* Spatial, fixed-phase channel quantisation: artwork never twinkles. */
 unsigned d=bayer[(y&3)*4+(x&3)];
 r=r<0?0:r>255?255:r;g=g<0?0:g>255?255:g;b=b<0?0:b>255?255:b;
 unsigned rr=(r*7*16/255+d)>>4,gg=(g*7*16/255+d)>>4,bb=(b*3*16/255+d)>>4;
 return (gg<<5)|(rr<<2)|bb;
}
__attribute__((optimize("O2")))
static unsigned f9material(unsigned role,unsigned x,unsigned y){
 unsigned noise=(x*73+y*127);noise^=noise>>3;
 int grain=(int)(noise%19)-9,r,g,b;
 if(holiday==SCENE_CASTLE){
  int v=role==1?121:role==2?157:role==5?183:role==6?32:80;
  v+=grain;return f9colour(v+5,v+2,v-4,x,y);
 }
 if(holiday==SCENE_STONE){
  if(role==3||role==4||role==7){
   int v=role==4?29:role==7?-25:0;
   int streak=(int)((x/3+y*2)%9)-4;
   return f9colour(104+v+streak*2,61+v/2+streak,32+v/3,x,y);
  }
  int v=role==1?180:role==2?137:role==6?43:96;
  return f9colour(v+grain+8,v+grain+3,v+grain-7,x,y);
 }
 /* Fir needles, velvet/knitted stockings, brass lights and ivory cuffs. */
 if(role==1||role==2){
  int light=role==1?0:-20;light+=(int)((x+y*3)%7)*3;
  r=22+light/3;g=83+light;b=40+light/2;
 }else if(role==3||role==7){
  int fold=(int)((x+2*y)%9)*4;
  r=role==7?77:155+fold;g=role==7?13:24+fold/4;b=role==7?19:38+fold/3;
  if(y>=26&&y<49&&(x+y)%4==0){r+=17;g+=5;b+=5;}
 }else if(role==4){r=246;g=185+(int)(noise%25);b=69;}
 else{int v=role==5?225:176;r=v+grain;g=v+grain-5;b=v+grain-20;}
 return f9colour(r,g,b,x,y);
}
__attribute__((optimize("O2")))
static unsigned f9window(unsigned x,unsigned y,unsigned left,unsigned right,unsigned top,unsigned bottom){
 unsigned width=right-left,height=bottom-top,u=x-left,v=y-top;
 /* Stable night sky and distant snowbanks, with independently moving flakes. */
 int r=11+(int)(v*10/height),g=19+(int)(v*13/height),b=35+(int)(v*20/height);
 int hill=(int)(height*3/4)+(int)((u*7/width)%7)-3;
 if((int)v>hill){r=70;g=89;b=110;}
 for(unsigned i=0;i<3;i++){
  int cx=(int)(width*(i+1)/4),dy=(int)v-(int)(height*(5+i)/11),dx=(int)u-cx;if(dx<0)dx=-dx;
  if(dy>=0&&dy<(int)height/3&&dx<=dy/4+1){r=12;g=29;b=30;}
 }
 if(snow_bits[y-top]&(1ull<<(x-left))){r=217;g=230;b=248;}
 if(u==width/2||v==height/2){r=67;g=43;b=30;}
 return f9colour(r,g,b,x,y);
}
__attribute__((optimize("O2")))
static unsigned f9pixel(unsigned x,unsigned y){
 if(y>=176){
  if(ui_ms&&y<183){unsigned ch=fire9_text[x>>3],bits=0,k=x&7;
   if(ch>='A'&&ch<='Z')bits=font[ch-'A'][y-176];
   if(ch>='0'&&ch<='9')bits=font[26+ch-'0'][y-176];
   if(ch=='-'&&y==179)bits=14;
   if(ch=='.'&&y==182)bits=4;
   return k>=2&&k<7&&(bits&(1u<<(6-k)))?0xfc:0;
  }
  if(ui_ms&&y>=184&&y<189){unsigned col=x>>3;if(col>=1){unsigned j=(col-1)/5,k=(col-1)%5;
   float values[6]={(draft+2)*.25f,feed*.5f,air*.5f,curl*.125f,(dynamics-.5f)/3.5f,holiday*.25f};
   if(j<6&&k<4&&((float)k<values[j]*4||(j==selected&&y==188)))return 0xfc;
  }}return 0;
 }
 if(holiday==SCENE_STONE||holiday==SCENE_FESTIVE){
  unsigned left=holiday==SCENE_STONE?204:228,right=holiday==SCENE_STONE?251:254,top=holiday==SCENE_STONE?30:44,bottom=holiday==SCENE_STONE?131:117;
  if(x>left&&x<right&&y>top&&y<bottom)return f9window(x,y,left,right,top,bottom);
 }
 unsigned px=x,py=y,role=0;
 if(holiday==SCENE_PHOTO){if(!castle_open(x,y))return 0;if(x<56||x>=200||y<50)return 0;px=winter_x[x-56];py=winter_y[y-50];}
 else if(holiday==SCENE_CASTLE){role=castle_pixel(x,y);if(!role&&castle_open(x,y)&&x>=48&&x<208&&y>=50&&y<174){px=castle_x[x-48];py=castle_y[y-50];}else if(!role)return 0;}
 else if(holiday==SCENE_STONE){role=stone_pixel(x,y);if(!role&&x>=32&&x<176&&y>=44&&y<170){px=winter_x[x-32];py=winter_y[y-44];}else if(!role)return 0;}
 else if(holiday==SCENE_FESTIVE){
  role=festive_pixel(x,y);
  if(!role){
   if(x>=24&&x<232&&y>=50&&y<58){
    int light=y==50?35:y>=56?-26:0;
    return f9colour(115+light+(int)(x%7),67+light/2,34+light/3,x,y);
   }
   if((y>=58&&y<170&&((x>=24&&x<32)||(x>=224&&x<228)))||
      (y>=170&&y<176&&x>=24&&x<232)){
    int v=y%17==0?50:105+(int)((x*13+y*7)%17);
    return f9colour(v+10,v+2,v-12,x,y);
   }
  }
  if(!role){if(!festive_open(x,y))return 0;py=4+(y-58)*3/2;}
 }
 if(role)return f9material(role,x,y);
 unsigned value=f9heat(px,py),d=bayer[(y&3)*4+(x&3)];
 /* Exact integer form of the original 993-entry thermal ramp. Removing its
  * three byte tables funds twice as many 32-bit dirty-tile hashes. */
 unsigned r=value>=331?112:value*21/62;
 unsigned g=value<219?0:value>=850?112:(value*1100-240064)/6200;
 unsigned b=value<774?0:value>=987?48:(value*700-541632)/3100;
 r=(r+d)>>4;g=(g+d)>>4;b=(b+d)>>4;
 unsigned result=(g<<5)|(r<<2)|b;
 if(px<256&&py<192&&(ember_bits[py*32+(px>>3)]&(128>>(px&7))))result=0xff;
 return result;
}
static void f9reset(void){
 /* FNV of a black tile: black background is installed by the client. */
 uint32_t hash=2166136261u;for(unsigned i=0;i<F9_TILE_W*F9_TILE_H;i++)hash*=16777619u;
 for(unsigned i=0;i<F9_TILES;i++)fire9_hash[i]=holiday==SCENE_PHOTO?0:hash;
 fire9_cursor=0;
}
__attribute__((optimize("O2")))
static void f9packet(ac_call*c){
 uint8_t*out=c->frame+32;unsigned address_high=256;fire9_at=32;fire9_bytes=fire9_writes=0;fire9_segment=99;f9b(c,0xf3);
 /* Pixel-port packets own BC/DE/HL. Cache six frequent thermal colours so
  * LD A,r replaces LD A,n (one byte and three Z80 cycles saved per change). */
 if(fire9_mode==1){f9w(c,0x01,0x0408);f9w(c,0x11,0x0c10);f9w(c,0x21,0x5c7c);}
 while(fire9_cursor<F9_TILES){
  unsigned tile=fire9_cursor,x=(tile%F9_COLUMNS)*F9_TILE_W,y=(tile/F9_COLUMNS)*F9_TILE_H;uint8_t pixels[F9_TILE_W*F9_TILE_H];uint32_t hash=2166136261u;
  for(unsigned j=0;j<F9_TILE_W*F9_TILE_H;j++){pixels[j]=(uint8_t)f9pixel(x+j%F9_TILE_W,y+j/F9_TILE_W);hash=(hash^pixels[j])*16777619u;}
  if(hash==fire9_hash[tile]){fire9_cursor++;continue;}
  /* Worst case per pixel is LD A,n + two OUTs; include row addressing and
   * window/stack footer. A small tile no longer wastes 650 bytes per packet. */
  if((unsigned)(out-c->frame)+F9_TILE_W*F9_TILE_H*6+F9_TILE_H*12+32>c->frame_bytes)break;
  for(unsigned row=0;row<F9_TILE_H;row++){
   unsigned left=x,right=x+F9_TILE_W,yy=y+row;
   if(holiday==SCENE_PHOTO&&yy<176){if(!photo_bounds[yy*2+1])continue;if(left<photo_bounds[yy*2])left=photo_bounds[yy*2];if(right>photo_bounds[yy*2+1])right=photo_bounds[yy*2+1];if(left>=right)continue;}
   unsigned address=yy*512+left*2;
   if(fire9_mode==2){
    unsigned segment=address/16384+1;if(segment!=fire9_segment){f9reg(c,0x52,segment);fire9_segment=segment;}
    f9w(c,0x31,address%16384+(right-left)*2);
    unsigned previous=256;
    for(unsigned xx=right;xx>left;){xx--;unsigned v=pixels[row*F9_TILE_W+xx-x];if(v!=previous){f9w(c,0x01,v*257);previous=v;}f9b(c,0xc5);fire9_writes+=2;}
   }else{
    f9out(c,0xe1,address);f9out(c,0xe2,address>>8);if(address_high!=(address>>16))f9out(c,0xe3,address>>16);unsigned previous=256;
    for(unsigned xx=left;xx<right;xx++){
     unsigned v=pixels[row*F9_TILE_W+xx-x];
     if(v!=previous){
      unsigned op=!v?0xaf:v==4?0x78:v==8?0x79:v==12?0x7a:v==16?0x7b:v==0x5c?0x7c:v==0x7c?0x7d:0;
      if(op)f9b(c,op);else{f9b(c,0x3e);f9b(c,v);}previous=v;
     }
     f9b(c,0xd3);f9b(c,0xe0);f9b(c,0xd3);f9b(c,0xe0);fire9_writes+=2;
    }
    unsigned end=address+(right-left)*2;address_high=(end==98304?0:end)>>16;
   }
  }
  fire9_hash[tile]=hash;fire9_cursor++;
 }
 if(fire9_mode==2)f9reg(c,0x52,0);
 f9b(c,0xed);f9b(c,0x7b);f9b(c,fire9_sp);f9b(c,fire9_sp>>8);f9w(c,0xc3,fire9_sp+2);
 fire9_at=(unsigned)(out-c->frame);
 c->frame[0]='F';c->frame[1]='9';c->frame[2]='C';c->frame[3]=1;
 c->frame[4]=fire9_cursor==F9_TILES;c->frame[5]=sound_on;c->frame[6]=(uint8_t)pop_sequence;c->frame[7]=ui_ms!=0;c->frame[8]=(uint8_t)holiday;
 c->frame[9]=(uint8_t)fire9_mode;c->frame[10]=(uint8_t)fire9_at;c->frame[11]=(uint8_t)(fire9_at>>8);
 c->frame[12]=(uint8_t)fire9_writes;c->frame[13]=(uint8_t)(fire9_writes>>8);
}
__attribute__((section(".text.entry")))
void entry(const ac_services*api,ac_call*c){
 if(c->event==AC_INIT){fire9_active=fire9_mode=0;fire9_scene=99;fire9_time=0;fire_engine_entry(api,c);
  f9reset();return;
 }
 if(c->input_bytes>=8&&c->input[1]==0xf9){
  unsigned mode=c->input[4];if(mode>2)mode=0;
  fire9_sp=c->input[2]|(unsigned)c->input[3]<<8;
  if(fire9_sp<0xc000||fire9_sp>0xdffe)return;
  if(mode!=fire9_mode){fire9_time=0;fire9_scene=99;castle_dirty=1;photo_loaded=photo_received=0;scene_palette(c);}
  fire9_active=fire9_mode=mode;
  if(mode){
   if(!c->input[5]){
    if(api&&api->micros){uint32_t now=api->micros();if(fire9_time){unsigned ms=(now-fire9_time)/1000;c->dt_ms=ms<10?10:ms>120?120:ms;}fire9_time=now;}
    fire_engine_entry(api,c);if(holiday==SCENE_PHOTO&&!photo_loaded){photo_loaded=1;scene_palette(c);}
    f9snapshot();fire9_cursor=0;}
   if(holiday!=fire9_scene){fire9_scene=holiday;f9reset();}
   f9packet(c);return;
  }
 }
 fire9_active=0;fire_engine_entry(api,c);
}
