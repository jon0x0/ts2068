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
 request(1);for(unsigned at=0;at<sizeof rom;){unsigned n=sizeof rom-at;if(n>56)n=56;input[2]=at;input[3]=at>>8;input[4]=n;memcpy(input+8,rom+at,n);request(2);assert(!frame[4]);at+=n;}
 request(3);
 FILE *code=fopen("build/ql-storage/quelite-code.bin","rb");assert(code);unsigned off=0;int byte;
 extern void ql_test_poke8(uint32_t,uint8_t);extern M68kCpu *ql_test_cpu(void);extern void ql_test_set_pc(M68kCpu*,unsigned,unsigned);
 while((byte=fgetc(code))!=EOF){if(off>=0x42)ql_test_poke8(0x28100+off-0x42,byte);off++;}fclose(code);
 M68kCpu*c=ql_test_cpu();c->a_regs[0].l=0x34434;c->a_regs[1].l=0x28100;c->a_regs[7].l=0x3fff8;
 ql_test_poke8(0x3fff8,0);ql_test_poke8(0x3fff9,0);ql_test_poke8(0x3fffa,0x10);ql_test_poke8(0x3fffb,0);ql_test_set_pc(c,0x3925e,0x2700);
 unsigned steps=0;while(c->pc!=0x1000&&steps++<2000000){input[2]=1;input[3]=0;request(4);}
 printf("DECOMP pc=%x steps=%u source=%x dest=%x sr=%x\n",c->pc,steps,c->a_regs[0].l,c->a_regs[1].l,c->sr);
 FILE *mem=fopen("build/ql-storage/decompress-native.bin","wb");for(unsigned a=0;a<0x40000;a++)fputc(ql_test_peek8(a),mem);fclose(mem);return c->pc!=0x1000;
}
