#define CP_DIAGNOSTIC
#include "../firmware/terrain.c"
#include <stdio.h>
int main(void){terrain_reset();float crest=40;
 for(float z=40;z<180;z+=1)if(height(0,z)>height(0,z-2)&&height(0,z)>height(0,z+2)){crest=z;break;}
 px=0;pz=crest-8;altitude=fmaxf(height(px,pz)+2,height(0,crest)-.5f);pitch=atanf((height(0,crest)-altitude)/8);
 uint8_t palette[64],frame[12288];terrain_palette(palette);terrain_render(frame,1);
 FILE*f=fopen("build/close-ridge.ecm","wb");fwrite(palette,1,64,f);fwrite(frame,1,12288,f);fclose(f);
 printf("Close-ridge capture: camera %.2f above ground, ridge %.2f units ahead\\n",altitude-height(px,pz),crest-pz);
}
