#include "coprocessor.h"
#include <assert.h>
#include <stdio.h>
extern unsigned char terrain_debug_rgb[256*192],terrain_debug_hit[256*192],terrain_debug_coverage[256*192];
static unsigned off(unsigned x,unsigned y){return ((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|(x>>3);}
int main(void){unsigned char pal[64],frame[12288];unsigned edges=0,partial=0;
 for(int pose=0;pose<4;pose++){
  terrain_reset();terrain_palette(pal);
  for(int i=0;i<8;i++)terrain_step(pose&1?1:2,100);
  terrain_render(frame,pose<2?1:2);
  for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x+=8){
   unsigned mask=0,count=0,care=0;for(unsigned k=0;k<8;k++){unsigned cov=terrain_debug_coverage[y*256+x+k];assert(cov<=4);unsigned land=cov==4;mask=(mask<<1)|land;care=(care<<1)|(cov==0||cov==4);count+=land;partial+=cov>0&&cov<4;}
   if(count&&count<8){unsigned bits=frame[off(x,y)];assert((bits&care)==(mask&care)||(bits&care)==((mask^255)&care));edges++;}
  }
  if(pose==0){FILE*f=fopen("build/ridge-raw.grb","wb");assert(f);fwrite(terrain_debug_rgb,1,256*192,f);fclose(f);
   f=fopen("build/ridge.ecm","wb");assert(f);fwrite(pal,1,64,f);fwrite(frame,1,12288,f);fclose(f);}
 }
 assert(edges>100);
#ifdef CP_ENABLE_AA
 assert(partial>20);
#else
 assert(partial==0);
#endif
printf("%u partially covered antialiased pixels: PASS\n",partial);printf("ECM silhouette mask preserved in %u boundary cells, left/right bank, both resolutions: PASS\n",edges);
}
