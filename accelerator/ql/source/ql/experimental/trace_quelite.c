/* Native diagnostic only; QuELite compatibility is not a passing regression. */
#define main media_suite_main
#include "../test_media.c"
#undef main
#include "ajtaji_compat.h"
extern uint8_t ql_test_peek8(uint32_t);
int main(int argc,char **argv){
 setvbuf(stdout,0,_IONBF,0);
 assert(argc==4);storage_load_image(argv[2]);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
 services.legacy.abi=2;services.legacy.size=sizeof services;services.legacy.copy=memcpy;services.legacy.fill=memset;services.query=query;
 call=(ac_call){.abi=2,.size=sizeof call,.event=AC_INIT,.frame=frame,.palette=palette,.frame_bytes=12288,.palette_bytes=64,.input=input,.input_bytes=64};entry(&services.legacy,&call);call.event=AC_RUN;
 request(1);for(unsigned at=0,watch=0,initial=0;at<sizeof rom;){unsigned n=sizeof rom-at;if(n>56)n=56;input[2]=at;input[3]=at>>8;input[4]=n;memcpy(input+8,rom+at,n);request(2);assert(!frame[4]);at+=n;}
 request(3);run(800);mount(0,3);key(0x3b,0);
 for(unsigned i=0;i<600;i++){
  run(100);request(25);unsigned sel=frame[75],err=le(68),offset=le(76);request(0);unsigned pc=le(8);
  if(i%10==0)printf("ELITE %u PC %x selected %u offset %u io %u scene %x\n",i,pc,sel,offset,err,(ql_test_peek8(0x38a92)<<8)|ql_test_peek8(0x38a93));
  assert(!err);if(i>30&&pc<0x100){puts("FAIL: exception-vector execution");return 1;}
  if(i%20==0){char memname[100];sprintf(memname,"build/ql-storage/quelite-ram-%u.bin",i);FILE *mem=fopen(memname,"wb");for(unsigned a=0;a<0x40000;a++)fputc(ql_test_peek8(a),mem);fclose(mem);input[2]=0;input[3]=2;request(13);char name[100];sprintf(name,"build/ql-storage/quelite-screen-%u.bin",i);FILE *f=fopen(name,"wb");fwrite(frame,1,12288,f);fclose(f);}
 }
 return 0;
}
