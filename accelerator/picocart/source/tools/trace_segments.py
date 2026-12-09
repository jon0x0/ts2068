from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text().replace('#ifndef CP_NO_AA','#ifdef CP_ENABLE_AA');a=s.index(' noise_cache_entry *entry=');b=s.index(' float h00=entry',a);cache_body=s[a:b]+' return entry;\n';s=s[:a]+' noise_cache_entry *entry=noise_entry(ix,iz);\n'+s[b:];point=s.index('static float noise_cell');s=s[:point]+'static noise_cache_entry *noise_entry(int ix,int iz){\n'+cache_body+'}\n'+s[point:];s=s.replace('static float noise_cell(', 'static __attribute__((unused)) float noise_cell(').replace('static float bounded_height(', 'static __attribute__((unused)) float bounded_height(')
point=s.index('/* Cubic value-noise');s=s[:point]+'''typedef struct {float a,b,rx,rz,h00,h10,h01,h11,bx,bz;} ray_noise;
static void ray_noise_init(ray_noise *n,float x,float z,float rx,float rz,float *exit){
 int ix=(int)floorf(x),iz=(int)floorf(z);float a=x-ix,b=z-iz;
 if(rx<0&&a<.00001f){ix--;a+=1;}
 if(rz<0&&b<.00001f){iz--;b+=1;}
 noise_cache_entry *e=noise_entry(ix,iz);
 n->a=a;n->b=b;n->rx=rx;n->rz=rz;n->h00=e->h00;n->h10=e->h10;n->h01=e->h01;n->h11=e->h11;n->bx=e->bx;n->bz=e->bz;
 if(fabsf(rx)>.0000001f){float t=(rx>0?1-a:-a)/rx;if(t<*exit)*exit=t;}
 if(fabsf(rz)>.0000001f){float t=(rz>0?1-b:-b)/rz;if(t<*exit)*exit=t;}
}
static float ray_noise_value(const ray_noise *n,float t){
 float a=n->a+n->rx*t,b=n->b+n->rz*t;a=a*a*(3-2*a);b=b*b*(3-2*b);
 return (n->h00+(n->h10-n->h00)*a)*(1-b)+(n->h01+(n->h11-n->h01)*a)*b;
}
''' +s[point:];a=s.index(' while(d<650){',s.index('static int trace_surface'));b=s.index('\n return 0;\n}',a);s=s[:a]+''' while(d<650){
  ray_noise n[3];float exit=650-d,local=bound;
#ifdef CP_TRACE_TEST
  if(!trace_fixture)
#endif
  {
   float x=px+rx*d,z=pz+rz*d;
   ray_noise_init(n,x*.007f,z*.007f,rx*.007f,rz*.007f,&exit);
   ray_noise_init(n+1,x*.016f+31,z*.016f-17,rx*.016f,rz*.016f,&exit);
   ray_noise_init(n+2,x*.045f,z*.045f,rx*.045f,rz*.045f,&exit);
   float hx=62*.007f*n[0].bx+152*.016f*n[1].bx+5*.045f*n[2].bx;
   float hz=62*.007f*n[0].bz+152*.016f*n[1].bz+5*.045f*n[2].bz;
   local=hx*fabsf(rx)+hz*fabsf(rz)+fabsf(ry);
  }
  exit=fmaxf(exit,.0001f);
  float t=0,reciprocal=.9f/fmaxf(local,.000001f);
  for(;;){
   float at=d+t,ray_height=altitude+ry*at;
   if(ry>0&&ray_height>113)return 0;
   float h;
#ifdef CP_TRACE_TEST
   if(trace_fixture)h=trace_fixture(px+rx*at,pz+rz*at);
   else
#endif
   {
    float broad=ray_noise_value(n,t),ridge=1-fabsf(2*ray_noise_value(n+1,t)-1);
    h=8+broad*62+ridge*ridge*38+ray_noise_value(n+2,t)*5;
   }
   float gap=ray_height-h;
   if(gap<=.002f){*distance=at;return 1;}
   float step=gap*reciprocal,cap=2+at*.025f;
   if(step>cap)step=cap;
   if(t+step>=exit)break;
   t+=step;
  }
  d+=exit;
 }
''' +s[b:];p.write_text(s)
p=Path('tests/ridge_capture.c');s=p.read_text().replace('assert(partial>20);', '#ifdef CP_ENABLE_AA\n assert(partial>20);\n#else\n assert(partial==0);\n#endif\n');# directives must start a line
s=s.replace('assert(edges>100);#ifdef', 'assert(edges>100);\n#ifdef');p.write_text(s)
