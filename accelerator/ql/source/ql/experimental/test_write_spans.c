/* Resident dirty-map and direct CPU-store regression, independent of APC. */
#include "ajtaji_compat.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static M68kCpu cpu;
static uint8_t rom[49152],ram[131072],frame[12288],pixels[512],pages[2][98304];
extern void ql_test_set_pc(M68kCpu*,unsigned,unsigned);
static intptr_t ignored;
static uint8_t rd8(M68kCpu*c,uint32_t a){(void)c;(void)a;return 0;}
static uint16_t rd16(M68kCpu*c,uint32_t a){return rd8(c,a);}
static uint32_t rd32(M68kCpu*c,uint32_t a){return rd16(c,a);}
static void wr8(M68kCpu*c,uint32_t a,uint8_t v){(void)c;(void)a;ignored=v;}
static void wr16(M68kCpu*c,uint32_t a,uint16_t v){wr8(c,a,v);}
static void wr32(M68kCpu*c,uint32_t a,uint32_t v){wr16(c,a,v);}
static unsigned bank;
static void row(uint8_t*out,unsigned y,unsigned flash){
 (void)flash;for(unsigned x=0;x<512;x++)out[x]=ram[bank+y*128+(x>>3)*2]&7;
}
static unsigned send(unsigned page,unsigned top,unsigned policy,unsigned control,unsigned force){
 aj_video_request q={sizeof(q),top,policy,control,page,0,force,frame,sizeof(frame),pixels,row};
 unsigned total=0;bank=(control&128)?32768:0;
 do{
  assert(!m68k_video_spans(&cpu,&q));assert(!memcmp(frame,"Q9S1",4));
  unsigned count=frame[4]|frame[5]<<8,next=frame[6]|frame[7]<<8;
  assert(next>q.cursor&&next<=12288);
  for(unsigned k=0,at=64;k<count;k++){
   unsigned y=frame[at++],col=frame[at++],n;
   if(col&128){n=(((col>>2)&3)+1)*16;col=(col&3)*16;}
   else n=frame[at++];
   assert(y<192&&n&&col+n<=64&&at+n*8<=sizeof frame);
   memcpy(pages[page]+y*512+col*8,frame+at,n*8);at+=n*8;total+=n*8;
  }
  unsigned pc=cpu.pc;assert(!m68k_run_chunk(&cpu,1,1));assert(cpu.pc==pc);
  if(next<12288)assert(m68k_video_ack(&cpu,page)==-1);
  q.cursor=next;
 }while(!frame[8]);
 assert(m68k_video_ack(&cpu,page^1)==-1);assert(!m68k_video_ack(&cpu,page));
 static const uint8_t rgb[8]={0,3,28,31,224,227,252,255};
 for(unsigned y=0;y<192;y++){
  unsigned sy=!policy?top+y:policy==2?(y*4+2)/3:y*4/3;row(pixels,sy,0);
  for(unsigned x=0;x<512;x++)assert(pages[page][y*512+x]==rgb[pixels[x]]);
 }
 return total;
}
static void emit(unsigned *at,unsigned word){rom[(*at)++]=word&255;rom[(*at)++]=word>>8;}
static void execute(unsigned opcode,unsigned value,unsigned address,unsigned size){
 unsigned at=0x100;emit(&at,opcode);if(size==4)emit(&at,value>>16);emit(&at,value);emit(&at,address>>16);emit(&at,address);
 ql_test_set_pc(&cpu,0x100,0x2700);assert(m68k_run_chunk(&cpu,1,1)==1);
}
int main(void){
 cpu.read8_cb=rd8;cpu.read16_cb=rd16;cpu.read32_cb=rd32;cpu.write8_cb=wr8;cpu.write16_cb=wr16;cpu.write32_cb=wr32;
 m68k_init(&cpu,0,0);m68k_map_ql(&cpu,rom,ram);m68k_reset(&cpu);
 assert(send(0,0,0,0,0)==98304);assert(send(1,0,0,0,0)==98304);
 assert(!send(0,0,0,0,0));assert(!send(1,0,0,0,0));
 execute(0x13fc,1,0x20001,1);assert(send(0,0,0,0,0)==8);assert(send(1,0,0,0,0)==8);
 execute(0x13fc,1,0x20001,1);assert(!send(0,0,0,0,0));
 execute(0x33fc,2,0x20004,2);assert(send(0,0,0,0,0)==8);assert(send(1,0,0,0,0)==8);
 execute(0x23fc,0x00030004,0x20008,4);assert(send(0,0,0,0,0)==16);assert(send(1,0,0,0,0)==16);
 unsigned at=0x100;emit(&at,0x5279);emit(&at,2);emit(&at,4); /* ADDQ.W #1,$20004 */
 ql_test_set_pc(&cpu,0x100,0x2700);assert(m68k_run_chunk(&cpu,1,1)==1);
 assert(send(0,0,0,0,0)==8);assert(send(1,0,0,0,0)==8);
 at=0x100;emit(&at,0x48f9);emit(&at,3);emit(&at,2);emit(&at,16); /* MOVEM.L D0-D1,$20010 */
 cpu.d_regs[0].l=0x00010002;cpu.d_regs[1].l=0x00030004;
 ql_test_set_pc(&cpu,0x100,0x2700);assert(m68k_run_chunk(&cpu,1,1)==1);
 assert(send(0,0,0,0,0)==32);assert(send(1,0,0,0,0)==32);
 execute(0x33fc,7,0x30004,2);assert(!send(0,0,0,0,0));
 execute(0x33fc,5,0x28004,2);assert(!send(0,0,0,0,0));assert(send(0,0,0,128,0)==98304);assert(send(1,0,0,128,0)==98304);
 for(unsigned policy=0;policy<3;policy++)for(unsigned page=0;page<2;page++)send(page,64,policy,128,1);
 aj_video_request q={sizeof(q),0,0,0,0,0,0,frame,75,pixels,row};
 assert(!m68k_video_spans(&cpu,&q));assert(frame[8]==0);assert(m68k_video_ack(&cpu,0)==-1);
 /* Abandoned output must be resent rather than silently acknowledged. */
 assert(send(0,0,0,0,0)==98304);
 assert(!m68k_video_spans(&cpu,0));assert(send(0,0,0,0,0)==98304);
 puts("PASS: direct byte/word/long/identical/outside stores, both pages/screens, viewport/fit, pixel equality, continuation/final ACK, paused CPU, restart and reset");
 return 0;
}
