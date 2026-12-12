#include "coprocessor.h"
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
int main(int argc,char **argv){
 if(argc>1&&!strcmp(argv[1],"--protocol")){
#ifdef CP_TIMING_WORK
  puts("MBEMU2");return 0;
#else
  puts("MBEMU1");return 0;
#endif
 }
#ifdef _WIN32
 _setmode(_fileno(stdout),_O_BINARY);
#endif
 setvbuf(stdout,NULL,_IONBF,0);
 unsigned char output[12356];
 unsigned k,dt,q,last=0;
 while(scanf("%u %u %u",&k,&dt,&q)==3){
  q=q>=1&&q<=4?q:4;
  if(q!=last){terrain_reset();last=q;}
  terrain_palette(output);terrain_step(k,dt);terrain_render(output+64,q);
  memset(output+12352,0,4);
  if(fwrite(output,1,sizeof output,stdout)!=sizeof output)return 3;
#ifdef CP_TIMING_WORK
  uint32_t work[3];uint8_t encoded[12];terrain_timing_work(work);
  for(unsigned i=0;i<3;i++)for(unsigned j=0;j<4;j++)encoded[i*4+j]=work[i]>>(8*j);
  if(fwrite(encoded,1,sizeof encoded,stdout)!=sizeof encoded)return 3;
#endif
 }return 0;
}
