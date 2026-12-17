#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ql_probe.h"
static unsigned char frame[12288],palette[64],input[64],image[49152];
static ac_services services;
static ac_call call;
extern void ql_debug(void);
static unsigned le32(unsigned at) {return frame[at]|((unsigned)frame[at+1]<<8)|((unsigned)frame[at+2]<<16)|((unsigned)frame[at+3]<<24);}
static void request(unsigned op) {input[1]=op;entry(&services,&call);if(op!=8 && op!=10 && op!=13 && op!=14 && op!=15 && op!=16 && op!=17 && op!=18) assert(frame[4]==0);}
static void run(unsigned batches) {for(unsigned i=0;i<batches;i++) {input[2]=0;input[3]=16;request(4);}}
static void key(unsigned code,unsigned mods) {
 memset(input+2,0,9);input[2+7-code/8]=1u<<(code&7);input[10]=mods;request(9);run(100);
 memset(input+2,0,9);request(9);run(100);
}
static void screen(const char *path) {
 FILE *f=fopen(path,"wb");assert(f);fputs("P6\n512 256\n255\n",f);
 for(unsigned top=0;top<256;top+=16) {
  input[2]=0;input[3]=top;input[4]=0;
  /* Colour operation permits first<=176: last bands use viewport offset. */
  if(top>176) {input[2]=top-176;input[3]=176;}
  request(6);
  for(unsigned i=0;i<8192;i++) {unsigned v=frame[64+i];unsigned char p[3]={(v&28)?255:0,(v&224)?255:0,(v&3)?255:0};fwrite(p,1,3,f);}
 }
 fclose(f);
}
static void check_four(void) {
 /* JS ROM's printed digit 4 at the TV-mode #1 channel origin, x=32,y=16.
  * Check the actual guest-rendered glyph, independent of the CPU registers. */
 static const unsigned expected[10]={0,0x00c,0x03c,0x0cc,0x30c,0x3ff,0x00c,0x00c,0,0};
 input[2]=0;input[3]=16;input[4]=0;request(6);
 for(unsigned y=0;y<10;y++) {
  unsigned bits=0;
  for(unsigned x=32;x<44;x++) bits=(bits<<1)|(frame[64+y*512+x]==255);
  assert(bits==expected[y]);
 }
}
int main(int argc,char **argv) {
 assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(image,1,49152,f)==49152);fclose(f);
 services.abi=2;services.size=sizeof(services);services.copy=memcpy;services.fill=memset;
 call.abi=2;call.size=sizeof(call);call.frame=frame;call.palette=palette;call.frame_bytes=sizeof(frame);call.palette_bytes=64;call.input=input;call.input_bytes=64;
 call.event=AC_INIT;entry(&services,&call);call.event=AC_RUN;
 request(1);
 for(unsigned at=0;at<49152;) {unsigned n=49152-at;if(n>56)n=56;input[2]=at;input[3]=at>>8;input[4]=n;memcpy(input+8,image+at,n);request(2);at+=n;}
 request(3);
 for(unsigned j=0;j<12;j++) {run(1000);request(0);printf("boot %u PC=%06x steps=%u halted=%u stopped=%u SP=%06x\n",j,le32(8),le32(16),frame[41],frame[40],le32(44));}
 screen("build/ql-start.ppm");
#ifdef QL_VIEW_TEST
 /* Compare Smart Fit against an unscaled crop of the real ROM boot screen. */
 static unsigned char boot[256][512];
 for(unsigned y=0;y<256;y+=16){
  input[2]=0;input[3]=y;input[4]=0;
  if(input[3]>176){input[2]=y-176;input[3]=176;}
  request(6);memcpy(boot[y],frame+64,8192);
 }
 unsigned upper=0,lower=0;
 for(unsigned y=0;y<64;y++){unsigned x=0;while(x<512&&boot[y][x]==boot[0][0])x++;if(x<512)break;upper++;}
 for(unsigned y=0;y<64;y++){unsigned x=0;while(x<512&&boot[255-y][x]==boot[0][0])x++;if(x<512)break;lower++;}
 assert(upper+lower>=64);
 unsigned crop=32;if(crop>upper)crop=upper;if(crop+lower<64)crop=64-lower;
 FILE *smart=fopen("build/ql-smartfit.rgb","wb");assert(smart);
 for(unsigned first=0;first<192;first+=16){
  input[2]=0;input[3]=3;input[4]=first;input[5]=16;request(18);
  assert(!memcmp(frame,boot[first+crop],8192));fwrite(frame,1,8192,smart);
 }
 fclose(smart);printf("PASS: real ROM boot Smart Fit preserves every glyph row (crop %u)\n",crop);
