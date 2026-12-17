#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ql_probe.h"

static unsigned char frame[12288],palette[64],input[64],image[49152];
static ac_services services;
static ac_call call;
static unsigned ticks;
static uint32_t fake_micros(void) {ticks+=1000;return ticks;}
static unsigned le32(unsigned at) {
    return frame[at]|((unsigned)frame[at+1]<<8)|((unsigned)frame[at+2]<<16)|((unsigned)frame[at+3]<<24);
}
static void request(unsigned op) {input[1]=(unsigned char)op;entry(&services,&call);assert(!memcmp(frame,"QLP1",4));}
static void begin(void) {
    memset(input,0,64);request(QL_ROM_BEGIN);assert(frame[4]==QL_OK);
    for(unsigned at=0;at<49152;) {
        unsigned count=49152-at;if(count>56)count=56;
        input[2]=at;input[3]=at>>8;input[4]=count;memcpy(input+8,image+at,count);
        request(QL_ROM_DATA);assert(frame[4]==QL_OK);at+=count;
    }
    request(QL_RESET);assert(frame[4]==QL_OK && frame[6]);
}
static void peek(unsigned address,unsigned length) {
    input[2]=address;input[3]=address>>8;input[4]=address>>16;input[6]=length;request(QL_PEEK);
    assert(frame[4]==QL_OK && le32(32)==length);
}
static void run(unsigned limit) {input[2]=limit;input[3]=limit>>8;request(QL_RUN);assert(frame[4]==QL_OK);}
static void store32(unsigned at,unsigned value) {
    for(unsigned i=0;i<4;i++)image[at+i]=value>>(24-i*8);
}
int main(void) {
    services.abi=2;services.size=sizeof(services);services.copy=memcpy;services.fill=memset;
    call.abi=2;call.size=sizeof(call);call.frame=frame;call.palette=palette;
    call.frame_bytes=sizeof(frame);call.palette_bytes=sizeof(palette);call.input=input;call.input_bytes=64;
    call.event=AC_INIT;entry(&services,&call);assert(frame[6]==0 && le32(28)==0);
    call.event=AC_RUN;request(QL_RESET);assert(frame[4]==QL_NOT_READY);
    input[2]=1;input[4]=56;request(QL_ROM_DATA);assert(frame[4]==QL_BAD_RANGE);
    input[2]=0;input[4]=57;request(QL_ROM_DATA);assert(frame[4]==QL_BAD_PACKET);
    /* SSP=$3fffc PC=$100. MOVEQ, MOVEA, MOVE.W, ADDQ, BRA. */
    const unsigned char program[]={0x70,0,0x20,0x7c,0,2,0,0,0x30,0xbc,0x55,0xaa,0x52,0x80,0x60,0xfc};
    store32(0,0x3fffc);store32(4,0x100);memcpy(image+0x100,program,sizeof(program));
    begin();assert(le32(8)==0x100 && le32(44)==0x3fffc);
    run(4);assert(le32(12)==1 && le32(20)==4 && le32(16)==4);
    run(4);assert(le32(12)==3 && le32(16)==8); /* state survives calls */
    peek(0x20000,2);assert(frame[64]==0x55 && frame[65]==0xaa);
    peek(0x120000,2);assert(frame[64]==0x55 && frame[65]==0xaa); /* 20-bit bus */
    peek(0xc000,1);assert(frame[64]==0xff);
    input[2]=0;input[3]=0;request(QL_RUN);assert(frame[4]==QL_BAD_RANGE);
    input[2]=1;input[3]=16;request(QL_RUN);assert(frame[4]==QL_BAD_RANGE);
    input[2]=64;input[3]=0;input[4]=0;request(QL_MONO);assert(frame[4]==QL_OK && le32(32)==6144);
    input[2]=65;request(QL_MONO);assert(frame[4]==QL_BAD_RANGE);
    input[2]=0;input[3]=177;request(QL_COLOUR);assert(frame[4]==QL_BAD_RANGE);
    /* First mode-4 group is 55AA: alternating red and green. */
    input[2]=input[3]=input[4]=0;request(QL_COLOUR);assert(frame[4]==QL_OK && le32(32)==8192);
    assert(frame[64]==28 && frame[65]==224);
    request(QL_MONO);assert(frame[64]==0xf0); /* four lit paired pixels */
    services.micros=fake_micros;ticks=0xfffff000u;run(4096);
    assert(le32(20)==32 && le32(24)==3000); /* deadline and clock wrap */
    services.micros=0;
    /* Mode 8: flash begins on the first green pixel and extends to line end. */
    const unsigned char mode8[]={0x33,0xfc,0xc0,0,0,2,0,0,
        0x13,0xfc,0,8,0,1,0x80,0x63,0x4e,0x72,0x27,0};
    memcpy(image+0x100,mode8,sizeof(mode8));begin();run(3);
    input[2]=input[3]=input[4]=0;request(QL_COLOUR);
    assert(frame[64]==224 && frame[65]==224 && frame[66]==0);
    input[4]=1;request(QL_COLOUR);assert(frame[66]==224 && frame[64+511]==224);
    /* Second screen selected by bit 7, independently of the first screen. */
    const unsigned char second[]={0x33,0xfc,0xff,0xff,0,2,0x80,0,
        0x13,0xfc,0,0x80,0,1,0x80,0x63,0x4e,0x72,0x27,0};
    memcpy(image+0x100,second,sizeof(second));begin();run(3);
    input[2]=input[3]=input[4]=0;request(QL_COLOUR);assert(frame[64]==255 && frame[71]==255 && frame[72]==0);
    /* Illegal opcode must vector to a real handler, preserving exception semantics. */
    store32(16,0x200);image[0x100]=0x4a;image[0x101]=0xfc;
    image[0x200]=0x70;image[0x201]=42;image[0x202]=0x60;image[0x203]=0xfe;
    begin();run(2);assert(le32(12)==42 && le32(8)==0x202);
    /* ROM writes are ignored; stack and RAM boundaries remain separate. */
    const unsigned char write_rom[]={0x13,0xfc,0,0x99,0,0,0,0,0x4e,0x72,0x27,0};
    memcpy(image+0x100,write_rom,sizeof(write_rom));begin();run(2);assert(frame[40]);
    peek(0,4);assert(frame[64]==0 && frame[65]==3 && frame[66]==0xff && frame[67]==0xfc);
    call.input_bytes=1;request(QL_STATUS);assert(frame[4]==QL_BAD_PACKET);call.input_bytes=64;
    input[1]=255;entry(&services,&call);assert(frame[4]==QL_BAD_PACKET);
    puts("PASS: ABI entry, ROM streaming, reset, real CPU execution, persistent state, exceptions, STOP, memory map, video and packet bounds");
    return 0;
}
