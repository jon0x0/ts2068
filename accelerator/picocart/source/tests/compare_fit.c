#include "coprocessor.h"
#include <stdio.h>
#include <time.h>
int main(int argc,char **argv){
 (void)argc;uint8_t frame[12288],palette[64];FILE *f=fopen(argv[1],"wb");
 terrain_palette(palette);terrain_reset();clock_t begin=clock();
 for(unsigned i=0;i<48;i++){
  terrain_step(i<12?2:i<24?4:i<36?1:8,100);
  terrain_render(frame,argc>2?2:1);fwrite(frame,1,sizeof frame,f);
 }
 fclose(f);printf("48 mixed bank/pitch high/low frames: %.3f seconds\n",(double)(clock()-begin)/CLOCKS_PER_SEC);
}
