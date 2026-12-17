/* Private user-supplied image smoke test; does not distribute game content. */
#define main media_suite_main
#include "../test_media.c"
#undef main
int main(int argc,char **argv){
 assert(argc==4);setvbuf(stdout,0,_IONBF,0);storage_load_image(argv[2]);
 FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
 services.legacy.abi=2;services.legacy.size=sizeof services;services.legacy.copy=memcpy;services.legacy.fill=memset;services.query=query;
 call=(ac_call){.abi=2,.size=sizeof call,.event=AC_INIT,.frame=frame,.palette=palette,.frame_bytes=12288,.palette_bytes=64,.input=input,.input_bytes=64};
 entry(&services.legacy,&call);call.event=AC_RUN;
 request(1);for(unsigned at=0;at<sizeof rom;){unsigned n=sizeof rom-at;if(n>56)n=56;input[2]=at;input[3]=at>>8;input[4]=n;memcpy(input+8,rom+at,n);request(2);assert(!frame[4]);at+=n;}
 request(3);run(800);key(0x3b,0);run(800);mount(1,3);
 type("dir mdv2_\n");wait_motor();puts("PASS: converted Chess image mounted and DIR completed");
 type("lrun \"mdv2_chess\"\n");
 for(unsigned i=0;i<200;i++){run(100);request(25);assert(!le(68));request(0);assert(!frame[41]);}
 key(0x06,0); /* N: use the already backed-up master image. */
 for(unsigned i=0;i<200;i++){run(100);request(25);assert(!le(68));request(0);assert(!frame[41]);}
 key(0x36,0); /* SPACE: master is mounted in MDV2. */
 for(unsigned i=0;i<400;i++){run(100);request(25);assert(!le(68));request(0);assert(!frame[41]);}
 f=fopen("build/ql-storage/chess-boot.ppm","wb");assert(f);fputs("P6\n512 256\n255\n",f);
 for(unsigned y=0;y<256;y+=16){input[2]=y>176?y-176:0;input[3]=y>176?176:y;input[4]=0;request(6);
 for(unsigned i=0;i<8192;i++){unsigned v=frame[64+i];unsigned char rgb[3]={(v&28)?255:0,(v&224)?255:0,(v&3)?255:0};fwrite(rgb,1,3,f);}}
 fclose(f);
 /* CTL1 joystick contacts use the same QL cursor/Space matrix bits. */
 key(0x34,0);run(100); /* right */
 f=fopen("build/ql-storage/chess-joystick.ppm","wb");assert(f);fputs("P6\n512 256\n255\n",f);
 for(unsigned y=0;y<256;y+=16){input[2]=y>176?y-176:0;input[3]=y>176?176:y;input[4]=0;request(6);
 for(unsigned i=0;i<8192;i++){unsigned v=frame[64+i];unsigned char rgb[3]={(v&28)?255:0,(v&224)?255:0,(v&3)?255:0};fwrite(rgb,1,3,f);}}
 fclose(f);puts("PASS: Chess boot ran without media I/O error or halted CPU; inspect screenshot");return 0;
}
