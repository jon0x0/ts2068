#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include "qsound.inc"
static void write_reg(unsigned r,unsigned v){
 qs_write(0xc2000,r);qs_write(0xc2002,15);qs_write(0xc2002,10);
 qs_write(0xc2000,v);qs_write(0xc2002,14);qs_write(0xc2002,10);
}
int main(void){
 qs_reset();
 assert(qs_read(0xc0000)==0x4a&&qs_read(0xc0001)==0xfb&&qs_read(0xc0003)==1);
 assert(qs_read(0xc0007)==12&&qs_read(0xc000c)==0x70&&qs_read(0xc000e)==0x4e&&qs_read(0xc000f)==0x75);
 /* Bruce Lee's initialization and write sequence, from its unpacked code. */
 qs_write(0xc2001,0);qs_write(0xc2000,255);qs_write(0xc2001,4);
 qs_write(0xc2003,0);qs_write(0xc2002,255);qs_write(0xc2003,4);
 for(unsigned r=0;r<16;r++){write_reg(r,255);assert(qs_regs[r]==qs_masks[r]);}
 assert(qs_active);unsigned generation=qs_envelope;
 write_reg(13,15);assert(qs_envelope==generation+1);
 qs_write(0xc2002,10);assert(qs_envelope==generation+1);
 /* Address latch rejects upper bits; register readback respects DDR. */
 qs_write(0xc2000,0xff);qs_write(0xc2002,15);qs_write(0xc2002,10);
 qs_write(0xc2000,0);qs_write(0xc2002,14);qs_write(0xc2002,10);
 assert(qs_regs[15]==255);
 qs_write(0xc2000,8);qs_write(0xc2002,15);qs_write(0xc2002,10);
 qs_write(0xc2001,0);qs_write(0xc2000,0);qs_write(0xc2001,4);
 qs_write(0xc2002,11);assert(qs_read(0xc2000)==31);
 for(unsigned p=0;p<4096;p++){unsigned expected=((p?p:1)*2353+500)/1000;if(expected>4095)expected=4095;assert(qs_period(p,4095)==expected);}
 assert(qs_period(31,31)==31&&qs_period(65535,65535)==65535);
 qs_reset();assert(!qs_active&&!qs_envelope);
 puts("PASS: Bruce Lee QSound PIA sequence, masks, readback, envelope strobes, reset and 4096 tone periods");
}
