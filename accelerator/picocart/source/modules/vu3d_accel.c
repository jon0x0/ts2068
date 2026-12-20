/* Native renderer for the original VU-3D vertex/face pools.
 * The editor, model representation, tape operations and menus remain Z80 code.
 * No VU-3D-specific code is linked into the controller firmware. */
#include "accelerator_v2.h"
#define W 256
#define TOP 24
#define BOTTOM 184
#define N 303
#define DATA 3964
static unsigned char model[DATA];
/* Reciprocal-depth low three mantissa bits carry the palette sample.
 * This changes depth by less than eight float ULPs and avoids another 40 KiB
 * framebuffer in the module's bounded SRAM allocation. */
typedef union {float z;uint32_t bits;} sample;
/* Mode 9 reuses the normal depth allocation: a full GRB332 image, a 32-row
 * depth band and per-page tile hashes fit without a second full depth buffer. */
static union {
 sample full[W*(BOTTOM-TOP)];
 struct {uint8_t pixels[512*192];sample band[W*32];uint32_t hash[2][32*96];} direct;
} scratch;
static sample *depth=scratch.full;
static int direct_mode,render_top=TOP,render_bottom=BOTTOM;
static unsigned direct_tint,direct_cursor,direct_page,direct_path,direct_sp,direct_active;
static uint8_t direct_chrome[2048];
typedef struct {float x,y,z,s;} V;
static V vertex[N];
static V normals[N];
/* Module-owned scratch, rather than several kilobytes on the controller's
 * small housekeeping stack. */
