#include <cassert>
#include <fstream>
#include <iostream>
#include <vector>
#define VIDEO_GENERIC 1
#include "../modules/video_h264.cpp"
static std::vector<uint8_t> read(const char *name){std::ifstream f(name,std::ios::binary);return {(std::istreambuf_iterator<char>(f)),{}};}
int main(int argc,char **argv){
 assert(argc==4);auto data=read(argv[1]),ecm=read(argv[2]),quant=read(argv[3]);assert(ecm.size()==64&&quant.size()==64&&data.size()>34);
 uint8_t output[12288]={},pal[64]={},input[4096]={};ac_call c={};c.event=AC_INIT;c.frame=output;c.frame_bytes=12288;c.palette=pal;c.palette_bytes=64;c.input=input;c.input_bytes=4096;entry(nullptr,&c);c.event=AC_RUN;
 auto op=[&](unsigned n){input[1]=n;entry(nullptr,&c);};std::vector<uint8_t> reference;unsigned pool=0;
 for(unsigned pass=0;pass<3;pass++){
  op(1);input[1]=2;input[2]=72;input[3]=0;memcpy(input+4,pass==1?"PVC2":"PVC1",4);input[8]=data[8];input[9]=data[9];input[10]=data[12];input[11]=data[13];memcpy(input+12,pass==1?quant.data():ecm.data(),64);entry(nullptr,&c);op(4);assert(configured&&!broken);
  unsigned n=data[32]|unsigned(data[33])<<8;size_t at=34;assert(at+n<=data.size());while(n){unsigned take=n>4092?4092:n;input[1]=2;input[2]=take;input[3]=take>>8;memcpy(input+4,data.data()+at,take);entry(nullptr,&c);at+=take;n-=take;}op(3);assert(!broken&&serial==1&&used<=sizeof heap);
  if(pass==1){input[2]=3;input[3]=0;input[4]=0;input[5]=0;input[6]=0xc0;op(8);assert(!broken);c.input_bytes=64;op(0);c.input_bytes=4096;assert(output[0]==0x31);input[4]=18;op(8);assert(broken);}
  else{c.input_bytes=64;op(0);c.input_bytes=4096;assert(!broken);if(!pass){reference.assign(output,output+12288);pool=used;}else{assert(used==pool&&!memcmp(output,reference.data(),12288));}}
 }
 std::cout<<"ECM -> HDMI -> ECM, palette-cache rebuild, invalid-band rejection and recovery: PASS\n";
}
