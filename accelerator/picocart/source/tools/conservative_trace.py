from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();a=s.index('static uint8_t sample_ray');b=s.index('    float dx=',a)
head='''#ifdef CP_TRACE_TEST
static float (*trace_fixture)(float,float);
#endif
static float trace_height(float x,float z){
#ifdef CP_TRACE_TEST
 if(trace_fixture)return trace_fixture(x,z);
#endif
 return height(x,z);
}
/* Cubic value-noise has partial derivatives bounded by 1.5 per cell.
 * The three terrain terms bound |dh/dx| and |dh/dz| by 4.6365.
 * A clearance-based step using 5 per axis therefore cannot jump through
 * a narrow crest, unlike a minimum 2-world-unit distance step. */
static int trace_surface(float rx,float ry,float rz,float *distance){
 float d=0;
 if(altitude>113){
  if(ry>=0)return 0;
  d=(altitude-113)/(-ry);
 }
 float bound=5*(fabsf(rx)+fabsf(rz))+fabsf(ry);
 if(bound<.000001f)return 0;
 while(d<650){
  float ray_height=altitude+ry*d;
  if(ry>0 && ray_height>113)return 0;
  float gap=ray_height-trace_height(px+rx*d,pz+rz*d);
  if(gap<=.002f){*distance=d;return 1;}
  float step=gap*.9f/bound,cap=2+d*.025f;
  if(step>cap)step=cap;
  d+=step;
 }
 return 0;
}
static uint8_t sample_ray(float rx,float ry,float rz,unsigned x,unsigned y,unsigned stride,int *hit){
 int sky=shade_level(10-ry*6,x,y,stride);
 uint8_t color=pal[48+(sky>>1)+(sky&1)*8];float d;
 *hit=trace_surface(rx,ry,rz,&d);
 if(*hit){
    float wx=px+rx*d,wz=pz+rz*d,h=height(wx,wz);
'''
s=s[:a]+head+s[b:];s=s.replace('color=pal[bank*16+(shade>>1)+(shade&1)*8];break;','color=pal[bank*16+(shade>>1)+(shade&1)*8];');s=s.replace('   }\n  }\n  return color;', ' }\n return color;',1);p.write_text(s)