static uint16_t ids[N],tri[N][3],ring[N];
static V flat[N];
static uint8_t *bitmap;
static int hires,plane,ecm,aa,smooth,levels;
static int sample_x(int x){return hires?((x>>4)<<3)|(x&7):x;}
static const ac_services *svc;
static int rd(unsigned p){return model[p]|model[p+1]<<8;}
static int srd(unsigned p){return (int16_t)rd(p);}
static float ab(float x){return x<0?-x:x;}
static int min(int a,int b){return a<b?a:b;}
static int max(int a,int b){return a>b?a:b;}
static float cross(V a,V b,V c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);}
static unsigned addr(int x,int y){return ((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|(x>>3);}
static unsigned direct_colour(int tone,int x,int y);
static void pixel(int x,int y,int ink){
 if(x<0||x>=(hires?512:256)||y<render_top||y>=render_bottom)return;
 if(direct_mode){scratch.direct.pixels[y*512+x]=(uint8_t)direct_colour(ink?64:0,x,y);return;}
 unsigned p=addr(sample_x(x),y)+(hires?plane*6144:0),b=128u>>(x&7);
 if(ink)bitmap[p]|=b;else bitmap[p]&=~b;
}
/* WU-3D 8x8 Bayer and nine Spectrum-style pattern tiles, adapted from
 * josef-jelinek/WU-3D index.html blob 1e15be83cd857b4c9078aaf8e41e43c1ffe74b82.
 * Public domain / Unlicense; see references/wu3d/LICENSE.txt. */
static const uint8_t bayer[64]={
 0,32,8,40,2,34,10,42,48,16,56,24,50,18,58,26,
 12,44,4,36,14,46,6,38,60,28,52,20,62,30,54,22,
 3,35,11,43,1,33,9,41,51,19,59,27,49,17,57,25,
 15,47,7,39,13,45,5,37,63,31,55,23,61,29,53,21};
static const uint8_t pattern[72]={
 0,0,0,0,0,0,0,0,
 128,0,0,0,8,0,0,0,
 136,0,34,0,136,0,34,0,
 170,0,170,0,170,0,170,0,
 170,85,170,85,170,85,170,85,
 255,85,255,85,255,85,255,85,
 255,119,255,221,255,119,255,221,
 255,255,127,255,255,255,247,255,
 255,255,255,255,255,255,255,255};
static unsigned direct_colour(int tone,int x,int y){
 unsigned t=(unsigned)min(64,max(0,tone)),d=bayer[(y&7)*8+(x&7)];
 unsigned rg=t*7,blue=t*3;
 rg=rg/64+(d<rg%64);blue=blue/64+(d<blue%64);
 return (direct_tint&4?rg<<5:0)|(direct_tint&2?rg<<2:0)|(direct_tint&1?blue:0);
}
static unsigned texture_mode;
static void ink_sample(int x,int y,float z,int coverage,int hidden){
 if(x<0||x>=(hires?512:256)||y<render_top||y>=render_bottom||coverage<=0)return;
 if(hires&&((x>>3)&1)!=plane)return;
 unsigned at=(y-render_top)*W+sample_x(x);
 if(hidden&&z<depth[at].z*0.997f-0.00001f)return;
 if(direct_mode){unsigned c=direct_colour(coverage,x,y),at=y*512+x;if(c>scratch.direct.pixels[at])scratch.direct.pixels[at]=(uint8_t)c;
 }else if(ecm){unsigned c=(coverage*(levels-1)+32)/64;
  if(c>(depth[at].bits&7))depth[at].bits=(depth[at].bits&~7u)|c;
 }else pixel(x,y,coverage>=64||bayer[(y&7)*8+(x&7)]<coverage);
}
static unsigned quantized_shade(int x,int y,int shade,int levels){
 unsigned scaled=(unsigned)min(64,max(0,shade))*(levels-1);
 return scaled/64+(bayer[(y&7)*8+(x&7)]<scaled%64);
}
static int shade_pixel(int x,int y,int coverage){
 if(coverage<0)return 0;
 coverage=min(64,coverage);
 if(texture_mode==3){unsigned level=(coverage+4)/8;return (pattern[level*8+(y&7)]>>(7-(x&7)))&1;}
 return bayer[(y&7)*8+(x&7)]<coverage;
}
/* Depth is reciprocal camera distance, interpolated in screen space. */
static void triangle(V a,V b,V c,int shade){
 float area=cross(a,b,c);if(ab(area)<0.0001f)return;
 if(area<0){V t=b;b=c;c=t;area=-area;}
 float lowx=svc->min_f(a.x,svc->min_f(b.x,c.x)),highx=svc->max_f(a.x,svc->max_f(b.x,c.x));
 float lowy=svc->min_f(a.y,svc->min_f(b.y,c.y)),highy=svc->max_f(a.y,svc->max_f(b.y,c.y));
 int right=hires?511:255;
 if(highx<0||lowx>right||highy<render_top||lowy>=render_bottom)return;
 int x0=(int)svc->floor_f(svc->max_f(0,lowx)),x1=(int)svc->ceil_f(svc->min_f(right,highx));
 int y0=(int)svc->floor_f(svc->max_f(render_top,lowy)),y1=(int)svc->ceil_f(svc->min_f(render_bottom-1,highy));
 float inv=1.0f/area;
 for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
  if(hires&&((x>>3)&1)!=plane){x+=7-(x&7);continue;}
  V p={(float)x+0.5f,(float)y+0.5f,0};
  float u=cross(b,c,p),v=cross(c,a,p),w=cross(a,b,p);
  if(u<0||v<0||w<0)continue;
  float z=(u*a.z+v*b.z+w*c.z)*inv;unsigned at=(y-render_top)*256+sample_x(x);
  if(z>depth[at].z){
   depth[at].z=z;
   int tone=shade;
   if(smooth&&shade>=0)tone=min(64,max(0,(int)((u*a.s+v*b.s+w*c.s)/(z*area)+0.5f)));
   if(direct_mode)scratch.direct.pixels[y*512+x]=(uint8_t)direct_colour(tone,x,y);
   else if(ecm)depth[at].bits=(depth[at].bits&~7u)|quantized_shade(x,y,tone,levels);
   else pixel(x,y,shade_pixel(x,y,tone));
  }
 }
}
static V project(V a){
 float k=(float)srd(3911)/a.z;
 V b={((float)model[3913]+a.y*k)*(hires?2:1),(float)model[3914]+a.x*k,1.0f/a.z,a.s/a.z};return b;
}
/* Sutherland-Hodgman near-plane clipping before projection. */
static void face_triangle(V a,V b,V c,int shade){
 V in[4]={a,b,c},out[4];int n=0;
 for(int i=0;i<3;i++){
  V p=in[i],q=in[(i+1)%3];int pi=p.z>=1.0f,qi=q.z>=1.0f;
  if(pi)out[n++]=p;
  if(pi!=qi){float t=(1.0f-p.z)/(q.z-p.z);V r={p.x+t*(q.x-p.x),p.y+t*(q.y-p.y),1,p.s+t*(q.s-p.s)};out[n++]=r;}
 }
 if(n<3)return;
 for(int i=1;i+1<n;i++)triangle(project(out[0]),project(out[i]),project(out[i+1]),shade);
}
static void line(V a,V b,int hidden){
 if(a.z<1&&b.z<1)return;
 if(a.z<1||b.z<1){float t=(1-a.z)/(b.z-a.z);V c={a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),1};if(a.z<1)a=c;else b=c;}
 a=project(a);b=project(b);
 /* Clip screen lines parametrically; prevents huge offscreen walks. */
 float lo=0,hi=1,dx=b.x-a.x,dy=b.y-a.y;
 int right=hires?511:255;
 float p[4]={-dx,dx,-dy,dy},q[4]={a.x,right-a.x,a.y-render_top,render_bottom-1-a.y};
 for(int i=0;i<4;i++){if(p[i]==0){if(q[i]<0)return;}else{float t=q[i]/p[i];if(p[i]<0){if(t>lo)lo=t;}else if(t<hi)hi=t;}}
 if(lo>hi)return;
 float dz=b.z-a.z;V start={a.x+lo*dx,a.y+lo*dy,a.z+lo*dz};
 float endx=svc->max_f(0,svc->min_f(right,a.x+hi*dx));
 float endy=svc->max_f(render_top,svc->min_f(render_bottom-1,a.y+hi*dy));
 start.x=svc->max_f(0,svc->min_f(right,start.x));start.y=svc->max_f(render_top,svc->min_f(render_bottom-1,start.y));
 dx=endx-start.x;dy=endy-start.y;dz*=hi-lo;
 if(aa&&(ab(dx)>0.0001f||ab(dy)>0.0001f)){
  int steep=ab(dy)>ab(dx);float first=steep?start.y:start.x,last=steep?endy:endx;
  int begin=(int)svc->floor_f(svc->min_f(first,last)),end=(int)svc->ceil_f(svc->max_f(first,last));
  for(int major=begin;major<=end;major++){
   float t=svc->max_f(0,svc->min_f(1,((float)major-first)/(last-first)));
   float minor=steep?start.x+t*dx:start.y+t*dy;int low=(int)svc->floor_f(minor);
   int highCoverage=(int)((minor-low)*64+0.5f);float z=start.z+t*dz;
   ink_sample(steep?low:major,steep?major:low,z,64-highCoverage,hidden);
   ink_sample(steep?low+1:major,steep?major:low+1,z,highCoverage,hidden);
  }return;
 }
 int count=(int)svc->ceil_f(svc->max_f(ab(dx),ab(dy)));if(count<1)count=1;
 for(int i=0;i<=count;i++){
  float t=(float)i/count;int x=(int)(start.x+t*dx+0.5f),y=(int)(start.y+t*dy+0.5f);
  float z=start.z+t*dz;
  ink_sample(x,y,z,64,hidden);
 }
}
/* Ear clipping uses the dominant normal axis, so concave planar faces do not
 * acquire the extra triangles introduced by a triangle fan. */
