#define CP_TRACE_TEST
#include "../firmware/terrain.c"
#include <assert.h>
#include <stdio.h>
static float center,top;
static float narrow_crest(float x,float z){(void)x;float h=top-4*fabsf(z-center);return h>0?h:0;}
static float flat(float x,float z){(void)x;(void)z;return 0;}
int main(void){
 for(unsigned y=0;y<4;y++)for(unsigned x=0;x<4;x++)assert(shade_level(10.3f,x,y,0)==10);
 px=pz=0;altitude=10;trace_fixture=narrow_crest;
 unsigned cases=0;
 for(int i=0;i<100;i++){
  center=4+i*.137f;top=11;float d;
  assert(trace_surface(0,0,1,&d));
  assert(fabsf(d-(center-.25f))<.001f);cases++;
  top=10.01f;assert(trace_surface(0,0,1,&d));
  assert(fabsf(d-(center-.0025f))<.001f);cases++;
 }
 trace_fixture=flat;float d;assert(trace_surface(0,-.5f,1,&d));assert(fabsf(d-20)<.005f);
 assert(!trace_surface(0,.01f,1,&d));
 trace_fixture=0;
 for(int i=0;i<500;i++){
  float x=i*.137f-30,z=i*.291f-70,bound,exit;
  float h=bounded_height(x,z,.7f,.9f,&bound,&exit);
  assert(fabsf(h-height(x,z))<.0001f);
  float t=fminf(exit*.9f,.3f);
  assert(fabsf(height(x+.7f*t,z+.9f*t)-h)<=bound*t+.0002f);
 }
 unsigned comparisons=0;
 for(int pose=0;pose<4;pose++){
  px=pose*17;pz=pose*23;altitude=height(px,pz)+2;
  for(int ray=-4;ray<4;ray++){
   float ry=ray*.035f,hit_at;int found=trace_surface(.2f,ry,1,&hit_at);
   float reference=650;
   for(float t=0;t<650;t+=.01f)if(altitude+ry*t<=height(px+.2f*t,pz+t)){reference=t;break;}
   if(reference<650){assert(found);assert(hit_at<=reference+.02f);}
   if(found)assert(fabsf(altitude+ry*hit_at-height(px+.2f*hit_at,pz+hit_at))<.003f);
   comparisons++;
  }
 }
 printf("500 cell-bound checks and %u close-ground dense-reference rays: PASS\n",comparisons);
 terrain_reset();
 puts("200 narrow/grazing crest first-hit checks, flat ground and sky: PASS");
}
