/* Original CPU fire: advected fuel/heat, buoyancy and vorticity confinement.
 * No assets or code from the reference fireplaces. Units are grid cells/sec.
 * Not a combustion engineering model: deliberately bounded visual simulation. */
#include "accelerator_v2.h"
#define W 80
#define H 64
#define N (W*H)
#define SCENE_PHOTO 1
#define SCENE_CASTLE 2
#define SCENE_STONE 3
#define SCENE_FESTIVE 4
#include "castle_photo.inc"
static unsigned photo_loaded,photo_received;
static uint8_t photo_edge[176][4];
#define SNOW_N 32
static float heat[N],fuel[N],vx[N],vy[N],nh[N],nf[N],nx[N],ny[N];
static unsigned rng,ticks,lastkeys;
static float draft,feed,air,curl,accum,boost,dynamics,tick_fraction;
static unsigned selected,paused,holiday;
static uint8_t levels[64],fit[1024];
static float source[9],source_target[9],eddy[81],eddy_target[81];
static unsigned source_wait[9],eddy_wait[81];
typedef struct {float x,y,u,v,life,initial;} ember;
static ember embers[24];
static uint8_t ember_bits[6144];
#ifdef FIRE_COMPACT_EMBERS
#define EMBER_SET(at,value) ((void)(value))
#define EMBER_GET(at) 31u
#else
static uint8_t ember_level[6144];
#define EMBER_SET(at,value) (ember_level[at]=(uint8_t)(value))
#define EMBER_GET(at) ember_level[at]
#endif
static unsigned pop_wait,pop_burst;
static unsigned pop_sequence,sound_on,ui_ms,sound_message;
static uint16_t image_heat[N];
static uint16_t map_x[192],map_y[168];
static uint8_t winter_x[144],winter_y[126],castle_x[160],castle_y[124];
static uint8_t castle_left[176],castle_right[176];
static unsigned castle_dirty;
static float clamp(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
static float ab(float v){return v<0?-v:v;}
static float random01(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return (rng&65535)*(1.0f/65535);}
static void pop(unsigned count){
 if(count)pop_sequence=(pop_sequence+1)&255;
 for(unsigned n=0;n<count;n++)for(unsigned j=0;j<24;j++)if(embers[j].life<=0){
  unsigned site=(unsigned)(random01()*8.99f);
  ember *e=&embers[j];e->x=51+site*17.5f+random01()*9;e->y=151+random01()*6;
  e->u=(random01()-.5f)*35+draft*10;e->v=-48-random01()*55;
  e->life=e->initial=.65f+random01()*1.5f;break;
 }
}
static void snow_step(void);
__attribute__((optimize("O2"))) static void step(void){
 if(holiday==SCENE_STONE||holiday==SCENE_FESTIVE)snow_step();
 const float dt=(1.0f/30)*dynamics;
 tick_fraction+=dynamics;unsigned advance=(unsigned)tick_fraction;tick_fraction-=advance;
 if(pop_burst){pop(pop_burst);pop_burst=0;}
 if(pop_wait)pop_wait=pop_wait>advance?pop_wait-advance:0;
 else {if(feed>.05f)pop(1+(unsigned)(random01()*2.99f));pop_wait=18+(unsigned)(random01()*100);}
 for(unsigned j=0;j<24;j++)if(embers[j].life>0){
  ember *e=&embers[j];e->life-=dt;e->u+=(draft*12-e->u)*dt*.6f;e->v+=dt*28;
  e->x+=e->u*dt;e->y+=e->v*dt;
  if(e->x<33||e->x>222||e->y<21||e->y>171)e->life=0;
 }
 /* Independent pockets of wood gas swell and subside at irregular intervals.
  * Slow stochastic envelopes replace the repeating three-burner pattern. */
 for(unsigned j=0;j<9;j++){
  if(!source_wait[j]){source_target[j]=.08f+random01()*random01()*1.8f;source_wait[j]=12+(unsigned)(random01()*80);}
  source_wait[j]=source_wait[j]>advance?source_wait[j]-advance:0;source[j]+=(source_target[j]-source[j])*(.055f*dynamics);
 }
 /* A slowly changing streamfunction gives eddies local directions instead of
  * sending a synchronized sine wave across all the flames. */
 for(unsigned j=0;j<81;j++){
  if(!eddy_wait[j]){eddy_target[j]=random01()*2-1;eddy_wait[j]=20+(unsigned)(random01()*110);}
  eddy_wait[j]=eddy_wait[j]>advance?eddy_wait[j]-advance:0;eddy[j]+=(eddy_target[j]-eddy[j])*(.035f*dynamics);
 }
 for(int x=5;x<W-5;x++){
  float root=0;
  for(unsigned j=0;j<9;j++){float centre=8+j*7.3f+(j%3)*1.1f,d=(x-centre)/(2.0f+(j%3)*.6f);root+=source[j]/(1+d*d*d*d);}
  root=clamp(root,0,1.45f);
  float flicker=.88f+random01()*.24f;
  for(int y=H-5;y<H-2;y++){int i=y*W+x;fuel[i]=clamp(fuel[i]+root*feed*flicker*(.056f*dynamics),0,2);heat[i]=clamp(heat[i]+root*(feed*.19f+boost*.16f)*flicker*dynamics,0,2.2f);}
 }
 /* nf is scratch until the advection pass. Cache curl once per cell. */
 for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){int i=y*W+x;nf[i]=(vy[i+1]-vy[i-1]-vx[i+W]+vx[i-W])*.5f;}
 for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){
  int i=y*W+x;float omega=nf[i];
  float gx=ab(nf[i+1])-ab(nf[i-1]),gy=ab(nf[i+W])-ab(nf[i-W]);
  /* L1 normalization avoids a costly sqrt per cell. */
  float inv=1/(ab(gx)+ab(gy)+.02f);
  int ex=x/10,ey=y/8,ei=ey*9+ex;float fx=(x%10)*.1f,fy=(y%8)*.125f;
  float dx=(eddy[ei+1]-eddy[ei])*(1-fy)+(eddy[ei+10]-eddy[ei+9])*fy;
  float dy=(eddy[ei+9]-eddy[ei])*(1-fx)+(eddy[ei+10]-eddy[ei+1])*fx;
  nx[i]=clamp((vx[i]+dt*(draft*10+dy*curl*8+gy*inv*omega*curl*.65f))*(1-.024f*dynamics),-22,22);
  ny[i]=clamp((vy[i]+dt*(-heat[i]*27-dx*curl*6-gx*inv*omega*curl*.65f))*(1-.012f*dynamics),-35,12);
 }
 for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){
  int i=y*W+x;float px=x-nx[i]*dt,py=y-(ny[i]-9)*dt;
  px=clamp(px,0,W-1.001f);py=clamp(py,0,H-1.001f);
  int ix=(int)px,iy=(int)py,k=iy*W+ix;float fx=px-ix,fy=py-iy;
  float w0=(1-fx)*(1-fy),w1=fx*(1-fy),w2=(1-fx)*fy,w3=fx*fy;
  float t=heat[k]*w0+heat[k+1]*w1+heat[k+W]*w2+heat[k+W+1]*w3;
  float f=fuel[k]*w0+fuel[k+1]*w1+fuel[k+W]*w2+fuel[k+W+1]*w3;
  float burn=clamp((t-.20f)*air*dt*2.5f,0,f);
  nf[i]=clamp(f-burn,0,2);nh[i]=clamp(t+burn*2.8f-dt*(.30f+t*.38f),0,2.2f);
  vx[i]=nx[k]*w0+nx[k+1]*w1+nx[k+W]*w2+nx[k+W+1]*w3;
  vy[i]=ny[k]*w0+ny[k+1]*w1+ny[k+W]*w2+ny[k+W+1]*w3;
 }
 for(int i=W;i<N-W;i++){heat[i]=nh[i];fuel[i]=nf[i];}
 boost*=1-.049f*dynamics;ticks+=advance;
}
static unsigned offset(unsigned x,unsigned y){return ((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|x;}
static const uint8_t font[36][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
 {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
 {14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
 {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
 {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
 {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},
 {14,17,17,14,17,17,14},{14,17,17,15,1,1,14}};
static void text(ac_call *c,const char *s,unsigned col){
 for(;*s&&col<32;s++,col++)for(unsigned y=0;y<7;y++){
  unsigned ch=(unsigned char)*s,bits=0;
  if(ch>='A'&&ch<='Z')bits=font[ch-'A'][y];
  if(ch>='0'&&ch<='9')bits=font[26+ch-'0'][y];
  if(ch=='-'&&y==3)bits=14;
  if(ch=='.'&&y==6)bits=4;
  unsigned at=offset(col,176+y);c->frame[at]=(uint8_t)~(bits<<2);c->frame[6144+at]=0xf8;
 }
}
/* Coherent pixel dither; never randomize it from frame to frame. */
static const uint8_t bayer[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
/* Snow uses an independent random stream: changing scenery cannot change fire. */
static uint64_t snow_bits[104];
static uint32_t snow_rng;
typedef struct {float x,y,u,v;unsigned near;} snowflake;
static snowflake flakes[SNOW_N];
static float snow_wind,snow_target,snow_timer;
static uint32_t decoration_error[8][9];
static const uint8_t decoration_indices[9]={0,5,6,7,8,12,13,14,15};
static const uint8_t role_index[8]={0,7,6,13,14,12,5,15};
static float snow_random(void){snow_rng^=snow_rng<<13;snow_rng^=snow_rng>>17;snow_rng^=snow_rng<<5;return (snow_rng&65535)*(1.0f/65535);}
static void new_flake(snowflake *f,unsigned initial){
 float depth=snow_random();unsigned festive=holiday==SCENE_FESTIVE;
 f->x=(festive?230:206)+snow_random()*(festive?22:44);
 f->y=initial?(festive?46:34)+snow_random()*(festive?69:93):(festive?44:32)-snow_random()*4;
 f->v=3+depth*10+snow_random()*2;f->u=(snow_random()-.5f)*2;f->near=depth>.72f;
}
static void snow_step(void){
 const float dt=1.0f/30;
 snow_timer-=dt;
 if(snow_timer<=0){snow_target=(snow_random()-.5f)*4;snow_timer=1+snow_random()*2.5f;}
 snow_wind+=(snow_target-snow_wind)*.015f;
 unsigned festive=holiday==SCENE_FESTIVE;float left=festive?230:206,width=festive?22:44,bottom=festive?116:128;
 for(unsigned j=0;j<SNOW_N;j++){
  snowflake *f=&flakes[j];f->u+=(snow_wind*(f->near?1:.6f)+draft*.4f-f->u)*.02f;
  f->x+=f->u*dt;f->y+=f->v*dt;
  if(f->x<left)f->x+=width;
  if(f->x>=left+width)f->x-=width;
  if(f->y>=bottom)new_flake(f,0);
 }
}
static void photo_boundary(ac_call *c,unsigned capture){
 for(unsigned y=0;y<176;y++){
  unsigned l=photo_bounds[y*2],r=photo_bounds[y*2+1];if(!r)continue;
  unsigned columns[2]={l>>3,(r-1)>>3};
  for(unsigned j=0;j<2;j++){
   unsigned xb=columns[j],at=offset(xb,y);
   if(capture){photo_edge[y][j*2]=c->frame[at];photo_edge[y][j*2+1]=c->frame[6144+at];continue;}
   if(j==1&&columns[0]==xb)continue;
   if(columns[0]!=columns[1]&&((j==0&&!(l&7))||(j==1&&!(r&7))))continue;
   if(!(l&7)&&!(r&7))continue;
   unsigned saved=photo_edge[y][j*2],attr=photo_edge[y][j*2+1],bank=(attr>>6)*16;
   unsigned high=c->palette[bank+(attr&7)]>c->palette[bank+8+((attr>>3)&7)];
   unsigned fire=c->frame[at],fa=c->frame[6144+at],fb=(fa>>6)*16;
   for(unsigned k=0;k<8;k++)if(xb*8+k>=l&&xb*8+k<r){
    unsigned value=levels[(fire&(128>>k))?fb+(fa&7):fb+8+((fa>>3)&7)];
    unsigned lit=value*16>(unsigned)bayer[(y&3)*4+((xb*8+k)&3)]*31;
    if(lit==high)saved|=128>>k;else saved&=~(128u>>k);
   }
   c->frame[at]=(uint8_t)saved;c->frame[6144+at]=(uint8_t)attr;
  }
 }
}
/* Shared by ECM and mode 9: decorations sit above the enclosed firebox. */
static unsigned festive_open(unsigned x,unsigned y){
 return x>=32&&x<224&&y>=58&&y<170;
}
static unsigned festive_pixel(int x,int y){
 if(y<20&&x>=16&&x<240){
  int p=(x-16)%48,centre=6+p*(48-p)/180,dy=y-centre;if(dy<0)dy=-dy;
  /* Individual needles and separated bulbs: no solid eight-pixel ribbons. */
  if(x%23<2&&y==centre+5)return ((x/23)&1)?3:4;
  if(dy<=1||((x+y)%6==0&&dy<4))return ((x*13+y*7)%5)?1:2;
 }
 if(y>=20&&y<49&&((x>=36&&x<52)||(x>=204&&x<220))){
  int u=x-(x<100?36:204),v=y-20;
  if(x>100)u=15-u;
  if(v<6&&u>=5&&u<=14){if((v==0||v==5)&&(u==5||u==14))return 0;return v==4&&u%3==0?6:5;}
  if(v>=6&&v<21&&u>=7&&u<=12)return u==12?7:3;
  if(v>=20&&v<=27&&u>=1&&u<=13){
   if((v==20&&u<7)||(u<3&&(v<22||v>25))||(v==27&&(u<3||u>10))||(u==13&&v>24))return 0;
   return u>=12||v>=26?7:3;
  }
 }
 if(x<32&&y>=76&&y<170){
  int dx=x-15;if(dx<0)dx=-dx;
  int dy=y-82;if(dy<0)dy=-dy;
  if((x==15&&dy<4)||(y==82&&dx<4)||(dx==1&&dy==1))return 4;
  if(y>=89&&y<151){
   int width=(y-87)/5+((y-89)%17)/5;
   if(dx<=width){
    if((y==111&&x==14)||(y==126&&x==18)||(y==141&&x==12))return 3;
    if((y==117&&x==16)||(y==133&&x==13)||(y==145&&x==20))return 4;
    return ((x*13+y*7)%11<3||x<12)?2:1;
   }
  }
  if(y>=151&&y<159&&x>=13&&x<17)return 2;
  if(y>=158&&y<168&&x>=3&&x<13)return x==7||y==161?4:3;
  if(y>=160&&y<170&&x>=18&&x<29)return x==23||y==163?3:4;
 }
 return 0;
}
static unsigned stone_pixel(int x,int y){
 if(y>=19&&y<26&&x>=8&&x<196){if(y==19||y==25||x==8||x==195)return 7;return y==20?4:3;}
 if(y>=26&&y<170&&x>=16&&x<192&&!(x>=32&&x<176&&y>=44)){
  int row=(y-26)/13,py=(y-26)%13,px=(x+row*9)%23;
  if(x==16||x==191||x==31||x==176||py==0||px==0)return 6;
  if((py==1||py==12)&&(px<2||px>20))return 6;
  unsigned grain=(unsigned)(x*73+y*127);grain^=grain>>3;
  if(py==1||(grain&31)==0)return 1;
  if(py==12||(grain&15)==1)return 6;
  return 2;
 }
 if(y>=170&&y<178&&x>=8&&x<196){if(y==170)return 1;if(y==177)return 6;return (x+y*3)%19==0?1:2;}
 /* Warm wood trim around the outside window. The panes are drawn separately. */
 if(x>=200&&x<256&&y>=26&&y<136&&!(x>=204&&x<=251&&y>=30&&y<=131))return x==200||y==26||y==135?7:3;
 return 0;
}
/* Rounded opening and radial voussoir arch inspired by the supplied castle
 * photograph. Texture is deterministic code-generated stone, not a photo asset. */
static unsigned castle_open(int x,int y){
 if(holiday==SCENE_PHOTO)return y>=0&&y<176&&photo_bounds[y*2+1]&&x>=photo_bounds[y*2]&&x<photo_bounds[y*2+1];
 int dx=x-128,dy=y-104;
 return y<174&&x>=48&&x<208&&(y>=104||dx*dx*2916+dy*dy*6400<18662400);
}
static unsigned castle_pixel(int x,int y){
 if(y>=178)return 0;
 if(castle_open(x,y))return 0;
 if(holiday==SCENE_PHOTO)return 0;
 int dx=x-128,dy=y-104,ax=dx<0?-dx:dx;
 unsigned grain=(unsigned)(x*374761393u+y*668265263u);grain=(grain^(grain>>13))*1274126177u;grain^=grain>>16;
 unsigned face=2;
 if(y<104&&dx*dx*6724+dy*dy*11664<78428736){
  int angle=512+dx*512/(104-y+ax+1),joint=angle%80;
  if(joint<4)return 6;
  if(dx*dx*3249+dy*dy*6889<22382361)return 6;
  face=((angle/80)&1)?1:2;
 }else if(y>=104&&ax>=80&&ax<108){
  int row=(y-104)/19,py=(y-104)%19;
  if(py<2||ax==80||ax==107)return 6;
  face=((row+(x>128))%3)?2:1;
 }else{
  int row=y/23,px=(x+row*17)%37,py=(y+(x/37)%2)/23;
  (void)py;
  if((y+(x/37)%2)%23<2||px<2)return 6;
  face=((row*13+(x+row*17)/37*7)%5)<2?1:2;
 }
 if((grain&63)==0)return 5;
 if((grain&15)==1)return face==1?2:1;
 if((grain&31)==3)return 6;
 return face;
}
static void scene_palette(ac_call *c){
 const uint8_t slots[7]={5,6,7,12,13,14,15};
 const uint8_t festive[7]={0x49,0x40,0x80,255,0x1c,0xb8,0x0c};
 const uint8_t stone[7]={0,0x6d,0xb6,255,0x50,0x94,0x6d};
 const uint8_t original[7]={0,0x6d,0xb6,255,0x6d,0xb8,0xb6};
 const uint8_t *colors=holiday==SCENE_PHOTO?original:(holiday==SCENE_STONE||holiday==SCENE_CASTLE)?stone:festive;
 for(unsigned j=0;j<7;j++){levels[slots[j]]=255;c->palette[slots[j]]=colors[j];}
 if(holiday==SCENE_PHOTO&&!photo_loaded){c->palette[13]=3;c->palette[14]=0xa5;}
 for(unsigned role=0;role<8;role++)for(unsigned endpoint=0;endpoint<9;endpoint++){
  unsigned a=c->palette[role_index[role]],b=c->palette[decoration_indices[endpoint]];
  int dr=(int)((a>>2)&7)-(int)((b>>2)&7),dg=(int)(a>>5)-(int)(b>>5),db=(int)(a&3)-(int)(b&3);
  decoration_error[role][endpoint]=(dr*dr+dg*dg+db*db*4)*(role==3||role==4||role==5?2u:1u);
 }
}
static void holiday_scene(ac_call *c){
 if(holiday==SCENE_PHOTO){if(photo_loaded)photo_boundary(c,0);castle_dirty=0;return;}
 unsigned stone=holiday==SCENE_STONE,castle=holiday==SCENE_CASTLE||holiday==SCENE_PHOTO;
 static const uint8_t festive_regions[5][4]={{2,0,30,20},{4,20,7,49},{25,20,28,49},{0,76,4,170},{28,40,32,118}};
 static const uint8_t stone_regions[4][4]={{1,19,25,26},{2,26,24,44},{2,44,4,170},{22,44,24,170}};
 /* Stone surround, hearth slab and window trim share the same per-pixel fitter. */
 unsigned count=castle?1:stone?6:5;
 for(unsigned r=0;r<count;r++){
  unsigned left,top,right,bottom;
  if(castle){left=0;top=0;right=32;bottom=176;}
  else if(!stone){left=festive_regions[r][0];top=festive_regions[r][1];right=festive_regions[r][2];bottom=festive_regions[r][3];}
  else if(r<4){left=stone_regions[r][0];top=stone_regions[r][1];right=stone_regions[r][2];bottom=stone_regions[r][3];}
  else if(r==4){left=1;top=170;right=25;bottom=178;}
  else {left=25;top=26;right=32;bottom=136;}
  for(unsigned y=top;y<bottom;y++)for(unsigned xb=left;xb<right;xb++){
  if(castle&&!castle_dirty){
   unsigned l=castle_left[y],r=castle_right[y],a=xb*8,b=a+8;
   if(!r||b<=l||a>=r||(a>=l&&b<=r))continue;
  }
  unsigned roles[8],visible=0;uint8_t hist[8]={0};
  for(unsigned k=0;k<8;k++){unsigned role=castle?castle_pixel(xb*8+k,y):stone?stone_pixel(xb*8+k,y):festive_pixel(xb*8+k,y);roles[k]=role;hist[role]++;visible|=role;}
  if(!visible)continue;
  if(castle){
   unsigned at=offset(xb,y),attribute=c->frame[6144+at],bank=(attribute>>6)*16;
   for(unsigned k=0;k<8;k++)if(!roles[k]){
    unsigned index=(c->frame[at]&(128>>k))?bank+(attribute&7):bank+8+((attribute>>3)&7);
    if(c->palette[index]){hist[0]--;roles[k]=4;hist[4]++;}
   }
  }
  /* Fit each actual pixel to two endpoints in the decoration CLUT. Crucially,
   * do not recolour the union of all shapes to a cell-wide winning colour. */
  unsigned best=~0u,best_ink=0,best_paper=4;
  for(unsigned i=0;i<4;i++)for(unsigned p=4;p<9;p++){
   unsigned error=0;
   for(unsigned role=0;role<8;role++)if(hist[role]){
    unsigned a=decoration_error[role][i],b=decoration_error[role][p];
    error+=hist[role]*(a<b?a:b);
   }
   if(error<best){best=error;best_ink=i;best_paper=p;}
  }
  unsigned bits=0;
  for(unsigned k=0;k<8;k++)if(decoration_error[roles[k]][best_ink]<=decoration_error[roles[k]][best_paper])bits|=128>>k;
  unsigned at=offset(xb,y);c->frame[at]=(uint8_t)bits;
  c->frame[6144+at]=(uint8_t)(decoration_indices[best_ink]|((decoration_indices[best_paper]-8)<<3));
  }
 }
 if(castle){castle_dirty=0;return;}
 /* A fixed black/white CLUT prevents colour-fit flicker. Flakes retain their
  * brightness throughout life; near flakes occupy two pixels, far ones one. */
 for(unsigned y=0;y<104;y++)snow_bits[y]=0;
 int left=stone?204:228,right=stone?251:254,top=stone?30:44,bottom=stone?131:117;
 for(unsigned j=0;j<SNOW_N;j++){
  snowflake *f=&flakes[j];int x=(int)f->x,y=(int)f->y;
  if(x<=left||x>=right||y<=top||y>=bottom)continue;
  snow_bits[y-top]|=1ull<<(x-left);
  if(f->near&&y+1<bottom)snow_bits[y+1-top]|=1ull<<(x-left);
 }
 for(int y=top;y<=bottom;y++)for(int xb=left/8;xb<=right/8;xb++){
  unsigned bits=255;
  for(int k=0;k<8;k++){
   int x=xb*8+k;if(x<left||x>right)continue;
   int frame=x==left||x==right||y==top||y==bottom||x==(left+right)/2||y==(top+bottom)/2;
   if(frame||(snow_bits[y-top]&(1ull<<(x-left))))bits&=~(128u>>k);
  }
  unsigned at=offset((unsigned)xb,(unsigned)y);c->frame[at]=(uint8_t)bits;c->frame[6144+at]=0x20;
 }
}
static unsigned pixel(int x,int y){
 if(x>=32&&x<224&&y>=4&&y<172){
  unsigned mx=map_x[x-32],my=map_y[y-4],ix=mx>>8,iy=my>>8,fx=mx&255,fy=my&255,k=iy*W+ix;
  unsigned a=image_heat[k]*(256-fx)+image_heat[k+1]*fx,b=image_heat[k+W]*(256-fx)+image_heat[k+W+1]*fx;
  unsigned intensity=((a*(256-fy)+b*fy)>>16);
  /* Charred foreground logs mask the roots, with slow glowing fissures. */
  if(y>151&&y<169&&x>44&&x<212){
   int tilt=((x/52)&1)?(x%52)/9:5-(x%52)/9;
   if(y>155-tilt&&y<163-tilt){unsigned crack=(unsigned)(x*13+y*29);return (crack%23<3)?(intensity>180?12:7):0;}
  }
  unsigned q=intensity>>5;
  if(q<31&&(intensity&31)>(unsigned)bayer[(y&3)*4+(x&3)]*2+1)q++;
  return q;
 }
 /* Restrained static hearth; leave the animation budget to the fire. */
 if(y>=172&&y<179&&x>=24&&x<232)return 3;
 return 0;
}
static void render(ac_call *c){
 /* Quantize once per simulation cell; integer bilinear reconstruction replaces
  * four floating-point texture samples for every output pixel. */
 for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
  float fade=clamp(y*.125f,0,1)*clamp(x*.25f,0,1)*clamp((W-1-x)*.25f,0,1);
  image_heat[y*W+x]=(uint16_t)clamp((heat[y*W+x]-.10f)*528*fade,0,992);
 }
 for(unsigned i=0;i<6144;i++)ember_bits[i]=0;
 for(unsigned j=0;j<24;j++)if(embers[j].life>0){
  ember *e=&embers[j];unsigned x=(unsigned)e->x,y=(unsigned)e->y;
  if(holiday==SCENE_FESTIVE){
   if(x<32||x>=224||y<4||y>=172)continue;
   y=58+(y-4)*2/3;
   if(!festive_open(x,y))continue;
  }
  if(holiday==SCENE_STONE){x=32+(x-32)*144/192;y=44+(y-4)*126/168;}
  if(holiday==SCENE_PHOTO){x=56+(x-32)*144/192;y=50+(y-4)*126/168;if(!castle_open(x,y))continue;}
  if(holiday==SCENE_CASTLE){x=48+(x-32)*160/192;y=50+(y-4)*124/168;if(!castle_open(x,y))continue;}
  unsigned at=y*32+(x>>3);
  unsigned brightness=9+(unsigned)(22*e->life/e->initial);
  ember_bits[at]|=128>>(x&7);EMBER_SET(at,brightness);
  if(e->v< -45&&y+1<(holiday==SCENE_FESTIVE?170u:172u)){ember_bits[at+32]|=128>>(x&7);EMBER_SET(at+32,brightness>8?brightness-8:1);}
 }
 unsigned winter=holiday==SCENE_STONE,photo=holiday==SCENE_PHOTO,castle=holiday==SCENE_CASTLE||photo,festive=holiday==SCENE_FESTIVE;
 for(unsigned y=0;y<192;y++)for(unsigned xb=0;xb<32;xb++){
  if(castle&&!castle_dirty&&y<176){
   unsigned l=castle_left[y],r=castle_right[y];if(!r||xb*8+8<=l||xb*8>=r)continue;
  }
  unsigned values[8],lo=31,hi=0;
  unsigned active=festive?festive_open(xb*8,y):photo?(xb>=7&&xb<25&&y>=50&&y<176):castle?(xb>=6&&xb<26&&y>=50&&y<174):!winter||(xb>=4&&xb<22&&y>=44&&y<170);
  unsigned sample_y=active?(festive?4+(y-58)*3/2:photo?winter_y[y-50]:castle?castle_y[y-50]:winter?winter_y[y-44]:y):y;
  for(unsigned k=0;k<8;k++){
   unsigned screen_x=xb*8+k,v=0;
   if(active&&(!castle||castle_open(screen_x,y)))v=pixel(photo?winter_x[screen_x-56]:castle?castle_x[screen_x-48]:winter?winter_x[screen_x-32]:screen_x,sample_y);
   if((ember_bits[y*32+xb]&(128>>k))&&EMBER_GET(y*32+xb)>v)v=EMBER_GET(y*32+xb);
   values[k]=v;if(v<lo)lo=v;if(v>hi)hi=v;
  }
  if(lo==hi){unsigned a=fit[lo*32+hi],bank=(a>>6)*16;
   int di=(int)lo-levels[bank+(a&7)],dp=(int)lo-levels[bank+8+((a>>3)&7)];
   unsigned at=offset(xb,y);c->frame[at]=di*di<=dp*dp?255:0;c->frame[6144+at]=a;continue;
  }
  unsigned best=~0u,attr=0,bits=0;
  for(unsigned l=lo;l<=lo+1&&l<=hi;l++)for(unsigned h=hi;h+1>=hi&&h>=l;h--){
   unsigned at=fit[l*32+h],bank=(at>>6)*16,il=levels[bank+(at&7)],pl=levels[bank+8+((at>>3)&7)];
   unsigned error=0,b=0;
   for(unsigned k=0;k<8;k++){int di=(int)values[k]-(int)il,dp=(int)values[k]-(int)pl;unsigned ei=di*di,ep=dp*dp;if(ei<=ep){b|=128>>k;error+=ei;}else error+=ep;}
   if(error<best){best=error;attr=at;bits=b;}
   if(h==0)break;
  }
  /* Spatial coverage within each 8x1 cell, not one quantized flat stripe. */
  unsigned bank=(attr>>6)*16,ink=levels[bank+(attr&7)],paper=levels[bank+8+((attr>>3)&7)];bits=0;
  for(unsigned k=0;k<8;k++){
   int delta=(int)ink-(int)paper,position=(int)values[k]-(int)paper;
   if(delta<0){delta=-delta;position=-position;}
   if(!delta||position*16>(int)(bayer[(y&3)*4+((xb*8+k)&3)]*delta))bits|=128>>k;
  }
  unsigned at=offset(xb,y);c->frame[at]=bits;c->frame[6144+at]=attr;
 }
 if(holiday)holiday_scene(c);
 /* Own the complete overlay strip, including the rightmost scene glyph.
  * The Z80 client also clears this strip once when visibility changes to off. */
 for(unsigned y=176;y<191;y++)for(unsigned x=0;x<32;x++){
  unsigned at=offset(x,y);c->frame[at]=0;c->frame[6144+at]=0;
 }
 /* Six bars: draft, fuel, air, turbulence, speed, holiday. */
 float controls[6]={(draft+2)*.25f,feed*.5f,air*.5f,curl*.125f,(dynamics-.5f)/3.5f,holiday*.25f};
 if(ui_ms)for(unsigned j=0;j<6;j++)for(unsigned x=0;x<4;x++)for(unsigned y=184;y<189;y++){
  unsigned at=offset(1+j*5+x,y);c->frame[at]=(x<controls[j]*4)?0:255;
  c->frame[6144+at]=0xd8; /* black ink / gold paper in broad bank */
  if(j==selected&&y==188){c->frame[at]=0;c->frame[6144+at]=0xf8;}
 }
 if(ui_ms){
  if(sound_message)text(c,sound_on==0?"SOUND OFF":sound_on==1?"EMBER POPS":"CRACKLE AND POPS",6);
  else{
   const char *names[6]={"DRAFT","FUEL","AIR","TURBULENCE","SPEED","SCENE"};text(c,names[selected],2);
   if(selected==5)text(c,holiday==SCENE_PHOTO?"ORIGINAL":holiday==SCENE_CASTLE?"GENERATED":holiday==SCENE_STONE?"STONE":holiday==SCENE_FESTIVE?"FESTIVE":"STANDARD",18);
   else {float v=selected==0?draft:selected==1?feed:selected==2?air:selected==3?curl:dynamics;char value[7];unsigned n=(unsigned)(ab(v)*100+.5f);value[0]=v<0?'-':' ';value[1]='0'+n/100;value[2]='.';value[3]='0'+n/10%10;value[4]='0'+n%10;value[5]=0;text(c,value,20);}
  }
 }
 /* Invisible metadata: both endpoints of these two cells are true black.
  * Fire-specific Z80 client reads it after drawing to synchronize AY pops. */
 c->frame[offset(29,191)]=ui_ms?1:0;
 c->frame[6144+offset(29,191)]=0;
 c->frame[offset(30,191)]=sound_on;c->frame[offset(31,191)]=(uint8_t)pop_sequence;
 c->frame[6144+offset(30,191)]=c->frame[6144+offset(31,191)]=0;
}
__attribute__((section(".text.entry")))
void entry(const ac_services *api,ac_call *c){
 (void)api;
 if(c->event==AC_INIT){
  rng=0x6a09e667;feed=1;air=1;curl=4;draft=.5f;accum=0;boost=0;ticks=lastkeys=selected=paused=holiday=0;
  pop_sequence=sound_on=ui_ms=sound_message=0;dynamics=2;tick_fraction=0;castle_dirty=1;photo_loaded=photo_received=0;
  for(unsigned y=0;y<176;y++){
   castle_left[y]=castle_right[y]=0;
   for(unsigned x=0;x<256;x++)if(castle_open(x,y)){if(!castle_right[y])castle_left[y]=(uint8_t)x;castle_right[y]=(uint8_t)(x+1);}
  }
  for(unsigned x=0;x<192;x++)map_x[x]=(uint16_t)(x*(W-1)*256/192);
  for(unsigned y=0;y<168;y++)map_y[y]=(uint16_t)(y*(H-1)*256/168);
  for(unsigned x=0;x<144;x++)winter_x[x]=(uint8_t)(32+x*4/3);
  for(unsigned y=0;y<126;y++)winter_y[y]=(uint8_t)(4+y*4/3);
  for(unsigned x=0;x<160;x++)castle_x[x]=(uint8_t)(32+x*6/5);
  for(unsigned y=0;y<124;y++)castle_y[y]=(uint8_t)(4+y*42/31);
  pop_wait=30;pop_burst=0;for(unsigned j=0;j<24;j++)embers[j].life=0;
  for(unsigned j=0;j<9;j++){source[j]=.4f;source_target[j]=0;source_wait[j]=0;}
  for(unsigned j=0;j<81;j++){eddy[j]=random01()*2-1;eddy_target[j]=0;eddy_wait[j]=0;}
  for(int i=0;i<N;i++)heat[i]=fuel[i]=vx[i]=vy[i]=nh[i]=nf[i]=nx[i]=ny[i]=0;
  /* Four overlapping 16-entry thermal banks. Bank 3 spans the full range
   * for silhouettes; the others retain finer local gradients. All 64 ULA+
   * registers are assigned, with hardware-quantized blackbody-like colours. */
  for(unsigned i=0;i<64;i++){
   unsigned bank=i/16,k=i%16,t=bank==3?k*31/15:bank*8+k;
   levels[i]=t;
   unsigned r=t<10?t*7/10:7,g=t<10?0:t<24?(t-10)*7/14:7,b=t<24?0:(t-24)*3/7;
   c->palette[i]=(g<<5)|(r<<2)|b;
  }
  levels[8]=0;c->palette[8]=0; /* invisible metadata and true-black paper */
  /* A dedicated decorative CLUT provides black, gray, two foliage greens,
   * white, red and gold. These slots never enter thermal endpoint fitting. */
  scene_palette(c);
  snow_rng=0xbb67ae85;snow_wind=snow_target=snow_timer=0;
  for(unsigned j=0;j<SNOW_N;j++)new_flake(&flakes[j],1);
  for(unsigned lo=0;lo<32;lo++)for(unsigned hi=0;hi<32;hi++){
   unsigned best=~0u,attr=0;
   for(unsigned bank=0;bank<4;bank++)for(unsigned ink=0;ink<8;ink++)for(unsigned paper=0;paper<8;paper++){
    if(bank==0&&(paper>=4||ink>=5))continue; /* gray border is not a flame endpoint */
    int i=levels[bank*16+ink],p=levels[bank*16+8+paper];
    int a=(int)lo-i,b=(int)lo-p,c=(int)hi-i,d=(int)hi-p;
    unsigned e=(a*a<b*b?a*a:b*b)+(c*c<d*d?c*c:d*d);
    if(e<best){best=e;attr=(bank<<6)|(paper<<3)|ink;}
   }
   fit[lo*32+hi]=attr;
  }
  return;
 }
 /* A bounded photo packet uploads directly into the existing frame buffer.
  * The Z80 retains the full-resolution original in HOME RAM between scenes. */
 if(c->input_bytes>=56&&c->input[1]==0xf2){
  unsigned off=c->input[2]|((unsigned)c->input[3]<<8);
  if(holiday==SCENE_PHOTO&&off==photo_received&&off+48<=c->frame_bytes){
   if(api&&api->copy)api->copy(c->frame+off,c->input+8,48);
   else {volatile uint8_t *dst=c->frame+off;for(unsigned j=0;j<48;j++)dst[j]=c->input[8+j];}
   photo_received+=48;
   if(photo_received==12288){photo_boundary(c,1);photo_loaded=1;castle_dirty=0;scene_palette(c);}
  }
  return;
 }
 unsigned previous_scene=holiday;
 unsigned keys=c->keys,edge=keys&~lastkeys;lastkeys=keys;
 float dt=clamp(c->dt_ms*.001f,.01f,.12f);
 unsigned elapsed=(unsigned)(dt*1000);ui_ms=ui_ms>elapsed?ui_ms-elapsed:0;
 if(keys&15){ui_ms=3000;sound_message=0;}
 if(edge&32){sound_on=(sound_on+1)%3;ui_ms=2500;sound_message=1;}
 /* Stock client: O/P adjust selected value; Q/A select; Space stokes.
  * Selecting only on edges lets joystick movement serve the same controls. */
 if(edge&4)selected=(selected+5)%6;
 if(edge&8)selected=(selected+1)%6;
 float change=((keys&2)?1.0f:0)-((keys&1)?1.0f:0);
 if(selected==0)draft=clamp(draft+change*dt*1.5f,-2,2);
 if(selected==1)feed=clamp(feed+change*dt,0,2);
 if(selected==2)air=clamp(air+change*dt,0,2);
 if(selected==3)curl=clamp(curl+change*dt*4,0,8);
 if(selected==4)dynamics=clamp(dynamics+change*dt*.75f,.5f,4);
 if(selected==5&&(edge&2))holiday=(holiday+1)%5;
 if(selected==5&&(edge&1))holiday=(holiday+4)%5;
 if(edge&16){boost=3;pop_burst=8;}
 /* Optional absolute controls, shared with the desktop preview. */
 if(c->input_bytes>=8&&c->input[0]==0xf1){
  float old_values[4]={draft,feed,air,curl};unsigned old_holiday=holiday;float old_speed=dynamics;
  draft=((int)c->input[1]-100)*.02f;feed=c->input[2]*.01f;air=c->input[3]*.01f;curl=c->input[4]*.04f;
  draft=clamp(draft,-2,2);feed=clamp(feed,0,2);air=clamp(air,0,2);curl=clamp(curl,0,8);
  paused=c->input[5]&1;holiday=c->input[6]<=4?c->input[6]:0;
  float new_values[4]={draft,feed,air,curl};
  for(unsigned j=0;j<4;j++)if(ab(new_values[j]-old_values[j])>.001f){selected=j;ui_ms=3000;sound_message=0;}
  unsigned speed=c->input[7]+(c->input_bytes>=9?((unsigned)c->input[8]<<8):0);
  if(speed)dynamics=clamp(speed*.01f,.5f,4);
  if(ab(dynamics-old_speed)>.001f){selected=4;ui_ms=3000;sound_message=0;}
  if(holiday!=old_holiday){selected=5;ui_ms=3000;sound_message=0;}
 }
 if(holiday!=previous_scene){castle_dirty=1;photo_loaded=photo_received=0;
  if(holiday==SCENE_PHOTO||holiday==SCENE_CASTLE)for(unsigned y=0;y<176;y++){
   castle_left[y]=castle_right[y]=0;for(unsigned x=0;x<256;x++)if(castle_open(x,y)){if(!castle_right[y])castle_left[y]=(uint8_t)x;castle_right[y]=(uint8_t)(x+1);}
  }
  scene_palette(c);for(unsigned j=0;j<SNOW_N;j++)new_flake(&flakes[j],1);}
 if(!paused){accum+=dt;unsigned steps=0;while(accum>=1.0f/30&&steps++<4){step();accum-=1.0f/30;}}
#ifdef FIRE_RENDER_HOOK
 FIRE_RENDER_HOOK(c);
#else
 render(c);
#endif
}
