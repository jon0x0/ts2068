#include "accelerator_io.h"
#include "protocol.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
extern const acx_storage_v1 storage_api;
extern unsigned long long storage_read_count(void);
void storage_load_image(const char *);void storage_save_image(const char *);
static uint8_t frame[12288],palette[64],input[64],rom[49152];
static ac_call call;static acx_services services;
static const acx_module_push_v1 push_api={{ACX_VERSION,sizeof(acx_module_push_v1),0},0,0,0};
static const void *query(uint32_t id,uint32_t major,uint32_t *bytes){
 if(major!=1)return 0;if(id==ACX_STORAGE){*bytes=sizeof storage_api;return &storage_api;}if(id==ACX_MODULE_PUSH){*bytes=sizeof push_api;return &push_api;}return 0;
}
static uint32_t le(unsigned p){return frame[p]|(uint32_t)frame[p+1]<<8|(uint32_t)frame[p+2]<<16|(uint32_t)frame[p+3]<<24;}
static void request(unsigned op){input[1]=op;entry(&services.legacy,&call);}
static void run(unsigned n){input[2]=0;input[3]=16;while(n--)request(4);}
static unsigned marker(void){input[2]=0x90;input[3]=0xd0;input[4]=3;input[6]=1;request(7);return frame[64];}
static void key_time(void){request(12);unsigned start=le(64);do{run(1);request(12);}while((unsigned)(le(64)-start)<300000);}
static void key(unsigned code,unsigned mods){memset(input+2,0,9);input[2+7-code/8]=1<<(code&7);input[10]=mods;request(9);key_time();memset(input+2,0,9);request(9);key_time();}
static void type(const char *s){
 static const uint8_t letters[]={0x1c,0x2c,0x2b,0x1e,0x0c,0x24,0x26,0x1a,0x12,0x1f,0x22,0x18,0x2e,0x06,0x17,0x1d,0x0b,0x14,0x23,0x0e,0x0f,0x04,0x11,0x03,0x16,0x29};
 static const uint8_t digits[]={0x0d,0x1b,0x09,0x19,0x3e,0x3a,0x0a,0x3f,0x08,0x10};
 while(*s){unsigned ch=(unsigned char)*s++,code=0,mod=0;if(ch>='A'&&ch<='Z')ch+=32;
 if(ch>='a'&&ch<='z')code=letters[ch-'a'];else if(ch>='0'&&ch<='9')code=digits[ch-'0'];else switch(ch){case ' ':code=0x36;break;case '\n':code=0x30;break;case '"':code=0x2f;mod=4;break;case '_':code=0x15;mod=4;break;case ',':code=7;break;default:assert(0);}
 key(code,mod);
 }
}
static void wait_motor(void){for(unsigned i=0;i<150;i++){run(100);request(25);assert(!le(68));if(!frame[75])return;}assert(!"microdrive operation timed out");}
static void mount(unsigned drive,unsigned cursor){input[2]=cursor;input[3]=0;request(22);printf("scan %u r %d name %s\n",cursor,(int)le(64),frame+80);assert(!le(64));input[2]=drive;request(23);printf("mount %u r %d\n",drive,(int)le(64));assert(!le(64));}
static void check_mono(void){
 static uint8_t rgb[8192];
 for(unsigned fit=0;fit<=2;fit+=2)for(unsigned first=0;first<192;first+=16){
  input[2]=0;input[3]=fit;input[4]=first;input[5]=16;request(18);memcpy(rgb,frame,sizeof rgb);
  input[2]=0;input[3]=fit;request(8);
  for(unsigned dy=0;dy<16;dy++)for(unsigned x=0;x<512;x++){
   unsigned y=first+dy,at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2);
   unsigned bit=!!(frame[at+((x>>3)&1)*6144+(x>>4)]&(128>>(x&7)));
   assert(bit==!!rgb[dy*512+x]);
  }
 }
 puts("PASS: all 512x192 mono pixels match solid nonblack mask in Fit and Viewport");
}
int main(int argc,char **argv){
 setvbuf(stdout,0,_IONBF,0);
 assert(argc==4);storage_load_image(argv[2]);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
 services.legacy.abi=2;services.legacy.size=sizeof services;services.legacy.copy=memcpy;services.legacy.fill=memset;services.query=query;
 call=(ac_call){.abi=2,.size=sizeof call,.event=AC_INIT,.frame=frame,.palette=palette,.frame_bytes=12288,.palette_bytes=64,.input=input,.input_bytes=64};entry(&services.legacy,&call);call.event=AC_RUN;
 request(1);for(unsigned at=0;at<sizeof rom;){unsigned n=sizeof rom-at;if(n>56)n=56;input[2]=at;input[3]=at>>8;input[4]=n;memcpy(input+8,rom+at,n);request(2);assert(!frame[4]);at+=n;}
 request(3);run(800);mount(0,1);key(0x3b,0);for(unsigned i=0;i<150&&marker()!=123;i++)run(100);assert(marker()==123);puts("PASS: stock ROM auto-loads MDV1 boot program");check_mono();
 type("dir mdv1_");request(12);unsigned dir_start=le(64);unsigned long long reads_start=storage_read_count();key(0x30,0);wait_motor();request(12);printf("PASS: DIR mdv1_ completed, guest clocks %u physical sector reads %llu\n",le(64)-dir_start,storage_read_count()-reads_start);
 input[2]=0;input[3]=2;request(13);FILE *dirpic=fopen("build/ql-storage/dir-screen.bin","wb");fwrite(frame,1,12288,dirpic);fclose(dirpic);
 type("new\npoke 250000,0\n");assert(marker()==0);type("lrun \"mdv1_boot\"\n");wait_motor();assert(marker()==123);puts("PASS: manually LRUN mdv1_boot after DIR");
 type("save \"mdv1_saved\"\n");wait_motor();input[2]=2;request(24);assert(!le(64));storage_save_image(argv[3]);
 type("new\npoke 250000,0\n");assert(marker()==0);mount(0,1);type("lrun \"mdv1_saved\"\n");wait_motor();assert(marker()==123);puts("PASS: guest SAVE, flush/eject/remount and LRUN of saved BASIC");
 mount(1,2);type("format mdv2_work\n");wait_motor();puts("FORMAT finished");storage_save_image("build/ql-storage/formatted-fat12.img");
 input[2]=0;input[3]=2;request(13);FILE *picture=fopen("build/ql-storage/format-screen.bin","wb");fwrite(frame,1,12288,picture);fclose(picture);
 type("save \"mdv2_second\"\n");wait_motor();type("new\npoke 250000,0\n");assert(marker()==0);
 type("lrun \"mdv2_second\"\n");wait_motor();assert(marker()==123);puts("PASS: stock ROM FORMAT, SAVE and LRUN on MDV2");
 input[2]=2;request(24);assert(!le(64));puts("PASS: unmount releases storage lease");
 storage_save_image(argv[3]);
 return 0;
}
