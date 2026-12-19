// Actual decoder rewind/cache, publication, clock wrap, and intra-only checks.
#include <fstream>
#include <vector>
#include <cassert>
#include <iostream>
#define VIDEO_GENERIC 1
#include "../modules/video_h264.cpp"
static uint32_t fake_time;static uint32_t time_now(){return fake_time;}
int main(int argc,char **argv){
 assert(argc==3||argc==4);std::ifstream f(argv[1],std::ios::binary),p(argv[2],std::ios::binary);
 std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)),{}),pal((std::istreambuf_iterator<char>(p)),{});
 assert(data.size()>32&&pal.size()==64);unsigned w=data[8]|unsigned(data[9])<<8,h=data[12]|unsigned(data[13])<<8;
 uint8_t pixels[12288]={},outpal[64]={},input[4096]={};ac_services services={};services.micros=time_now;
 ac_call call={};call.event=AC_INIT;call.frame=pixels;call.palette=outpal;call.frame_bytes=12288;call.palette_bytes=64;call.input=input;call.input_bytes=4096;entry(&services,&call);call.event=AC_RUN;
 auto op=[&](unsigned n){input[1]=n;entry(&services,&call);};
 auto configure=[&](){op(1);input[1]=2;input[2]=72;input[3]=0;memcpy(input+4,"PVC1",4);input[8]=w;input[9]=w>>8;input[10]=h;input[11]=h>>8;memcpy(input+12,pal.data(),64);entry(&services,&call);op(4);assert(configured&&!broken&&used==0);};
 std::vector<uint8_t> reference;unsigned peak=0;
 for(unsigned pass=0;pass<2;pass++){
  configure();assert(palette_cache_valid);fake_time=0xffff0000u;op(6);uint32_t seconds;memcpy(&seconds,pixels+8,4);assert(pixels[6]=='T'&&pixels[7]=='M'&&seconds==0);fake_time+=1500000u;op(6);memcpy(&seconds,pixels+8,4);assert(seconds==1);
  op(7);memcpy(&seconds,pixels+8,4);assert(seconds==1500&&pixels[7]=='m');
  size_t at=32;unsigned frames=0;
  while(at<data.size()&&frames<24){unsigned n=data[at]|unsigned(data[at+1])<<8;at+=2;assert(n&&n<=16384&&at+n<=data.size());
   while(n){unsigned take=n>4092?4092:n;input[1]=2;input[2]=take;input[3]=take>>8;memcpy(input+4,data.data()+at,take);entry(&services,&call);at+=take;n-=take;}
   op(3);
   if(argc==4&&broken){assert(frames>0);assert(decoder->lastStatus()==Decoder::Status::kUnsupported);std::cout<<"Intra-only mode rejects P slices before allocating a reference: PASS\n";return 0;}
   assert(!broken&&serial==frames+1);call.input_bytes=64;op(0);call.input_bytes=4096;
   assert(!memcmp(pixels,first_pixels,16));
   if(!pass)reference.insert(reference.end(),pixels,pixels+12288);else assert(!memcmp(pixels,reference.data()+frames*12288,12288));frames++;
  }
  assert(frames);if(!pass)peak=used;else assert(used==peak);assert(used<=sizeof heap);
 }
 assert(argc==3);std::cout<<"Actual decoder replay/cache, first scanline publication, clock wrap and bounded pool: PASS ("<<peak<<" bytes)\n";
}
