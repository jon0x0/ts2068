/* Private supplied-game routine test; game bytes stay under build/. */
#define main media_suite_main
#include "../test_media.c"
#undef main
#include "ajtaji_compat.h"
#include <stdlib.h>
extern void ql_test_poke8(uint32_t,uint8_t);
extern uint8_t ql_test_peek8(uint32_t);
extern M68kCpu *ql_test_cpu(void);
extern void ql_test_set_pc(M68kCpu*,unsigned,unsigned);
static void routine(unsigned offset,unsigned d0){
 M68kCpu *c=ql_test_cpu();c->a_regs[5].l=0x32000;c->a_regs[7].l=0x3fff0;c->d_regs[0].l=d0;
 ql_test_poke8(0x3fff0,0);ql_test_poke8(0x3fff1,0);ql_test_poke8(0x3fff2,0x10);ql_test_poke8(0x3fff3,0);
 ql_test_set_pc(c,0x22000+offset,0x2700);
 unsigned count=0;while(c->pc!=0x1000&&count++<100000){input[2]=1;input[3]=0;request(4);}
 assert(c->pc==0x1000);
}
int main(int argc,char **argv){
 setvbuf(stdout,0,_IONBF,0);
 services.legacy.abi=2;services.legacy.size=sizeof services;services.legacy.copy=memcpy;services.legacy.fill=memset;services.query=query;
 call=(ac_call){.abi=2,.size=sizeof call,.event=AC_INIT,.frame=frame,.palette=palette,.frame_bytes=12288,.palette_bytes=64,.input=input,.input_bytes=64};
 entry(&services.legacy,&call);call.event=AC_RUN;
 /* Mark ready using the standard reset; no ROM OS calls in these routines. */
 FILE *f=fopen("build/js.rom","rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
 request(1);for(unsigned at=0;at<sizeof rom;){unsigned n=sizeof rom-at;if(n>56)n=56;input[2]=at;input[3]=at>>8;input[4]=n;memcpy(input+8,rom+at,n);request(2);at+=n;}request(3);
 if(getenv("QL_BRUCELEE_BOOT")){
  assert(argc==4);storage_load_image(argv[2]);
  run(800);key(0x3b,0);run(800);mount(0,1);type("lrun mdv1_boot\n");
  unsigned detected=0;
  for(unsigned i=0;i<300;i++){
   run(100);input[2]=0;input[3]=2;request(13);
   if(palette[32]=='Q')detected++;
   if(i==100)key(0x36,0);
   if(i==200)key(0x30,0);
   request(0);assert(!frame[41]);
  }
  printf("Full boot: %u QSound snapshots\n",detected);
  FILE *screen=fopen("build/ql-qsound/brucelee-screen.bin","wb");assert(screen);
  input[2]=0;input[3]=2;request(13);fwrite(frame,1,12288,screen);fclose(screen);
  assert(detected);return 0;
 }
 f=fopen("build/brucelee-unpacked.bin","rb");assert(f);int v;unsigned at=0;while((v=fgetc(f))!=EOF)ql_test_poke8(0x22000+at++,(uint8_t)v);fclose(f);assert(at==56252);
 routine(0x564c,0);request(13);assert(palette[32]=='Q'&&palette[33]=='Y');
 routine(0x571c,0);
 unsigned audible=0,changed=0;uint8_t previous[14]={0};
 for(unsigned i=0;i<1000;i++){
  routine(0x56b8,1);request(13);
  if((palette[44]|palette[45]|palette[46])&31)audible++;
  if(memcmp(previous,palette+36,14)){changed++;memcpy(previous,palette+36,14);}
 }
 assert(audible>0&&changed>5);
 printf("PASS: actual Bruce Lee QSound init/song/tick routines: %u audible frames, %u changing register frames\n",audible,changed);
 routine(0x57d6,0);request(13);assert(!(palette[44]|palette[45]|palette[46]));
 puts("PASS: actual game stop silences all three channels");
 return 0;
}
