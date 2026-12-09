#include "coprocessor.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 float f[6],start[6];terrain_reset();terrain_telemetry(start);
 for(int i=0;i<10;i++)terrain_step(2,100);
 terrain_telemetry(f);assert(f[0]>.7f && f[2]>.1f);
 for(int i=0;i<20;i++)terrain_step(0,100);
 terrain_telemetry(f);assert(f[0]<.01f);
 terrain_reset();for(int i=0;i<10;i++)terrain_step(1,100);
 terrain_telemetry(f);assert(f[0]<-.7f && f[2]<-.1f);
 terrain_reset();for(int i=0;i<10;i++)terrain_step(4,100);
 terrain_telemetry(f);assert(f[1]>.4f && f[3]>start[3]+4);
 terrain_reset();for(int i=0;i<10;i++)terrain_step(8,100);
 terrain_telemetry(f);assert(f[1]<-.4f && f[3]<start[3]-4 && f[3]>=f[5]+8);
 puts("left/right bank, coordinated turn, self-leveling, climb/dive altitude: PASS");
}
