#include <fstream>
#include <iostream>
#include <vector>
#define VIDEO_GENERIC 1
#include "../modules/video_h264.cpp"
static uint8_t image[65536];static volatile uint8_t *memory=image;
static bool frame_published;static uint16_t compiled_sp_addr;
#define CP_PUSH_ATTRIBUTES 1
#define M 0xb100
#include "../build/video-runtime/firmware/romemu/compiled_frame.inc"
int main(int argc,char **argv){
 if(argc!=4&&argc!=6)return 2;
 std::ifstream f(argv[1],std::ios::binary),p(argv[2],std::ios::binary);
 std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)),{}),pal((std::istreambuf_iterator<char>(p)),{});
 if(data.size()<32||memcmp(data.data(),"PCV1",4)||pal.size()!=64)return 3;
 unsigned width=data[8]|unsigned(data[9])<<8,height=data[12]|unsigned(data[13])<<8;
 std::ofstream out(argv[3],std::ios::binary),pushes;
 if(argc==6){std::ifstream sy(argv[4]);std::string line;while(std::getline(sy,line)){if(line.find("compiled_sp\t")==0){compiled_sp_addr=std::stoul(line.substr(line.find("0C")),nullptr,16);break;}}if(!compiled_sp_addr)return 10;pushes.open(argv[5],std::ios::binary);unsigned display_height=width==256&&height==96?192:height;compiled_top=(192-display_height)/2;compiled_bottom=(192+display_height)/2;}
 uint8_t frame[12288]={},palette_out[64],input[4096]={};
 ac_call c={};c.event=AC_INIT;c.frame=frame;c.palette=palette_out;c.frame_bytes=12288;c.palette_bytes=64;c.input=input;c.input_bytes=4096;entry(nullptr,&c);c.event=AC_RUN;
 input[1]=2;input[2]=72;input[3]=0;memcpy(input+4,"PVC1",4);input[8]=width;input[9]=width>>8;input[10]=height;input[11]=height>>8;memcpy(input+12,pal.data(),64);entry(nullptr,&c);input[1]=4;entry(nullptr,&c);
 if(broken||!configured||memcmp(palette_out,pal.data(),64))return 11;
 size_t pos=32;unsigned frames=0;
 while(pos<data.size()){
  if(data.size()-pos<2)return 4;
  unsigned len=data[pos]|unsigned(data[pos+1])<<8;pos+=2;if(!len||len>16384||len>data.size()-pos)return 5;
  while(len){unsigned n=len>4092?4092:len;input[1]=2;input[2]=n;input[3]=n>>8;memcpy(input+4,data.data()+pos,n);entry(nullptr,&c);pos+=n;len-=n;}
  input[1]=3;entry(nullptr,&c);if(broken){std::cerr<<"decode failed at "<<frames<<" heap "<<used<<"\n";return 6;}
  input[1]=0;c.input_bytes=64;entry(nullptr,&c);c.input_bytes=4096;
  if(!frames)out.write((char*)palette_out,64);out.write((char*)frame,12288);frames++;
  if(pushes.is_open()){compile_frame(frame);pushes.write((char*)image,65536);frame_published=true;}
 }
 std::cout<<frames<<" generic-service ECM frames; heap "<<used<<" / "<<sizeof heap<<" bytes\n";return 0;
}
