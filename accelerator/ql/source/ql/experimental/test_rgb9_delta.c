/* Native functional regression for cached double-buffered Mode 9. */
#define main media_suite_main
#include "../test_media.c"
#undef main
extern void ql_test_poke8(uint32_t,uint8_t);
extern uint8_t ql_test_peek8(uint32_t);
static uint8_t pages[2][98304];
static unsigned delta(unsigned page,unsigned force,unsigned top,unsigned fit){
 unsigned first=0,written=0;
 do{
  input[2]=top;input[3]=fit;input[4]=first;input[5]=page;input[6]=force;request(29);
  assert(!memcmp(frame,"Q9D1",4));unsigned n=frame[4],next=frame[5];assert(n<=23&&next>first&&next<=192);
  for(unsigned k=0;k<n;k++){unsigned at=64+k*513,y=frame[at];assert(y>=first&&y<next);memcpy(pages[page]+y*512,frame+at+1,512);written+=512;}
  first=next;
 }while(first<192);
 return written;
}
static unsigned tiles(unsigned page,unsigned force,unsigned top,unsigned fit){
 unsigned first=0,written=0;
 do{
  input[2]=top;input[3]=fit;input[4]=first;input[5]=first>>8;input[6]=page;input[7]=force;request(30);
  assert(!memcmp(frame,"Q9T1",4));unsigned n=frame[4],next=frame[5]|frame[6]<<8;assert(n<=94&&next>first&&next<=768);
  for(unsigned k=0,at=64;k<n;k++){unsigned y=frame[at],col=frame[at+1]&3,run=1+(frame[at+1]>>2);assert(y<192&&col+run<=4);assert(y*4+col>=first&&y*4+col+run<=next);memcpy(pages[page]+y*512+col*128,frame+at+2,run*128);written+=run*128;at+=2+run*128;}
  first=next;
 }while(first<768);
 return written;
}
static void compare(unsigned page,unsigned top,unsigned fit){
 /* Independent raw renderer remains the reference, with no history effects. */
 for(unsigned first=0;first<192;first+=16){
  input[2]=top;input[3]=fit;input[4]=first;input[5]=16;request(18);
  assert(!memcmp(pages[page]+first*512,frame,8192));
 }
}
int main(void){
 services.legacy.abi=2;services.legacy.size=sizeof services;services.legacy.copy=memcpy;services.legacy.fill=memset;services.query=query;
 call=(ac_call){.abi=2,.size=sizeof call,.event=AC_INIT,.frame=frame,.palette=palette,.frame_bytes=12288,.palette_bytes=64,.input=input,.input_bytes=64};entry(&services.legacy,&call);call.event=AC_RUN;
 FILE *f=fopen("build/js.rom","rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
 request(1);for(unsigned at=0;at<sizeof rom;){unsigned n=sizeof rom-at;if(n>56)n=56;input[2]=at;input[3]=at>>8;input[4]=n;memcpy(input+8,rom+at,n);request(2);at+=n;}request(3);
 for(unsigned i=0;i<65536;i++)ql_test_poke8(0x20000+i,(i*13+(i>>8))&255);
 for(unsigned mode=0;mode<2;mode++){
  ql_test_poke8(0x18063,mode?8:0);
  assert(delta(0,1,0,2)==98304);assert(delta(1,1,0,2)==98304);compare(0,0,2);compare(1,0,2);
  assert(tiles(0,1,0,2)==98304);assert(tiles(1,1,0,2)==98304);compare(0,0,2);compare(1,0,2);
  assert(tiles(0,0,0,2)==512);assert(tiles(1,0,0,2)==512);
  unsigned tile_at=0x20000+70*128+70;ql_test_poke8(tile_at,ql_test_peek8(tile_at)^255);
  assert(tiles(0,0,0,2)<=640);assert(tiles(1,0,0,2)<=640);compare(0,0,2);compare(1,0,2);
  assert(delta(0,0,0,2)==98304);assert(delta(1,0,0,2)==98304);
  assert(delta(0,0,0,2)==512);assert(delta(1,0,0,2)==512);
  unsigned a=0x20000+70*128+20;ql_test_poke8(a,ql_test_peek8(a)^255);
  unsigned small0=delta(0,0,0,2),small1=delta(1,0,0,2);assert(small0<=1024&&small1<=1024);compare(0,0,2);compare(1,0,2);
  assert(delta(0,0,8,0)==98304);compare(0,8,0);
  assert(delta(1,0,64,0)==98304);compare(1,64,0);
  ql_test_poke8(0x18063,(mode?8:0)|128);assert(delta(0,0,8,0)==98304);compare(0,8,0);
  assert(delta(0,0,0,3)==98304);compare(0,0,3);
  input[2]=0;input[3]=2;request(10);assert(delta(0,0,0,3)==98304);compare(0,0,3);
 }
 /* Exhaustive independent source-byte oracle for both fast decoders. */
 static const unsigned rgb[8]={0,3,28,31,224,227,252,255};
 for(unsigned mode=0;mode<2;mode++){
  ql_test_poke8(0x18063,mode?8:0);
  for(unsigned pair=0;pair<65536;pair++){
   unsigned a=pair>>8,b=pair&255;ql_test_poke8(0x20000,a);ql_test_poke8(0x20001,b);
   input[2]=input[3]=input[4]=0;input[5]=1;request(18);
   for(unsigned x=0;x<8;x++){
    unsigned shift=mode?6-(x/2)*2:7-x;
    unsigned colour=mode?(((a>>shift)&2)<<1)|((b>>shift)&3):(((a>>shift)&1)<<2)|(((b>>shift)&1)<<1)|(((a>>shift)&1)&((b>>shift)&1));
    assert(frame[x]==rgb[colour]);
   }
  }
 }
 puts("PASS: all 65536 source-byte pairs in each of Mode 4 and Mode 8 match the independent pixel oracle");
 puts("PASS: Mode 4/8, both display pages, unchanged frames, changed rows, alternate screen, viewport/fit/Smart Fit, backend invalidation; all pixels match raw renderer");
 puts("Mode 9 bytes: first page 98304, unchanged page 512, one changed source row <=1024");
 return 0;
}
