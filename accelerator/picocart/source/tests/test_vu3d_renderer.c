#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../modules/vu3d_accel.c"
static uint32_t tick(void){return 0;}
static ac_services services={2,sizeof(ac_services),tick,memcpy,memset,memcmp,sinf,cosf,tanf,expf,sqrtf,floorf,fabsf,fminf,fmaxf,ceilf};
static uint8_t output[12288],pal[64],input[64];
static ac_call call={2,sizeof(ac_call),AC_INIT,output,pal,sizeof output,sizeof pal,16,16,input,sizeof input,0,0,0};
static void put(unsigned at,int value){model[at]=value;model[at+1]=value>>8;}
static unsigned ink(void){unsigned n=0;for(unsigned i=0;i<6144;i++)n+=__builtin_popcount(output[i]);return n;}
static void scene(int mode){
 entry(&services,&call);call.event=AC_RUN;
 memset(model,0,sizeof model);put(0,18); // 4 vertices
 int p[4][3]={{-20,-20,0},{-20,20,0},{20,20,0},{20,-20,0}};
 for(int i=0;i<4;i++)for(int j=0;j<3;j++)put(2+i*6+j*2,p[i][j]);
 put(1824,1);put(1826,4);for(int i=0;i<4;i++)put(1828+i*2,i);
 // A coefficient of 127 is the maximum positive original fixed-point unit.
 model[3900]=model[3904]=model[3908]=127;put(3911,192);
 model[3913]=128;model[3914]=104;model[3915]=3;model[3916]=mode;
 input[1]=2;entry(&services,&call);
}
int main(void){
 texture_mode=2;
 for(int level=0;level<=64;level++){unsigned n=0;for(int y=0;y<8;y++)for(int x=0;x<8;x++)n+=shade_pixel(x,y,level);assert(n==(unsigned)level);}
 static const unsigned expected[9]={0,2,8,16,32,48,56,62,64};texture_mode=3;
 for(int level=0;level<9;level++){unsigned n=0;for(int y=0;y<8;y++)for(int x=0;x<8;x++)n+=shade_pixel(x,y,level*8);assert(n==expected[level]);}
 scene(0);assert(ink()>200&&ink()<600);assert(!(output[addr(128,104)]&(128>>(128&7))));
 scene(1);assert(ink()>200&&ink()<600); // Hidden line has no filled interior.
 scene(2);assert(ink()>3000);assert(output[addr(128,104)]||output[addr(129,104)]);
 // Standard ECM is an ordinary dithered bitmap with Spectrum ink/paper
 // attributes per scanline, not ULA+ palette-bank indices.
 for(unsigned colour=0;colour<8;colour++){
  model[3917]=colour+1;input[1]=2;entry(&services,&call);
  for(unsigned y=TOP;y<BOTTOM;y++)for(unsigned x=0;x<256;x+=8)assert(output[6144+addr(x,y)]==colour);
 }
 model[3917]=0;entry(&services,&call);
 uint8_t bayer_image[6144];memcpy(bayer_image,output,6144);unsigned shaded_ink=ink();
 scene(3);assert(ink()>2000);assert(memcmp(bayer_image,output,6144));
 scene(4);assert(ink()>=shaded_ink);assert(memcmp(bayer_image,output,6144));
 // Four gray values across ECM cells, with exactly two palette endpoints
 // per 8x1 cell. No framebuffer allocation beyond the depth/colour union.
 texture_mode=5;levels=4;
 for(unsigned i=0;i<W*(BOTTOM-TOP);i++)depth[i].bits=(i%W)/64;
 pack_gray(output);
 unsigned usedLevels=0;
 for(int y=TOP;y<BOTTOM;y++)for(int x=0;x<W;x++){
  unsigned a=output[6144+addr(x,y)],v=(output[addr(x,y)]&(128>>(x&7)))?(a&7):((a>>3)&7);
  assert(v==(unsigned)x/64);assert(!(a&0xc0));usedLevels|=1u<<v;
 }
 assert(usedLevels==15);
 // The fast cell encodings must match exhaustive two-endpoint fitting,
 // including its lexicographic ties, for uniform, two-tone and mixed cells.
 for(int n=4;n<=8;n+=4){levels=n;unsigned seed=17;
  for(unsigned i=0;i<W*(BOTTOM-TOP);i++){seed=seed*1664525u+1013904223u;depth[i].bits=(i/8%3==0)?(i/8%n):(i/8%3==1)?((i&1)?0:n-1):(seed>>24)%n;}
  pack_gray(output);
  for(int y=TOP;y<BOTTOM;y++)for(int x=0;x<W;x+=8){unsigned count[8]={0},at=(y-TOP)*W+x;
   for(int k=0;k<8;k++)count[depth[at+k].bits&7]++;
   unsigned best=~0u,lo=0,hi=0;
   for(unsigned a=0;a<(unsigned)n;a++)for(unsigned b=a;b<(unsigned)n;b++){
    unsigned error=0;for(int c=0;c<n;c++){int da=c-a,db=c-b;error+=count[c]*min(da*da,db*db);}
    if(error<best){best=error;lo=a;hi=b;}
   }
   unsigned bits=0;for(int k=0;k<8;k++){int c=depth[at+k].bits&7,dl=c-lo,dh=c-hi;bits=(bits<<1)|(dh*dh<dl*dl);}
   assert(output[addr(x,y)]==bits);assert(output[6144+addr(x,y)]==((lo<<3)|hi));
  }
 }
 for(int n=4;n<=8;n+=4)for(int shade=0;shade<=64;shade++){
  unsigned sum=0;for(int y=0;y<8;y++)for(int x=0;x<8;x++){
   unsigned q=quantized_shade(x,y,shade,n);assert(q<(unsigned)n);sum+=q;
  }assert(sum==(unsigned)shade*(n-1));
 }
 texture_mode=7;levels=8;for(unsigned i=0;i<W*(BOTTOM-TOP);i++)depth[i].bits=(i%W)/32;
 pack_gray(output);
 for(int y=TOP;y<BOTTOM;y++)for(int x=0;x<W;x++){
  unsigned a=output[6144+addr(x,y)],v=(output[addr(x,y)]&(128>>(x&7)))?(a&7):((a>>3)&7);
  assert(v==(unsigned)x/32);
 }
 scene(7);assert(ink()>0);scene(8);assert(ink()>0);
 // Graded AA line coverage in ECM, and depth rejection of occluded lines.
 scene(32|128);memset(output,0,sizeof output);memset(depth,0,sizeof scratch.full);
 line((V){-30,-30,96,0},(V){30,30.3f,96,0},0);pack_gray(output);
 unsigned middle=0;for(unsigned i=0;i<W*(BOTTOM-TOP);i++)if((depth[i].bits&7)>0&&(depth[i].bits&7)<3)middle++;
 assert(middle>10);
 for(unsigned i=0;i<W*(BOTTOM-TOP);i++)depth[i].z=1;
 line((V){-30,-30,96,0},(V){30,30.3f,96,0},1);
 for(unsigned i=0;i<W*(BOTTOM-TOP);i++)assert(depth[i].z==1);
 // Curved eight-sided loft: Gouraud changes the flat facets, remains stable
 // at shared vertices and preserves valid depth/viewport bounds.
 scene(2);put(0,90);put(1824,8);
 for(int i=0;i<16;i++){
  float a=(i&7)*6.283185307f/8;put(2+i*6,i<8?-25:25);
  put(4+i*6,(int)(25*cosf(a)));put(6+i*6,(int)(25*sinf(a)));
 }
 for(int i=0;i<8;i++){unsigned p=1826+i*10;put(p,4);put(p+2,i);put(p+4,(i+1)%8);put(p+6,8+(i+1)%8);put(p+8,8+i);}
 entry(&services,&call);memcpy(bayer_image,output,6144);
 model[3916]=9;entry(&services,&call);assert(ink()>1000);assert(memcmp(bayer_image,output,6144));
 static uint8_t flat_curve[12288];
 const int smooth_bases[5]={2,5,7,8,6};
 for(int i=0;i<5;i++){
  model[3916]=smooth_bases[i];entry(&services,&call);memcpy(flat_curve,output,sizeof output);
  model[3916]|=64;entry(&services,&call);assert(memcmp(flat_curve,output,sizeof output));
 }
 // Direct-colour pages are rendered at 512 pixels, use a bounded depth band,
 // retain their snapshot across packets, and keep independent page histories.
 model[3916]=6|64;
 static uint8_t direct_reference[512*192];
 for(unsigned path=1;path<=2;path++){
  direct_active=0;memset(direct_chrome,0,sizeof direct_chrome);direct_chrome[0]=128;
  memset(input,0,sizeof input);input[1]=3;input[2]=path;input[3]=2;input[4]=0;input[5]=0xdf;input[8]=1;
  entry(&services,&call);assert(!memcmp(output,"V9C\1",4));
  assert(scratch.direct.pixels[0]==255&&scratch.direct.pixels[1]==0);
  memcpy(direct_reference,scratch.direct.pixels,sizeof direct_reference);
  unsigned colours=0;for(unsigned y=TOP;y<BOTTOM;y++)for(unsigned x=0;x<512;x++){
   unsigned v=direct_reference[y*512+x];assert(!(v&0xe3));colours|=1u<<(v>>2);
  }assert(__builtin_popcount(colours)>=4);
  unsigned packets=1,writes=output[8]|(unsigned)output[9]<<8;
  while(!output[4]){
   unsigned size=output[6]|(unsigned)output[7]<<8;assert(size>=40&&size<=sizeof output);
   input[7]=1;entry(&services,&call);writes+=output[8]|(unsigned)output[9]<<8;assert(++packets<100);
   assert(!memcmp(direct_reference,scratch.direct.pixels,sizeof direct_reference));
  }assert(writes==512*192);
  input[7]=input[8]=0;entry(&services,&call);assert(output[4]&&output[8]==0&&output[9]==0);
  input[6]=1;entry(&services,&call);assert(!output[4]&&(output[8]||output[9]));
 }
 input[1]=2;direct_mode=direct_active=0;
 scene(5);assert(ink()>0);
 scene(6);unsigned left=ink(),right=0;
 for(unsigned i=6144;i<12288;i++)right+=__builtin_popcount(output[i]);
 assert(left>2000&&right>2000);
 // Timex 512 alternates whole bytes, with independent subpixel samples.
 assert(sample_x(0)==0&&sample_x(8)==0&&sample_x(16)==8&&sample_x(511)==255);
 assert(project((V){0,0,96}).x==256);
 // A one-pixel-wide primitive must land only in its selected plane.
 memset(output,0,sizeof output);bitmap=output;plane=1;pixel(8,24,1);
 assert(output[addr(0,24)]==0&&output[6144+addr(0,24)]==128);
 scene(4);
 // Concave L: no fill in the notch introduced by a triangle fan.
 put(0,30);int l[6][3]={{-30,-30,0},{-30,30,0},{0,30,0},{0,0,0},{30,0,0},{30,-30,0}};
 for(int i=0;i<6;i++)for(int j=0;j<3;j++)put(2+i*6+j*2,l[i][j]);
 put(1826,6);for(int i=0;i<6;i++)put(1828+i*2,i);
 entry(&services,&call);assert(!(output[addr(160,136)]&(128>>(160&7))));
 // Move through the near plane and far outside the viewport. All loops stay
 // clipped and malformed indices/lengths do not access the model out of bounds.
 for(int z=-120;z<=10;z+=13){put(3909,z);entry(&services,&call);}
 put(1828,65535);entry(&services,&call);assert(ink()==0);
 put(1826,65535);entry(&services,&call);
 uint8_t old=model[0];input[1]=1;input[2]=255;input[3]=255;input[4]=59;entry(&services,&call);assert(model[0]==old);
 input[2]=0;input[3]=0;input[4]=60;entry(&services,&call);assert(model[0]==old);
 input[4]=1;input[5]=42;entry(&services,&call);assert(model[0]==42);
 puts("Native wire/hidden/shade, concave triangulation, near/viewport clipping and malformed packets: PASS");
}
