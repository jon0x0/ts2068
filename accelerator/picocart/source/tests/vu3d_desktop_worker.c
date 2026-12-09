/* Fast sustained-input harness. Rendering and PUSH compilation are real C;
 * the separate ARM integration test verifies the deployed instructions. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../modules/vu3d_accel.c"
static uint8_t image[65536],frame[12288],palette[64],input[64];
static volatile uint8_t *memory=image;
static bool frame_published;
static uint16_t compiled_sp_addr;
#include "../firmware/picocart/compiled_frame.inc"
static uint32_t tick(void){return 0;}
static ac_services services={2,sizeof(ac_services),tick,memcpy,memset,memcmp,sinf,cosf,tanf,expf,sqrtf,floorf,fabsf,fminf,fmaxf,ceilf};
int main(void){
 ac_call call={2,sizeof(ac_call),AC_INIT,frame,palette,sizeof frame,sizeof palette,16,16,input,sizeof input,0,0,0};
 entry(&services,&call);call.event=AC_RUN;input[1]=2;
 while(fread(model,1,sizeof model,stdin)==sizeof model){
  if(fread(image,1,sizeof image,stdin)!=sizeof image)return 2;
  entry(&services,&call);
  compiled_sp_addr=image[0xb116]|image[0xb117]<<8;
  compiled_format=image[0xb118];compiled_top=24;compiled_bottom=184;frame_published=false;
  compile_frame(frame);
  if(fwrite(image,1,sizeof image,stdout)!=sizeof image)return 3;
  fflush(stdout);
 }
 return 0;
}
