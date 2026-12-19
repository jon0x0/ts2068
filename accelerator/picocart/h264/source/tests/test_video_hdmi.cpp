// Decode every access unit; execute the generated HDMI PUSH bands independently.
#include <fstream>
#include <vector>
#include <cassert>
#include <iostream>
#define VIDEO_GENERIC 1
#include "../modules/video_h264.cpp"
int main(int argc,char **argv){
 assert(argc==7);std::ifstream f(argv[1],std::ios::binary),q(argv[2],std::ios::binary);
 std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)),{}),quant((std::istreambuf_iterator<char>(q)),{});
 assert(data.size()>32&&quant.size()==64);unsigned w=data[8]|unsigned(data[9])<<8,h=data[12]|unsigned(data[13])<<8,sp_addr=std::stoul(argv[5],nullptr,0),limit=std::stoul(argv[6]);
 uint8_t frame[12288]={},palette_out[64]={},input[4096]={};ac_call c={};c.event=AC_INIT;c.frame=frame;c.palette=palette_out;c.frame_bytes=12288;c.palette_bytes=64;c.input=input;c.input_bytes=4096;entry(nullptr,&c);c.event=AC_RUN;
 auto op=[&](unsigned n){input[1]=n;entry(nullptr,&c);assert(!broken);};
 input[1]=2;input[2]=72;memcpy(input+4,"PVC2",4);input[8]=w;input[9]=w>>8;input[10]=h;input[11]=h>>8;memcpy(input+12,quant.data(),64);entry(nullptr,&c);op(4);assert(configured&&hdmi_output);
 std::ofstream pixels(argv[3],std::ios::binary),bands(argv[4],std::ios::binary);unsigned count=0;size_t at=32;
 while(at<data.size()){
  unsigned n=data[at]|unsigned(data[at+1])<<8;at+=2;assert(n&&at+n<=data.size());
  while(n){unsigned take=n>4092?4092:n;input[1]=2;input[2]=take;input[3]=take>>8;memcpy(input+4,data.data()+at,take);entry(nullptr,&c);assert(!broken);at+=take;n-=take;}
  op(3);assert(serial==++count);
  if(count>limit)continue;std::vector<uint8_t> page(98304,0xff);
  for(unsigned band=0;band<18;band++){
   input[2]=3;input[3]=0;input[4]=band;input[5]=sp_addr;input[6]=sp_addr>>8;op(8);c.input_bytes=64;op(0);c.input_bytes=4096;
   bands.write((char*)frame,12288);unsigned pc=0,sp=0,hl=0,writes=0;
   auto word=[&](){unsigned v=frame[pc]|unsigned(frame[pc+1])<<8;pc+=2;return v;};
   assert(frame[pc++]==0x31);sp=word();
   while(pc<12288){unsigned code=frame[pc++];if(code==0x21)hl=word();else if(code==0xe5){assert(sp>=2&&sp<=16384);sp-=2;unsigned dest=(band/3)*16384+sp;page[dest]=hl;page[dest+1]=hl>>8;writes+=2;}else{assert(code==0xed&&frame[pc++]==0x7b&&word()==sp_addr);assert(frame[pc++]==0xc3&&word()==sp_addr+2);break;}}
   assert(writes==(band%3==2?10u:11u)*512&&pc<12288);
  }
  pixels.write((char*)page.data(),page.size());
 }
 std::cout<<count<<" HDMI frames decoded; "<<std::min(count,limit)<<" complete 512x192 RGB332 pages verified; heap "<<used<<" / "<<sizeof heap<<"\n";
}
