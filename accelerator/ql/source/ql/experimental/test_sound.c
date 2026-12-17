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
 request(3);run(800);key(0x3b,0);run(800);
 type("beep 0,50\n");input[2]=0;input[3]=3;request(13);
 assert(palette[32]=='A'&&palette[33]=='Y');assert(palette[35]==3);assert(palette[36]==51);assert(!palette[40]&&!palette[41]);
 unsigned generation=palette[34];run(400);request(13);assert(palette[35]==3);
 type("beep\n");request(13);assert(!palette[35]);assert(palette[34]!=generation);
 type("beep 10000,100\n");request(13);assert(palette[35]==3);assert(palette[36]==101);assert(palette[40]==16&&palette[41]==39);
 run(2000);request(13);assert(palette[35]==2);
 puts("PASS: stock ROM BEEP indefinite, pitch encoding, STOP and finite duration via display metadata");return 0;
}