static int triangulate(const uint16_t *ids,int count,uint16_t out[][3]){
 float nx=0,ny=0,nz=0;
 for(int i=0;i<count;i++){V a=vertex[ids[i]],b=vertex[ids[(i+1)%count]];nx+=(a.y-b.y)*(a.z+b.z);ny+=(a.z-b.z)*(a.x+b.x);nz+=(a.x-b.x)*(a.y+b.y);ring[i]=i;}
 int axis=ab(nx)>ab(ny)?(ab(nx)>ab(nz)?0:2):(ab(ny)>ab(nz)?1:2);
 float area=0;
 for(int i=0;i<count;i++){V a=vertex[ids[i]];flat[i]=(V){axis==0?a.y:a.x,axis==2?a.y:a.z,0};}
 for(int i=0;i<count;i++){V a=flat[i],b=flat[(i+1)%count];area+=a.x*b.y-a.y*b.x;}
 float sign=area<0?-1:1;int n=count,nt=0,guard=0;
 while(n>2&&guard++<count*count){int found=0;
  for(int i=0;i<n;i++){unsigned ai=ring[(i+n-1)%n],bi=ring[i],ci=ring[(i+1)%n];V a=flat[ai],b=flat[bi],c=flat[ci];
   if(cross(a,b,c)*sign<0.00001f)continue;
   int inside=0;for(int j=0;j<n;j++){unsigned k=ring[j];if(k==ai||k==bi||k==ci)continue;V p=flat[k];if(cross(a,b,p)*sign>0.00001f&&cross(b,c,p)*sign>0.00001f&&cross(c,a,p)*sign>0.00001f){inside=1;break;}}
   if(inside)continue;
   out[nt][0]=ids[ai];out[nt][1]=ids[bi];out[nt++][2]=ids[ci];
   for(int j=i;j+1<n;j++)ring[j]=ring[j+1];n--;found=1;break;
  }
  if(!found)break;
 }
 return nt;
}
static int shade_for(const uint16_t *ids,int count,int mode){
 if(mode==1)return -1;
 V a=vertex[ids[0]],b=vertex[ids[1]],c=vertex[ids[2]];
 float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
 float nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;
 float length=svc->sqrt_f(nx*nx+ny*ny+nz*nz);if(length<0.00001f)return 32;
 static const int8_t light_x[10]={0,-1,-1,-1,0,1,1,1,0,0};
 static const int8_t light_y[10]={0,1,0,-1,-1,-1,0,1,1,0};
 unsigned light=model[3915]&15;if(light>9)light=9;
 float lx=light_x[light]*0.7f,ly=light_y[light]*0.7f;
 float brightness=ab((nx*ly+ny*lx-nz)*0.7f/length);
 return min(64,max(0,(int)(8+brightness*56)));
}
static V face_normal(const uint16_t *face,int n){
 V r={0,0,0,0};
 for(int i=0;i<n;i++){V a=vertex[face[i]],b=vertex[face[(i+1)%n]];
  r.x+=(a.y-b.y)*(a.z+b.z);r.y+=(a.z-b.z)*(a.x+b.x);r.z+=(a.x-b.x)*(a.y+b.y);
 }return r;
}
static V unit(V n){float d=svc->sqrt_f(n.x*n.x+n.y*n.y+n.z*n.z);if(d>0.00001f){n.x/=d;n.y/=d;n.z/=d;}return n;}
static float lit(V n){
 static const int8_t lx[10]={0,-1,-1,-1,0,1,1,1,0,0},ly[10]={0,1,0,-1,-1,-1,0,1,1,0};
 unsigned l=model[3915]&15;if(l>9)l=9;
 float b=ab((n.x*ly[l]*0.7f+n.y*lx[l]*0.7f-n.z)*0.7f);
 return svc->min_f(64,8+b*56);
}
static void smooth_normals(unsigned nv,unsigned faces){
 svc->fill(normals,0,sizeof normals);unsigned p=1826;
 for(unsigned f=0;f<faces;f++){
  if(p+2>3900)break;unsigned n=rd(p);p+=2;if(n<2||n>N||p+n*2>3900)break;
  int valid=1;for(unsigned i=0;i<n;i++){ids[i]=rd(p+i*2);if(ids[i]>=nv)valid=0;}p+=n*2;
  if(!valid||n<3)continue;V normal=face_normal(ids,n);
  for(unsigned i=0;i<n;i++){V *v=&normals[ids[i]];v->x+=normal.x;v->y+=normal.y;v->z+=normal.z;}
 }
 for(unsigned i=0;i<nv;i++)normals[i]=unit(normals[i]);
}
static void pack_gray(uint8_t *frame){
 for(int y=TOP;y<BOTTOM;y++)for(int x=0;x<W;x+=8){
  unsigned at=(y-TOP)*W+x,mask=0;
  for(int k=0;k<8;k++)mask|=1u<<(depth[at+k].bits&7);
  unsigned lo=0,hi=levels-1;
  while(!(mask&(1u<<lo)))lo++;
  while(!(mask&(1u<<hi)))hi--;
  if(lo==hi){unsigned p=addr(x,y);frame[p]=lo?255:0;frame[6144+p]=lo;continue;}
  if((mask&~((1u<<lo)|(1u<<hi)))==0){
   uint8_t bits=0;for(int k=0;k<8;k++)bits=(bits<<1)|((depth[at+k].bits&7)==hi);
   unsigned p=addr(x,y);frame[p]=bits;frame[6144+p]=(lo<<3)|hi;continue;
  }
  unsigned counts[8];svc->fill(counts,0,sizeof counts);
  for(int k=0;k<8;k++)counts[depth[at+k].bits&7]++;
  unsigned best=~0u;lo=hi=0;
  for(unsigned a=0;a<levels;a++)for(unsigned b=a;b<levels;b++){
   unsigned error=0;for(int c=0;c<(int)levels;c++){int da=c-(int)a,db=c-(int)b;error+=counts[c]*min(da*da,db*db);}
   if(error<best){best=error;lo=a;hi=b;}
  }
  uint8_t bits=0;for(int k=0;k<8;k++){int c=depth[at+k].bits&7,dl=c-(int)lo,dh=c-(int)hi;bits=(bits<<1)|(dh*dh<dl*dl);}
  unsigned p=addr(x,y);frame[p]=bits;frame[6144+p]=(lo<<3)|hi;
 }
}
static void render(ac_call *call){
 bitmap=call->frame;
 unsigned plain=model[3917];if(plain>8)plain=0;
 unsigned flags=model[3916];int mode=flags&15;if(mode>9)mode=2;
 hires=(direct_mode||mode==6||(flags&16))&&call->frame_bytes>=12288;
 ecm=!direct_mode&&((flags&32)||mode==5||mode==7||mode==8)&&!hires&&call->frame_bytes>=12288;
 aa=(flags&128)!=0;smooth=(flags&64)||mode==9;
 levels=(model[3915]&128)||mode==7||mode==8?8:4;
 texture_mode=mode;
 if(!direct_mode){depth=scratch.full;render_top=TOP;render_bottom=BOTTOM;for(unsigned i=0;i<(hires?12288u:6144u);i++)bitmap[i]=0;}
 else {depth=scratch.direct.band;svc->fill(scratch.direct.pixels,0,sizeof scratch.direct.pixels);}
 unsigned last=rd(0),nv=last/6+1;if(last==65535||nv>N)return;
 for(unsigned i=0;i<nv;i++){
  float v[3]={(float)srd(2+i*6),(float)srd(4+i*6),(float)srd(6+i*6)},r[3]={0,0,0};
  for(unsigned row=0;row<3;row++)for(unsigned col=0;col<3;col++)r[row]+=(float)(int8_t)model[3900+row*3+col]*v[col]*(1.0f/128.0f);
  vertex[i]=(V){r[0],r[1],r[2]+(float)srd(3909)+96};
 }
 unsigned faces=rd(1824),p;
 if(smooth)smooth_normals(nv,faces);
 /* Alternating eight-pixel bytes are independent depth passes. This keeps
  * true 512-pixel sampling within the same bounded SRAM allocation. */
 for(int band=TOP;band<BOTTOM;band+=direct_mode?32:BOTTOM-TOP){
 render_top=band;render_bottom=min(BOTTOM,band+(direct_mode?32:BOTTOM-TOP));
 for(plane=0;plane<(hires?2:1);plane++){
 for(unsigned i=0;i<(unsigned)(W*(render_bottom-render_top));i++)depth[i].bits=0;
 p=1826;
 for(unsigned f=0;f<faces;f++){
  if(p+2>3900)break;unsigned n=rd(p);p+=2;if(n<2||n>N||p+2*n>3900)break;
  int valid=1;for(unsigned i=0;i<n;i++){ids[i]=rd(p+i*2);if(ids[i]>=nv)valid=0;}p+=2*n;if(!valid)continue;
  if(mode&&n>=3){int nt=triangulate(ids,n,tri),shade=shade_for(ids,n,mode);
   if(smooth&&mode!=1){V fn=unit(face_normal(ids,n));
    for(unsigned i=0;i<n;i++){V normal=normals[ids[i]];
     // Preserve creases: averaged normals over 45 degrees from this face
     // use its flat normal (e.g. a cube), while curved lofts blend.
     if(normal.x*fn.x+normal.y*fn.y+normal.z*fn.z<0.7071f)normal=fn;
     vertex[ids[i]].s=lit(normal);
    }
   }
   for(int t=0;t<nt;t++)face_triangle(vertex[tri[t][0]],vertex[tri[t][1]],vertex[tri[t][2]],shade);
  }
 }
 /* Polygon boundaries only: the triangulation diagonals stay invisible. */
 if(mode<2||mode==4){p=1826;for(unsigned f=0;f<faces;f++){
  if(p+2>3900)break;unsigned n=rd(p);p+=2;if(n<2||n>N||p+2*n>3900)break;
  int valid=1;for(unsigned i=0;i<n;i++)if((unsigned)rd(p+i*2)>=nv)valid=0;
  if(!valid){p+=2*n;continue;}
  for(unsigned i=0;i<n;i++){unsigned a=rd(p+i*2),b=rd(p+((i+1)%n)*2);if(a<nv&&b<nv)line(vertex[a],vertex[b],mode!=0);}
  p+=2*n;
 }}
 }
 }
 render_top=TOP;render_bottom=BOTTOM;
 if(ecm)pack_gray(call->frame);
 if(plain&&!direct_mode&&call->frame_bytes>=12288){
  for(int y=TOP;y<BOTTOM;y++)for(int x=0;x<256;x+=8)call->frame[6144+addr(x,y)]=(uint8_t)(plain-1);
 }
}
/* Bounded native drawing packets, using the existing raw-frame publication
 * path. The client owns page/window registers and flips only a complete page. */
