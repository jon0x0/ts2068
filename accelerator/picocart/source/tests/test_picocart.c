#include "coprocessor.h"
#include "accelerator_format.h"
#include "coprocessor_cart.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static uint8_t image[65536],request;
static uint32_t binding;
static void put32(uint8_t*p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=v>>(i*8);}
static unsigned wrap(uint8_t*out,const char*magic,const uint8_t*payload,unsigned n,uint32_t caps,uint32_t bind){
 memset(out,0,32);memcpy(out,magic,4);out[4]=1;out[6]=32;put32(out+8,caps);put32(out+12,n);put32(out+16,acc_fnv(payload,n));put32(out+20,bind);memcpy(out+32,payload,n);return n+32;
}
static void file(const char*name,const void*data,unsigned n){FILE*f=fopen(name,"wb");assert(f);assert(fwrite(data,1,n,f)==n);fclose(f);}
static void bind_cart(const char*name){
 memset(image,0,sizeof image);memcpy(image+0xb1f0,"MBPC",4);
 binding=acc_fnv(image,sizeof image);binding=(binding^0x30)*16777619u;binding=(binding^0x20)*16777619u;
 pc_bind(image,true,name);pc_poll();memcpy(image+0xb1f8,"MBSTART!",8);pc_poll();request=0;
 assert(image[0xb100]==0xc7&&image[0xb101]==1);
}
static uint8_t command(unsigned c){image[0xb110]=c;image[0xb113]=33;image[0xb111]=++request;pc_poll();assert(image[0xb104]==request);return image[0xb102];}
int main(void){
 mkdir("build/picocart-test",0700);assert(chdir("build/picocart-test")==0);
 uint8_t ref[]={'M','B','P','1',16,32,1,48,255},container[16384],old_frame[12288];
 memset(image,0,sizeof image);memcpy(image+0xb1f0,"MBPC",4);binding=acc_fnv(image,sizeof image);binding=(binding^0x30)*16777619u;binding=(binding^0x20)*16777619u;
 unsigned n=wrap(container,"APC1",ref,sizeof ref,1,binding);file("ONE.APC",container,n);
 bind_cart("ONE.DCK");assert(command(3)==2);assert(image[0xb105]==1);memcpy(old_frame,image+0x8000,sizeof old_frame);
 assert(image[0xb107]==15);
 for(unsigned row=0;row<192;row++){assert(image[0xb200+row*2]==0);assert(image[0xb201+row*2]==32);}
 assert(command(9)==2);assert(!memcmp(old_frame,image+0x8000,sizeof old_frame));
 assert(command(10)==2);
 for(unsigned row=0;row<192;row++){
  unsigned first=image[0xb200+row*2],length=image[0xb201+row*2];assert(length<=32);if(length)assert(first+length<=32);
  for(unsigned plane=0;plane<2;plane++)for(unsigned col=0;col<32;col++){
   unsigned at=plane*6144+row*32+col;
   if(col>=first&&col<first+length)old_frame[at]=image[0x8000+at];
  }
 }
 assert(!memcmp(old_frame,image+0x8000,sizeof old_frame));
 image[0xb116]=0;image[0xb117]=0xc7;assert(command(11)==0);assert(command(3)==2);
 static uint8_t saved_code[65536];memcpy(saved_code,image,sizeof image);
 assert(command(9)==2);assert(!memcmp(saved_code,image,0x4000));assert(!memcmp(saved_code+0x8000,image+0x8000,0x3000));
 assert(command(10)==2);assert(image[0]==0xf3);
 /* Rebind clears compiled mode, retained delta state and queued frames. */
 bind_cart("ONE.DCK");assert(command(3)==2);memcpy(old_frame,image+0x8000,sizeof old_frame);
 puts("Pipelined immutable stream, explicit present, delta spans and compiled negotiation: PASS");
 unsigned before_hot=image[0xb105];
 ref[6]=2;n=wrap(container,"APC1",ref,sizeof ref,1,binding);file("ONE.APC",container,n);
 pc_store_request();pc_poll();assert(image[0xb102]==2);assert(!memcmp(old_frame,image+0x8000,sizeof old_frame));assert(command(3)==2);assert(image[0xb105]==before_hot+1);
 uint8_t generation=image[0xb105];container[n-1]^=1;file("ONE.APC",container,n);pc_store_request();pc_poll();assert(command(3)==2);assert(image[0xb105]==generation);
 n=wrap(container,"AMB1",ref,sizeof ref,1,0);file("ONE.APC",container,n);pc_store_request();pc_poll();assert(command(3)==2);assert(image[0xb105]==generation);
 n=wrap(container,"APC1",ref,sizeof ref,1,binding^1);file("ONE.APC",container,n);pc_store_request();pc_poll();assert(command(3)==2);assert(image[0xb105]==generation);
 n=wrap(container,"APC1",ref,sizeof ref,16,binding);file("ONE.APC",container,n);pc_store_request();pc_poll();assert(command(3)==2);assert(image[0xb105]==generation);
 ref[6]=2;n=wrap(container,"APC1",ref,sizeof ref,1,binding);file("ONE.APC",container,n);bind_cart("ONE.DCK");
 ref[6]=1;n=wrap(container,"APC1",ref,sizeof ref,1,0);assert(command(1)==0);memcpy(image+0x8000,container,n);image[0xb114]=n;image[0xb115]=0;assert(command(5)==0);assert(command(2)==0);generation=image[0xb105];
 pc_store_request();pc_poll();assert(command(3)==2);assert(image[0xb105]==generation); // unchanged file does not replace explicit host upload
 bind_cart("NOFILE.DCK");assert(command(3)==3&&image[0xb103]==8);
 /* Generic TSPico upload over the same mapped-memory backend. */
 n=wrap(container,"APC1",ref,sizeof ref,1,0);assert(command(1)==0);memcpy(image+0x8000,container,n);image[0xb114]=n;image[0xb115]=n>>8;assert(command(5)==0);assert(command(2)==0);assert(command(3)==2);
 assert(command(1)==0);image[0xb114]=0xff;image[0xb115]=0xff;assert(command(5)==3&&image[0xb103]==6);assert(command(6)==0);
 assert(command(8)!=1);assert(!pc_started()&&image[0xb100]==0);for(unsigned i=0;i<8;i++)assert(image[0x8000+i]==0);
 memset(image+0xb100,0x55,128);pc_poll();assert(!pc_started());memcpy(image+0xb1f8,"MBSTART!",8);pc_poll();request=0;assert(pc_started());assert(command(3)==2);
 /* 16 KB envelope, transferred in eight separate chunks. */
 static uint8_t native[16352];memcpy(native,"MBNA",4);native[4]=native[5]=1;native[6]=(sizeof native-16)&255;native[7]=(sizeof native-16)>>8;native[16]=0x70;native[17]=0x47;put32(native+8,acc_fnv(native+16,sizeof native-16));
 n=wrap(container,"APC1",native,sizeof native,1,0);assert(n==16384);assert(command(1)==0);
 for(unsigned offset=0;offset<n;offset+=2048){memcpy(image+0x8000,container+offset,2048);image[0xb114]=0;image[0xb115]=8;assert(command(5)==0);}
 assert(command(2)==0);assert(command(7)!=1);assert(pc_take_detach());assert(!pc_take_detach());
 assert(chdir("..")==0);FILE*real=fopen("Terrain Flight Demo.dck","rb");assert(real);uint8_t header[9];assert(fread(header,1,9,real)==9);memset(image,255,sizeof image);assert(fread(image+0x8000,1,16384,real)==16384);fclose(real);
 pc_bind(image,true,"Terrain Flight Demo.dck");pc_poll();memcpy(image+0xb1f8,"MBSTART!",8);pc_poll();request=0;
 assert(command(3)==3&&image[0xb103]==4); // native accepted; desktop deliberately does not execute ARM
 puts("Real named .dck/.apc pair fingerprint and case-insensitive support lookup: PASS");
 puts("PicoCart pairing, deferred atomic activation, invalid/wrong-target/capability rejection, mapped uploads, 16 KB chunks and detach: PASS");
}
