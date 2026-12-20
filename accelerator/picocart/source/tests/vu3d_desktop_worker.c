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
#ifdef VU3D_CPU_FAST
#define CP_PUSH_ATTRIBUTES 1
#define M 0xb100
#include "../build/vu3d-current-compiled.inc"
#else
#include "../firmware/picocart/compiled_frame.inc"
#endif
static uint32_t tick(void){return 0;}
static ac_services services={2,sizeof(ac_services),tick,memcpy,memset,memcmp,sinf,cosf,tanf,expf,sqrtf,floorf,fabsf,fminf,fmaxf,ceilf};
int main(void){
 ac_call call={2,sizeof(ac_call),AC_INIT,frame,palette,sizeof frame,sizeof palette,16,16,input,sizeof input,0,0,0};
 entry(&services,&call);call.event=AC_RUN;input[1]=2;
 while(fread(model,1,sizeof model,stdin)==sizeof model){
  if(fread(input,1,sizeof input,stdin)!=sizeof input)return 2;
  if(fread(direct_chrome,1,sizeof direct_chrome,stdin)!=sizeof direct_chrome)return 2;
  if(fread(image,1,sizeof image,stdin)!=sizeof image)return 2;
  entry(&services,&call);
  compiled_sp_addr=image[0xb116]|image[0xb117]<<8;
  compiled_format=image[0xb118];compiled_top=24;compiled_bottom=184;
#ifdef VU3D_CPU_FAST
  if(image[0xb11b])compiled_bitmap_valid=false;
#else
  frame_published=false;
#endif
  image[0xb11b]=0;
  if(compiled_format==3)memcpy(image+0x8000,frame,sizeof frame);else compile_frame(frame);
  if(fwrite(image,1,sizeof image,stdout)!=sizeof image)return 3;
  if(fwrite(frame,1,sizeof frame,stdout)!=sizeof frame)return 3;
  if(fwrite(scratch.direct.pixels,1,sizeof scratch.direct.pixels,stdout)!=sizeof scratch.direct.pixels)return 3;
  fflush(stdout);
 }
 return 0;
}