static uint8_t *direct_word(uint8_t*p,unsigned op,unsigned value){*p++=op;*p++=value;*p++=value>>8;return p;}
static uint8_t *direct_port(uint8_t*p,unsigned port,unsigned value){*p++=0x3e;*p++=value;*p++=0xd3;*p++=port;return p;}
static uint8_t *direct_reg(uint8_t*p,unsigned reg,unsigned value){p=direct_word(p,1,0xbf3b);*p++=0x3e;*p++=reg;*p++=0xed;*p++=0x79;*p++=6;*p++=0xff;*p++=0x3e;*p++=value;*p++=0xed;*p++=0x79;return p;}
static void direct_snapshot(ac_call*c){
 render(c);
 for(unsigned r=0;r<32;r++)for(unsigned x=0;x<512;x++){
  unsigned y=r<24?r:184+r-24;
  scratch.direct.pixels[y*512+x]=(direct_chrome[r*64+x/8]&(128>>(x&7)))?255:0;
 }
 direct_cursor=0;
}
static void direct_packet(ac_call*c){
 uint8_t*p=c->frame+32;*p++=0xf3;unsigned segment=99,high=99,writes=0;
 while(direct_cursor<32*96){
  unsigned tile=direct_cursor,x=(tile%32)*16,y=(tile/32)*2;uint32_t hash=2166136261u;
  for(unsigned r=0;r<2;r++)for(unsigned k=0;k<16;k++)hash=(hash^scratch.direct.pixels[(y+r)*512+x+k])*16777619u;
  if(scratch.direct.hash[direct_page][tile]==hash){direct_cursor++;continue;}
  if((unsigned)(p-c->frame)+240>c->frame_bytes)break;
  for(unsigned r=0;r<2;r++){
   unsigned at=(y+r)*512+x,previous=65536;
   if(direct_path==2){
    if(at/16384!=segment){segment=at/16384;p=direct_reg(p,0x52,segment+1);}
    p=direct_word(p,0x31,at%16384+16);
    for(unsigned k=16;k;k-=2){unsigned v=scratch.direct.pixels[at+k-2]|(unsigned)scratch.direct.pixels[at+k-1]<<8;
     if(v!=previous){p=direct_word(p,1,v);previous=v;}*p++=0xc5;
    }
   }else{
    p=direct_port(p,0xe1,at);p=direct_port(p,0xe2,at>>8);
    if(high!=at>>16){high=at>>16;p=direct_port(p,0xe3,high);}
    for(unsigned k=0;k<16;k++){unsigned v=scratch.direct.pixels[at+k];if(v!=previous){*p++=0x3e;*p++=v;previous=v;}*p++=0xd3;*p++=0xe0;}
   }writes+=16;
  }
  scratch.direct.hash[direct_page][tile]=hash;direct_cursor++;
 }
 if(direct_path==2)p=direct_reg(p,0x52,0);
 *p++=0xed;*p++=0x7b;*p++=direct_sp;*p++=direct_sp>>8;p=direct_word(p,0xc3,direct_sp+2);
 c->frame[0]='V';c->frame[1]='9';c->frame[2]='C';c->frame[3]=1;c->frame[4]=direct_cursor==32*96;
 c->frame[5]=direct_page;c->frame[6]=(uint8_t)(p-c->frame);c->frame[7]=(uint8_t)((p-c->frame)>>8);
 c->frame[8]=(uint8_t)writes;c->frame[9]=(uint8_t)(writes>>8);
}
__attribute__((section(".text.entry"))) void entry(const ac_services *services,ac_call *call){
 svc=services;
 if(call->event==AC_INIT){direct_active=direct_mode=0;depth=scratch.full;services->fill(direct_chrome,0,sizeof direct_chrome);services->fill(model,0,sizeof model);services->fill(call->frame,0,call->frame_bytes);return;}
 if(call->event!=AC_RUN||call->input_bytes<5||call->frame_bytes<6144)return;
 const uint8_t *p=call->input;
 if(p[1]==1){unsigned at=p[2]|p[3]<<8,n=p[4];if(n<=59&&5+n<=call->input_bytes&&at+n<=DATA)services->copy(model+at,p+5,n);}
 else if(p[1]==2){direct_active=direct_mode=0;render(call);}
 else if(p[1]==4){unsigned at=p[2]|(unsigned)p[3]<<8,n=p[4];if(n<=59&&n+5<=call->input_bytes&&at+n<=sizeof direct_chrome)services->copy(direct_chrome+at,p+5,n);}
 else if(p[1]==3&&call->input_bytes>=9&&call->frame_bytes>=12288){
  unsigned sp=p[4]|(unsigned)p[5]<<8;if(p[2]<1||p[2]>2||p[3]>7||sp<0xc900||sp>0xdf8e||p[6]>1)return;
  direct_path=p[2];direct_tint=p[3];direct_sp=sp;direct_page=p[6];direct_mode=1;
  if(!p[7]){if(!direct_active||p[8])services->fill(scratch.direct.hash,0,sizeof scratch.direct.hash);direct_active=1;direct_snapshot(call);}
  else if(!direct_active)return;
  direct_packet(call);
 }
}