#endif
 key(0x3b,0);run(3000);screen("build/ql-basic.ppm");request(0);printf("basic PC=%06x time=%u commands=%u reads=%u\n",le32(8),le32(48),le32(56),le32(60));
 const unsigned char codes[]={0x1d,0x14,0x12,0x06,0x0e,0x36,0x09,0x25,0x09,0x30};
 for(unsigned i=0;i<sizeof(codes);i++)key(codes[i],i==7?4:0);
 run(1000);screen("build/ql-print.ppm");request(0);printf("final PC=%06x steps=%u halted=%u time=%u irq=%u keys=%u received=%u wait=%u commands=%u keyreads=%u\n",le32(8),le32(16),frame[41],le32(48),frame[52],frame[53],frame[54],frame[55],le32(56),le32(60));
 assert(!frame[41]);check_four();puts("PASS: ROM boot, F2, IPC typed PRINT 2+2, guest screen contains 4");
 input[2]=0;input[3]=1;request(10);
 static unsigned char colour_screen[15104];
 memcpy(colour_screen,frame,6144);memcpy(colour_screen+8192,frame+6144,6144);
 request(11);assert(le32(32)==1536);
 memcpy(colour_screen+6144,frame+64,768);memcpy(colour_screen+14336,frame+832,768);
 f=fopen("build/ql-mode7-screen.bin","wb");assert(f);fwrite(colour_screen,1,sizeof(colour_screen),f);fclose(f);
 static const unsigned digit4[10]={0,0x00c,0x03c,0x0cc,0x30c,0x3ff,0x00c,0x00c,0,0};
 for(unsigned y=12;y<20;y++) for(unsigned x=32;x<44;x++) {
  unsigned at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2),plane=((x>>3)&1)*8192;
  unsigned attr=colour_screen[plane+6144+(y/8)*32+x/16];
  unsigned colour=(colour_screen[plane+at+x/16]&(128>>(x&7)))?(attr&7):((attr>>3)&7);
  unsigned white=(digit4[y*4/3-16]>>(43-x))&1;
  assert(white?colour==7:(colour==0 || colour==2));
 }
 puts("PASS: mode 7 bitmap and both attribute planes contain QL output");
 input[2]=0;input[3]=1;request(13);
 for(unsigned y=12;y<20;y++) for(unsigned x=16;x<22;x++) {
  unsigned at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2),attr=frame[6144+at+x/8];
  unsigned colour=(frame[at+x/8]&(128>>(x&7)))?(attr&7):((attr>>3)&7);
  unsigned white=(digit4[y*4/3-16]>>(43-x*2))&1;
  assert(white?colour==7:(colour==0 || colour==2));
 }
 puts("PASS: native 256x192 ECM bitmap and 8x1 attributes preserve printed 4");
#ifdef QL_DIRTY_BUILD
 input[2]=0;input[3]=1;request(14);assert(!memcmp(palette,"QD01",4));
 for(unsigned i=4;i<28;i++)assert(palette[i]==255);
 request(14);for(unsigned i=4;i<28;i++)assert(palette[i]==0);
 request(15);for(unsigned i=4;i<28;i++)assert(palette[i]==255);
 request(11);request(15);for(unsigned i=4;i<28;i++)assert(palette[i]==0);
 request(3);input[2]=0;input[3]=1;request(15);for(unsigned i=4;i<28;i++)assert(palette[i]==255);
 request(15);for(unsigned i=4;i<28;i++)assert(palette[i]==0);
 unsigned full=0;
 for(unsigned n=0;n<64;n++){request(15);if(palette[4]){full++;for(unsigned i=4;i<28;i++)assert(palette[i]==255);}else for(unsigned i=4;i<28;i++)assert(palette[i]==0);}
 assert(full==1);puts("PASS: dirty first frame, static suppression, format/reset invalidation and periodic resynchronization");
#ifdef QL_TEST_HOOKS
 extern void ql_test_poke8(uint32_t,uint8_t);
 for(unsigned y=0;y<10;y++)ql_test_poke8(0x20000+y*128,255);
 request(15);assert(palette[4]==255);for(unsigned i=5;i<28;i++)assert(palette[i]==0);
 for(unsigned i=0;i<12288;i++)assert(frame[i]==0);
 request(15);for(unsigned i=4;i<28;i++)assert(palette[i]==0);
 request(3);input[2]=0;input[3]=1;request(14);request(14);
 ql_test_poke8(0x20000,255);ql_test_poke8(0x20002,255);
 request(14);assert(palette[4]==1);for(unsigned i=5;i<28;i++)assert(palette[i]==0);
 for(unsigned i=0;i<6144;i++)assert(frame[i]==0);
 request(14);for(unsigned i=4;i<28;i++)assert(palette[i]==0);
 puts("PASS: attribute-only ECM row and mode 7 cell changes are transferred");
