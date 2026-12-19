/* GPL-3.0-or-later: palette selection, pair fitting, adjustments and Sierra Lite
 * adapted from Jon's RetroPixelConverter index.html. Packed RGB444 is the bounded
 * intermediate: 147456 bytes even at 512x192; no source-sized allocation. */
#include "jpeg_image.h"
#include <math.h>
#include <string.h>
#include "jpeg_linear.inc"
static float clamp(float x){return x<0?0:x>1?1:x;}
static float distance(const float *a,const float *b){float r=a[0]-b[0],g=a[1]-b[1],v=a[2]-b[2];return r*r+g*g+v*v;}
static void put(ji_image *s,unsigned x,unsigned y,const uint8_t *p){
 unsigned n=y*s->width+x,at=(n/2)*3;
 if(!(n&1)){s->pixels[at]=(p[0]&240)|(p[1]>>4);s->pixels[at+1]=(s->pixels[at+1]&15)|(p[2]&240);}
 else{s->pixels[at+1]=(s->pixels[at+1]&240)|(p[0]>>4);s->pixels[at+2]=(p[1]&240)|(p[2]>>4);}
}
static void get(ji_image *s,unsigned x,unsigned y,float *p){
 unsigned n=y*s->width+x,at=(n/2)*3,r,g,b;
 if(!(n&1)){r=s->pixels[at]>>4;g=s->pixels[at]&15;b=s->pixels[at+1]>>4;}
 else{r=s->pixels[at+1]&15;g=s->pixels[at+2]>>4;b=s->pixels[at+2]&15;}
 p[0]=s->linear[r*17];p[1]=s->linear[g*17];p[2]=s->linear[b*17];
 /* Match RPC sliders: brightness 60 => +0.04, contrast 70 => 1.4,
  * saturation 60 => 1.2, around the linear-light 0.18 pivot. */
 float br=((int)s->brightness-50)/50.f;br*=fabsf(br);
 float co=s->contrast*.02f,sa=s->saturation*.02f;
 for(unsigned k=0;k<3;k++)p[k]=(p[k]-.18f)*co+.18f+br;
 float l=.2126f*p[0]+.7152f*p[1]+.0722f*p[2];
 for(unsigned k=0;k<3;k++)p[k]=clamp(l+(p[k]-l)*sa);
 /* Letterbox padding stays black even with positive brightness. */
 if(x<s->left||x>=s->left+s->fit_w||y<s->top||y>=s->top+s->fit_h)p[0]=p[1]=p[2]=0;
}
static size_t input(JDEC *jd,uint8_t *p,size_t n){ji_image *s=jd->device;return s->read(s->device,p,n);}
static int output(JDEC *jd,void *data,JRECT *r){
 ji_image *s=jd->device;const uint8_t *rgb=data;
 unsigned stride=r->right-r->left+1;
 /* Sample at pixel centres. TJpgDec emits MCU rectangles in raster order. */
 unsigned x0=(uint32_t)r->left*s->fit_w/s->source_w;
 unsigned x1=((uint32_t)(r->right+1)*s->fit_w+s->source_w-1)/s->source_w;
 unsigned y0=(uint32_t)r->top*s->fit_h/s->source_h;
 unsigned y1=((uint32_t)(r->bottom+1)*s->fit_h+s->source_h-1)/s->source_h;
 if(x1>s->fit_w)x1=s->fit_w;
 if(y1>s->fit_h)y1=s->fit_h;
 for(unsigned y=y0;y<y1;y++){
  unsigned sy=((2*y+1)*s->source_h)/(2*s->fit_h);
  if(sy<r->top||sy>r->bottom)continue;
  for(unsigned x=x0;x<x1;x++){
   unsigned sx=((2*x+1)*s->source_w)/(2*s->fit_w);
   if(sx>=r->left&&sx<=r->right)put(s,x+s->left,y+s->top,rgb+((sy-r->top)*stride+sx-r->left)*3);
  }
 }
 return 1;
}
int ji_decode(ji_image *s,ji_read reader,void *device,unsigned mode,unsigned br,unsigned co,unsigned sa){
 if(mode>JI_HDMI||br>100||co>100||sa>100)return JDR_PAR;
 memset(s,0,sizeof(*s));s->read=reader;s->device=device;s->mode=mode;s->width=mode==JI_HDMI?512:256;
 s->brightness=br;s->contrast=co;s->saturation=sa;
 memcpy(s->linear,ji_linear,sizeof(ji_linear));
 int rc=jd_prepare(&s->decoder,input,s->pool,sizeof(s->pool),s);if(rc)return rc;
 unsigned w=s->decoder.width,h=s->decoder.height;if(!w||!h)return JDR_FMT1;
 /* Physical display has the same 4:3 shape in every mode. HDMI pixels are
  * half width: fit against 256x192, then use twice as many horizontal samples. */
 if((uint32_t)w*192>(uint32_t)h*256){s->fit_w=s->width;s->fit_h=(uint32_t)h*256/w;if(!s->fit_h)s->fit_h=1;}
 else{s->fit_h=192;s->fit_w=(uint32_t)w*192/h;if(!s->fit_w)s->fit_w=1;if(mode==JI_HDMI)s->fit_w*=2;}
 s->left=(s->width-s->fit_w)/2;s->top=(192-s->fit_h)/2;
 unsigned scale=0;
 while(scale<3&&(w>>(scale+1))>=s->fit_w&&(h>>(scale+1))>=s->fit_h)scale++;
 s->source_w=w>>scale;s->source_h=h>>scale;
 return jd_decomp(&s->decoder,output,scale);
}
static void init_colors(ji_image *s){
 /* ULA+ DAC model from RPC; HDMI gamma is separately configurable in the
  * eventual host. This prototype uses the same 1.0 DAC model as RPC. */
 for(unsigned c=0;c<256;c++){
  unsigned blue=c&3;
  unsigned v[3]={(((c>>2)&7)*255+3)/7,((c>>5)*255+3)/7,(((blue<<1)|(blue?1:0))*255+3)/7};
  if(s->mode==JI_HDMI)v[2]=blue*85;
  for(unsigned k=0;k<3;k++)s->colors[c][k]=s->linear[v[k]];
 }
}
static void choose_palette(ji_image *s){
 uint8_t selected[64];float distances[256];unsigned order[64];
 memset(s->histogram,0,sizeof(s->histogram));
 for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x++){
  float p[3],best=1e30f;unsigned at=0;get(s,x,y,p);
  for(unsigned c=0;c<256;c++){float d=distance(p,s->colors[c]);if(d<best){best=d;at=c;}}
  s->histogram[at]++;
 }
 for(unsigned c=0;c<256;c++)distances[c]=1e30f;
 for(unsigned i=0;i<64;i++){
  float score=-1;unsigned at=0;
  for(unsigned c=0;c<256;c++){
   int exists=0;for(unsigned j=0;j<i;j++)if(selected[j]==c)exists=1;
   float v=s->histogram[c]*(i?distances[c]:1);
   if(!exists&&v>score){score=v;at=c;}
  }
  selected[i]=at;
  for(unsigned c=0;c<256;c++){float d=distance(s->colors[c],s->colors[at]);if(d<distances[c])distances[c]=d;}
 }
 for(unsigned pass=0;pass<4;pass++){
  float sums[64][4]={{0}};
  for(unsigned c=0;c<256;c++)if(s->histogram[c]){
   unsigned at=0;float best=1e30f;
   for(unsigned i=0;i<64;i++){float d=distance(s->colors[c],s->colors[selected[i]]);if(d<best){best=d;at=i;}}
   for(unsigned k=0;k<3;k++)sums[at][k]+=s->colors[c][k]*s->histogram[c];
   sums[at][3]+=s->histogram[c];
  }
  for(unsigned i=0;i<64;i++)if(sums[i][3]){
   for(unsigned k=0;k<3;k++)sums[i][k]/=sums[i][3];
   unsigned at=selected[i];float best=distance(sums[i],s->colors[at]);
   for(unsigned c=0;c<256;c++){
    int exists=0;for(unsigned j=0;j<64;j++)if(i!=j&&selected[j]==c)exists=1;
    float d=distance(sums[i],s->colors[c]);if(!exists&&d<best){best=d;at=c;}
   }selected[i]=at;
  }
 }
 for(unsigned i=0;i<64;i++){
  order[i]=selected[i];
  for(unsigned j=i;j>0;j--){
   float *a=s->colors[order[j-1]],*b=s->colors[order[j]];
   if(.2126f*a[0]+.7152f*a[1]+.0722f*a[2]<=.2126f*b[0]+.7152f*b[1]+.0722f*b[2])break;
   unsigned t=order[j];order[j]=order[j-1];order[j-1]=t;
  }
 }
 for(unsigned i=0;i<64;i++)s->palette[(i%8)*8+i/8]=order[i];
 s->palette[8]=0;
}
static void standard_colors(ji_image *s){
 static const uint8_t normal[8][3]={{0,0,0},{1,0,206},{207,1,0},{207,1,206},{0,207,21},{1,207,207},{207,207,21},{207,207,207}};
 static const uint8_t bright[8][3]={{96,96,96},{2,0,253},{255,2,1},{255,2,253},{0,255,28},{2,255,255},{255,255,29},{255,255,255}};
 for(unsigned bank=0;bank<4;bank++)for(unsigned i=0;i<16;i++){
  unsigned c=bank*16+i;s->palette[c]=c;
  const uint8_t *p=(bank&1)?bright[i&7]:normal[i&7];
  for(unsigned k=0;k<3;k++)s->colors[c][k]=s->linear[p[k]];
 }
}
void ji_convert(ji_image *s){
 init_colors(s);if(s->mode==JI_ULAPLUS)choose_palette(s);else if(s->mode==JI_ECM)standard_colors(s);
 /* HDMI's palette is a Cartesian product: nearest RGB distance separates
  * into three one-dimensional choices. Seven shared R/G midpoints and
  * three B midpoints replace a 256-colour search at every pixel. */
 float cuts[10];
 if(s->mode==JI_HDMI){
  for(unsigned i=0;i<7;i++)cuts[i]=(s->colors[i*4][0]+s->colors[(i+1)*4][0])*.5f;
  for(unsigned i=0;i<3;i++)cuts[7+i]=(s->colors[i][2]+s->colors[i+1][2])*.5f;
 }
 memset(s->errors,0,sizeof(s->errors));
 for(unsigned y=0;y<192;y++){
  uint8_t attrs[32]={0};
  if(s->mode!=JI_HDMI)for(unsigned cell=0;cell<32;cell++){
   float samples[8][3],best=1e30f;unsigned attr=0;
   for(unsigned x=0;x<8;x++)get(s,cell*8+x,y,samples[x]);
   unsigned count=s->mode==JI_ECM?128:256;
   for(unsigned a=0;a<count;a++){
    unsigned base=(a>>6)*16;float *p=s->colors[s->palette[base+(a&7)]],*q=s->colors[s->palette[base+8+((a>>3)&7)]];
    float d[3]={q[0]-p[0],q[1]-p[1],q[2]-p[2]},den=d[0]*d[0]+d[1]*d[1]+d[2]*d[2],error=0;
    for(unsigned x=0;x<8;x++){
     float t=den?clamp(((samples[x][0]-p[0])*d[0]+(samples[x][1]-p[1])*d[1]+(samples[x][2]-p[2])*d[2])/den):0;
     for(unsigned k=0;k<3;k++){float v=samples[x][k]-p[k]-t*d[k];error+=v*v;}
     if(error>=best)break;
    }if(error<best){best=error;attr=a;}
   }attrs[cell]=attr;
  }
  memset(s->row,0,sizeof(s->row));int rtl=y&1,step=rtl?-1:1;
  for(int x=rtl?(int)s->width-1:0;x>=0&&x<(int)s->width;x+=step){
   float p[3];get(s,x,y,p);for(unsigned k=0;k<3;k++)p[k]=clamp(p[k]+s->errors[y&1][x+1][k]);
   unsigned chosen=0;
   if(s->mode==JI_HDMI){
#ifdef JI_REFERENCE_HDMI
    float best=1e30f;
    for(unsigned c=0;c<256;c++){float d=distance(p,s->colors[c]);if(d<best){best=d;chosen=c;}}s->row[x]=chosen;
#else
    unsigned r=p[0]>cuts[3]?4:0,g=p[1]>cuts[3]?4:0,b=p[2]>cuts[8]?2:0;
    if(p[0]>cuts[r+1])r+=2;
    if(p[0]>cuts[r])r++;
    if(p[1]>cuts[g+1])g+=2;
    if(p[1]>cuts[g])g++;
    if(p[2]>cuts[7+b])b++;
    chosen=(g<<5)|(r<<2)|b;s->row[x]=chosen;
#endif
   }else{
    unsigned a=attrs[x/8],base=(a>>6)*16,ink=s->palette[base+(a&7)],paper=s->palette[base+8+((a>>3)&7)];
    int on=distance(p,s->colors[ink])<=distance(p,s->colors[paper]);chosen=on?ink:paper;if(on)s->row[x/8]|=128>>(x&7);
   }
   for(unsigned k=0;k<3;k++){
    float e=p[k]-s->colors[chosen][k];
    s->errors[y&1][x+1+step][k]+=e*.5f;
    s->errors[(y+1)&1][x+1-step][k]+=e*.25f;
    s->errors[(y+1)&1][x+1][k]+=e*.25f;
   }
  }
  memset(s->errors[y&1],0,sizeof(s->errors[0]));
  if(s->mode==JI_HDMI)memcpy(s->pixels+y*512,s->row,512);
  else{memcpy(s->pixels+y*64,s->row,32);memcpy(s->pixels+y*64+32,attrs,32);}
 }
}
