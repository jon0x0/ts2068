#define CP_DESKTOP
#define CP_PROFILE_HUD
#include "../firmware/terrain.c"
#include <assert.h>
#include <stdio.h>
int main(void){
 uint8_t palette[64],frame[12288];terrain_reset();terrain_palette(palette);terrain_frame_period(50);terrain_render(frame,4);
 assert(frame[16]==(30<<2));assert(frame[18]==(14<<2));assert(frame[19]==(14<<2));assert(frame[20]==(31<<2));assert(frame[21]==(14<<2));
 FILE*f=fopen("build/period-hud.ecm","wb");assert(f);fwrite(palette,1,64,f);fwrite(frame,1,12288,f);fclose(f);
 puts("P HUD: measured 50ms period displays as P 0050: PASS");
}
