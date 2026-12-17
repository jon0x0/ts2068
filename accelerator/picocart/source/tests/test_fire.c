/* Native numerical and control regression checks; run under ASan/UBSan. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../modules/fire_v2.c"
static uint8_t output[12288],palette[64],packet[8]={0xf1,125,100,100,100,0,0,0};
static ac_call call;
static void init(void){call=(ac_call){0};call.event=AC_INIT;call.frame=output;call.palette=palette;call.frame_bytes=sizeof output;call.palette_bytes=sizeof palette;entry(0,&call);call.event=AC_RUN;call.dt_ms=33;call.input=packet;call.input_bytes=8;}
static void run(int n){while(n--)entry(0,&call);}
static float energy(void){float e=0;for(int i=0;i<N;i++){assert(isfinite(heat[i])&&isfinite(vx[i])&&isfinite(vy[i]));assert(heat[i]>=0&&heat[i]<=2.2f);e+=heat[i];}return e;}
int main(void){
 init();assert(draft==.5f&&curl==4&&dynamics==2&&holiday==0);run(180);float hot=energy();assert(hot>100);
 unsigned hash=0;for(int i=0;i<12288;i++)hash=hash*33+output[i];
 init();run(180);unsigned again=0;for(int i=0;i<12288;i++)again=again*33+output[i];assert(hash==again);
 packet[5]=1;unsigned before=ticks;run(10);assert(ticks==before);packet[5]=0;
 packet[1]=200;run(60);float positive=0;for(int i=0;i<N;i++)positive+=vx[i];
 packet[1]=0;run(180);float negative=0;for(int i=0;i<N;i++)negative+=vx[i];assert(negative<positive);
 packet[2]=0;run(600);assert(energy()<hot*.05f);
 for(int i=0;i<400;i++){packet[1]=i%2?0:200;packet[2]=packet[3]=i%3?200:0;packet[4]=200;call.dt_ms=i%2?240:10;run(1);energy();}
 init();call.input_bytes=0;call.keys=8;run(1);assert(selected==1);run(4);assert(selected==1);call.keys=0;run(1);call.keys=2;run(10);assert(feed>1);call.keys=16;run(1);assert(boost>0);
 call.keys=0;run(2);unsigned active=0;for(unsigned i=0;i<24;i++)if(embers[i].life>0)active++;assert(active>=8);
 packet[5]=1;call.input_bytes=8;float life=embers[0].life;run(10);assert(embers[0].life==life);packet[5]=0;
 packet[2]=0;pop_wait=1000;run(100);for(unsigned i=0;i<24;i++)assert(embers[i].life<=0);
 init();call.input_bytes=0;assert(sound_on==0&&ui_ms==0);call.keys=16;run(1);assert(ui_ms==0);
 call.keys=0;run(1);call.keys=32;run(1);assert(sound_on==1&&sound_message&&ui_ms>0);run(4);assert(sound_on==1);
 call.keys=0;run(1);call.keys=32;run(1);assert(sound_on==2);call.keys=0;run(1);call.keys=32;run(1);assert(sound_on==0);call.keys=0;run(100);assert(ui_ms==0);
 call.keys=2;run(1);assert(ui_ms>0&&!sound_message);call.keys=0;run(100);assert(ui_ms==0);
 /* Hide must erase every bitmap/attribute cell, including STANDARD's last D. */
 for(unsigned scene=0;scene<5;scene++){
  holiday=scene;scene_palette(&call);castle_dirty=1;paused=1;selected=5;
  ui_ms=3000;sound_message=0;render(&call);assert(output[offset(29,191)]==1);
  ui_ms=0;render(&call);assert(output[offset(29,191)]==0);
  for(unsigned y=176;y<191;y++)for(unsigned x=0;x<32;x++){
   unsigned at=offset(x,y);assert(output[at]==0&&output[6144+at]==0);
  }
 }
 init();call.input_bytes=0;run(100);
 unsigned mixed=0;for(unsigned y=24;y<150;y++)for(unsigned x=4;x<28;x++){unsigned v=output[offset(x,y)];if(v!=0&&v!=255)mixed++;}assert(mixed>20);
 init();call.input_bytes=0;dynamics=.5f;run(60);unsigned slow=ticks;energy();
 init();call.input_bytes=0;dynamics=2;run(60);assert(ticks>slow*3);energy();assert(palette[8]==0);
 paused=1;holiday=0;render(&call);unsigned char plain[12288];for(unsigned i=0;i<12288;i++)plain[i]=output[i];
 holiday=SCENE_STONE;scene_palette(&call);render(&call);unsigned changed=0;for(unsigned i=0;i<12288;i++)if(output[i]!=plain[i])changed++;assert(changed>300);
 /* Stone texture must use sub-cell bitmap pixels, not flat row stripes. */
 unsigned stone_detail=0;for(unsigned y=26;y<170;y++){unsigned v=output[offset(2,y)];if(v!=0&&v!=255)stone_detail++;}assert(stone_detail>30);
 assert(palette[7]==0xb6);
 for(unsigned y=34;y<128;y++)for(unsigned x=26;x<31;x++)assert(output[6144+offset(x,y)]==0x20);
 init();call.input_bytes=0;assert(holiday==0);selected=5;call.keys=2;run(1);assert(holiday==SCENE_PHOTO&&castle_dirty==0);run(5);assert(holiday==SCENE_PHOTO);
 call.keys=0;run(1);call.keys=2;run(1);assert(holiday==SCENE_CASTLE);call.keys=0;run(1);call.keys=2;run(1);assert(holiday==SCENE_STONE);call.keys=0;run(1);call.keys=2;run(1);assert(holiday==SCENE_FESTIVE&&palette[7]==0x80);call.keys=0;run(1);call.keys=2;run(1);assert(holiday==0);
 init();call.input_bytes=0;holiday=SCENE_STONE;dynamics=.5f;run(30);snowflake slow_snow[SNOW_N];for(unsigned j=0;j<SNOW_N;j++)slow_snow[j]=flakes[j];
 init();call.input_bytes=0;holiday=SCENE_STONE;dynamics=2;run(30);
 float minimum=100,maximum=0;
 for(unsigned j=0;j<SNOW_N;j++){assert(flakes[j].x==slow_snow[j].x&&flakes[j].y==slow_snow[j].y);assert(flakes[j].x>=206&&flakes[j].x<250&&flakes[j].y<128);if(flakes[j].v<minimum)minimum=flakes[j].v;if(flakes[j].v>maximum)maximum=flakes[j].v;}
 assert(maximum-minimum>5); /* Independent depths and fall speeds. */
 init();call.input_bytes=0;selected=5;call.keys=2;run(1);assert(holiday==SCENE_PHOTO&&!photo_loaded&&palette[13]==3&&palette[14]==0xa5);
 FILE *asset=fopen("modules/castle_photo.ecm","rb");assert(asset);uint8_t transfer[64]={0,0xf2};
 for(unsigned off=0;off<12288;off+=48){assert(fread(transfer+8,1,48,asset)==48);transfer[2]=off&255;transfer[3]=off>>8;call.input=transfer;call.input_bytes=64;entry(0,&call);}
 fclose(asset);assert(photo_loaded&&photo_received==12288);unsigned photo_hash=2166136261u;for(unsigned i=0;i<12288;i++)photo_hash=(photo_hash^output[i])*16777619u;assert(photo_hash==PHOTO_FNV);
 call.input_bytes=0;
 /* Native-pixel arch: continuous crown, exactly straight lower jambs. */
 for(unsigned y=112;y<176;y++)assert(photo_bounds[y*2]==64&&photo_bounds[y*2+1]==192);
 for(unsigned y=73;y<112;y++){assert(photo_bounds[y*2]<=photo_bounds[(y-1)*2]);assert(photo_bounds[y*2+1]>=photo_bounds[(y-1)*2+1]);}
 uint8_t original[12288];for(unsigned i=0;i<12288;i++)original[i]=output[i];call.keys=0;run(30);
 for(unsigned y=0;y<176;y++)for(unsigned x=0;x<256;x++)if(!castle_open(x,y)){
  unsigned at=offset(x>>3,y),bit=128>>(x&7);assert((original[at]&bit)==(output[at]&bit));assert(original[6144+at]==output[6144+at]);
 }
 const unsigned gray_slots[8]={0,5,6,7,8,12,13,15};
 for(unsigned j=0;j<8;j++){unsigned color=palette[gray_slots[j]],blue=(color&3)*2+((color&3)!=0);assert(((color>>2)&7)==(color>>5)&&(color>>5)==blue);}
 init();call.input_bytes=0;holiday=SCENE_CASTLE;scene_palette(&call);castle_dirty=1;run(1);
 assert(!castle_open(128,50)&&castle_open(128,51)&&!castle_open(47,140));
 unsigned wall=offset(3,45),wall_bits=output[wall],wall_attr=output[6144+wall];run(10);
 assert(castle_dirty==0&&output[wall]==wall_bits&&output[6144+wall]==wall_attr);
 uint8_t extended[9]={0xf1,125,100,100,100,0,0,144,1};call.input=extended;call.input_bytes=9;run(1);assert(dynamics==4);
 for(unsigned scene=0;scene<5;scene++){extended[6]=scene;run(60);energy();}
 /* Festive fire/embers are confined below the mantel in ECM as well. */
 init();holiday=SCENE_FESTIVE;scene_palette(&call);ui_ms=0;
 for(unsigned i=0;i<N;i++)heat[i]=0;
 for(unsigned j=0;j<24;j++)embers[j].life=0;
 render(&call);static uint8_t cold_festive[12288];memcpy(cold_festive,output,sizeof output);
 for(unsigned i=0;i<N;i++)heat[i]=2.2f;
 for(unsigned j=0;j<24;j++){embers[j].x=20+j*9;embers[j].y=j*7;embers[j].life=embers[j].initial=1;embers[j].v=-60;}
 render(&call);
 for(unsigned y=0;y<176;y++)for(unsigned xb=0;xb<32;xb++)if(xb<4||xb>=28||y<58||y>=170){
  unsigned at=offset(xb,y);assert(output[at]==cold_festive[at]);assert(output[6144+at]==cold_festive[6144+at]);
 }
 puts("Fire: deterministic replay, pause, draft reversal, fuel extinction, extreme controls, finite bounded state, keyboard selection, ember burst/pause/expiry PASS");
 return 0;
}