#endif
#endif
#ifdef QL_PUSH_BUILD
 input[2]=0;input[3]=1;request(17);assert(!memcmp(palette,"QP01",4));
 for(unsigned i=28;i<31;i++)assert(palette[i]==255);
 static unsigned char push_attributes[1536];
 request(11);memcpy(push_attributes,frame+64,1536);request(16);assert(!memcmp(frame,push_attributes,1536));
 request(17);for(unsigned i=28;i<31;i++)assert(palette[i]==0);
 request(3);input[2]=0;input[3]=1;request(17);for(unsigned i=28;i<31;i++)assert(palette[i]==255);
 request(17);for(unsigned i=28;i<31;i++)assert(palette[i]==0);
 unsigned resyncs=0;for(unsigned n=0;n<64;n++){request(17);if(palette[28]){resyncs++;for(unsigned i=28;i<31;i++)assert(palette[i]==255);}else for(unsigned i=28;i<31;i++)assert(palette[i]==0);}assert(resyncs==1);
#ifdef QL_TEST_HOOKS
 extern void ql_test_poke8(uint32_t,uint8_t);
 for(unsigned y=0;y<10;y++)ql_test_poke8(0x20000+y*128,255);
 request(17);assert(palette[28]==1 && !palette[29] && !palette[30]);
 for(unsigned i=0;i<12288;i++)assert(frame[i]==0);
 request(17);for(unsigned i=28;i<31;i++)assert(palette[i]==0);
#endif
 puts("PASS: PUSH raw attributes, static suppression, reset, periodic refresh and attribute-only changes");
#endif
#ifdef QL_VIEW_TEST
 extern void ql_test_poke8(uint32_t,uint8_t);
 request(3);ql_test_poke8(0x18063,8);
 for(unsigned y=0;y<256;y++)for(unsigned cell=0;cell<64;cell++){
  unsigned v=(cell+y)&7;
  ql_test_poke8(0x20000+y*128+cell*2,(v&4)?170:0);
  ql_test_poke8(0x20001+y*128+cell*2,(v&3)*85);
 }
 for(unsigned fit=0;fit<4;fit++)for(unsigned top=0;top<=64;top+=64)for(unsigned first=0;first<192;first+=16){
  input[2]=top;input[3]=fit;input[4]=first;input[5]=16;request(18);
  for(unsigned y=0;y<16;y++)for(unsigned x=0;x<512;x++){
   unsigned outy=first+y,sy=fit>=2?(outy*4+2)/3:fit?outy*4/3:top+outy,v=(x/8+sy)&7;
   unsigned expected=((v&4)?224:0)|((v&2)?28:0)|((v&1)?3:0);
   assert(frame[y*512+x]==expected);
  }
 }
 input[4]=191;input[5]=2;request(18);assert(frame[4]==1);
 input[4]=0;input[5]=25;request(18);assert(frame[4]==1);
 request(3);
 for(unsigned x=0;x<128;x++)ql_test_poke8(0x20000+3*128+x,255);
 input[2]=0;input[3]=1;request(8);for(unsigned x=0;x<32;x++)assert(frame[512+x]==0);
 input[3]=2;request(8);for(unsigned x=0;x<32;x++)assert(frame[512+x]==255);
 input[2]=64;input[3]=0;request(8);for(unsigned x=0;x<12288;x++)assert(frame[x]==0);
 /* Move a 10-row white block cursor over coloured paper through every
  * vertical alignment. No output row may acquire a colour from its neighbour. */
 ql_test_poke8(0x18063,8);
 for(unsigned start=0;start<=246;start++){
  for(unsigned y=0;y<256;y++){
   unsigned v=(y>=start && y<start+10)?7:2;
   ql_test_poke8(0x20000+y*128,(v&4)?170:0);
   ql_test_poke8(0x20001+y*128,(v&3)*85);
  }
  unsigned count=0;
  for(unsigned first=0;first<192;first+=24){
   input[2]=0;input[3]=2;input[4]=first;input[5]=24;request(18);
   for(unsigned y=0;y<24;y++){
    unsigned sy=((first+y)*4+2)/3,white=sy>=start&&sy<start+10;
    assert(frame[y*512]==(white?255:28));count+=white;
   }
  }
  assert(count==7||count==8);
 }
 puts("PASS: RGB9 colours/strips/viewports, bounds and centre-sampled cursor geometry at all 247 alignments");
#endif
 ql_debug();f=fopen("build/ql-ram.bin","wb");for(unsigned at=0x20000;at<0x40000;at+=64) {input[2]=at;input[3]=at>>8;input[4]=at>>16;input[6]=64;request(7);fwrite(frame+64,1,64,f);}fclose(f);
 return 0;
}
