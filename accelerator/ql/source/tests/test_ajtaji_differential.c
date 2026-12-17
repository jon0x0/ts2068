/* Same semantic instruction corpus for rocket68 and the generated backend.
 * Flags are read architecturally with MOVE.W SR,$20010, not internal structs. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ql_probe.h"
static unsigned char image[49152],frame[12288],palette[64],input[64];
static ac_services services;
static ac_call call;
static unsigned u32(unsigned p){return frame[p]|((unsigned)frame[p+1]<<8)|((unsigned)frame[p+2]<<16)|((unsigned)frame[p+3]<<24);}
static void op(unsigned x){input[1]=x;entry(&services,&call);assert(!frame[4]);}
static void word(unsigned at,unsigned v){image[at]=v>>8;image[at+1]=v;}
static void lng(unsigned at,unsigned v){word(at,v>>16);word(at+2,v);}
static unsigned random_word(void){static unsigned seed=42;seed=seed*1664525u+1013904223u;return seed;}
int main(void){
 services.abi=2;services.size=sizeof(services);services.copy=memcpy;services.fill=memset;
 call.abi=2;call.size=sizeof(call);call.frame=frame;call.palette=palette;call.frame_bytes=12288;call.palette_bytes=64;call.input=input;call.input_bytes=64;
 call.event=AC_INIT;entry(&services,&call);call.event=AC_RUN;
 const unsigned codes[]={0xd081,0x9081,0xc081,0x8081,0xb380,0xb081,0x4480,0x4680,0x4280,0x4840,0x4880,0x48c0,0xd181,0x9181};
 for(unsigned k=0;k<sizeof(codes)/sizeof(codes[0]);k++)for(unsigned sample=0;sample<64;sample++){
  unsigned a=random_word(),b=random_word();lng(0,0x3fffc);lng(4,0x100);
  word(0x100,0x203c);lng(0x102,a);word(0x106,0x223c);lng(0x108,b);word(0x10c,codes[k]);
  word(0x10e,0x40f9);lng(0x110,0x20010);
  op(1);for(unsigned at=0;at<49152;){unsigned n=49152-at;if(n>56)n=56;input[2]=at;input[3]=at>>8;input[4]=n;memcpy(input+8,image+at,n);op(2);at+=n;}
  op(3);input[2]=4;input[3]=0;op(4);unsigned result=u32(12);assert(u32(8)==0x114 && !frame[41]);
  input[2]=0x10;input[3]=0;input[4]=2;input[6]=2;op(7);
  printf("%04x %08x %08x %08x %04x\n",codes[k],a,b,result,(frame[64]<<8)|frame[65]);
 }
 return 0;
}
