#define CP_DIAGNOSTIC
#define CP_DESKTOP
#include "../firmware/terrain.c"
#include <assert.h>
#include <stdio.h>
#include <time.h>
static void test_depth_and_clipping(void){
 static uint8_t a[49152],b[49152];static uint16_t d[49152];
 mesh_vertex front[3]={{-1,-1,5,1,20,0},{1,-1,5,1,20,0},{0,1,5,1,20,0}};
 mesh_vertex back[3]={{-2,-2,10,0,95,0},{2,-2,10,0,95,0},{0,2,10,0,95,0}};
 memset(d,255,sizeof d);memset(a,0,sizeof a);
 mesh_triangle(front[0],front[1],front[2],a,d);mesh_triangle(back[0],back[1],back[2],a,d);
 assert(d[96*256+128]==160);
 memset(d,255,sizeof d);memset(b,0,sizeof b);
 mesh_triangle(back[0],back[1],back[2],b,d);mesh_triangle(front[0],front[1],front[2],b,d);
 assert(!memcmp(a,b,sizeof a));
 front[0].z=.5f;memset(d,255,sizeof d);mesh_triangle(front[0],front[1],front[2],a,d);
 unsigned count=0;for(unsigned i=0;i<49152;i++){if(d[i]!=65535){assert(d[i]>=31);count++;}}
 assert(count>100);
 front[1].z=front[2].z=.5f;memset(d,255,sizeof d);mesh_triangle(front[0],front[1],front[2],a,d);
 for(unsigned i=0;i<49152;i++)assert(d[i]==65535);
}
int main(void){
 uint8_t palette[64],frame[12288];terrain_palette(palette);test_depth_and_clipping();double elapsed[3]={0};
 for(unsigned method=0;method<3;method++)for(unsigned pose=0;pose<7;pose++){
  terrain_reset();terrain_palette(palette);
  if(pose==1)roll=.75f;
  if(pose==2)roll=-.75f;
  if(pose==3)pitch=-.5f;
  if(pose==4)pitch=.5f;
  if(pose==5){pz=65;altitude=height(px,pz)+3;pitch=.05f;}
  if(pose==6){heading=2.4f;pz=140;px=-120;altitude=100;roll=-.6f;pitch=-.2f;}
  clock_t start=clock();terrain_render(frame,method?method+2:1);elapsed[method]+=(double)(clock()-start)/CLOCKS_PER_SEC;
  unsigned land=0,edges=0;
  for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x++){
   unsigned v=terrain_debug_coverage[y*256+x];assert(v==0||v==4);land+=v==4;
   if(x&&terrain_debug_coverage[y*256+x-1]!=v)edges++;
  }
  printf("method %u pose %u land %u edges %u\n",method,pose,land,edges);
  if(pose==0){assert(land>0&&land<49152);assert(edges>0);}
  char name[80];snprintf(name,sizeof name,"build/%s-pose-%u.ecm",method==2?"mesh-fast":method?"mesh":"ray",pose);
  FILE*f=fopen(name,"wb");assert(f);fwrite(palette,1,64,f);fwrite(frame,1,12288,f);fclose(f);
 }
 printf("Seven poses, original resolution: ray %.3f s; mesh %.3f s; ratio %.2fx\n",elapsed[0],elapsed[1],elapsed[0]/elapsed[1]);
 printf("20fps-target geometry, same display sampling: %.3f s across seven views\n",elapsed[2]);
 puts("Bank, pitch, near terrain, alternate heading, coverage and bounds: PASS");
}
