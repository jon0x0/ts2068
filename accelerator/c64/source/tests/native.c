/* Integration tests against the actual portable core, not a CPU mock. */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "../src/emulator.c"

typedef struct {const char *name;unsigned bytes;uint8_t *data;unsigned capacity;} fixture;
static uint8_t basic[8192],kernal[8192],chars[4096],prg[32],disk[174848],saved[1024];
static fixture files[]={
 {"/C64/BASIC.ROM",8192,basic,8192},{"/C64/KERNAL.ROM",8192,kernal,8192},
 {"/C64/CHAR.ROM",4096,chars,4096},{"/C64/HELLO.PRG",7,prg,32},
 {"/C64/GAME.D64",174848,disk,174848},{"/C64/NEW",0,saved,1024}
};
static int opened=-1,host_busy,exists_new;
static acx_result limits(void *ctx,acx_storage_limits *v){(void)ctx;v->max_transfer=512;v->max_path=96;v->max_open=1;return 0;}
static acx_result claim(void *ctx,uint32_t flags,acx_handle *h){(void)ctx;(void)flags;if(host_busy)return ACX_BUSY;*h=9;return 0;}
static acx_result release(void *ctx,acx_handle h){(void)ctx;assert(h==9);opened=-1;return 0;}
static acx_result stat_file(void *ctx,acx_handle h,const char *path,acx_storage_entry *e){
 (void)ctx;assert(h==9);for(unsigned i=0;i<6;i++)if(!strcmp(files[i].name,path)&&(i!=5||exists_new)){e->bytes=files[i].bytes;e->flags=0;return 0;}return ACX_IO_ERROR;
}
static acx_result list_files(void *ctx,acx_handle h,const char *path,uint32_t *cursor,acx_storage_entry *e){
 (void)ctx;assert(h==9);assert(!strcmp(path,"/C64"));if(*cursor>=5)return ACX_END;
 fixture *f=files+(*cursor)++;e->bytes=f->bytes;e->flags=0;strcpy(e->name,f->name+5);return 0;
}
static acx_result open_fixture(void *ctx,acx_handle h,const char *path,uint32_t flags,acx_handle *f){
 (void)ctx;assert(h==9);assert(opened==-1);
 for(unsigned i=0;i<6;i++)if(!strcmp(files[i].name,path)){
   if(flags&ACX_STORAGE_CREATE){if(i!=5||exists_new)return ACX_CONFLICT;exists_new=1;files[i].bytes=0;}
   if(i==5&&!exists_new)return ACX_IO_ERROR;opened=i;*f=42;return 0;
 }return ACX_IO_ERROR;
}
static acx_result read_fixture(void *ctx,acx_handle h,uint32_t offset,void *p,uint32_t n,uint32_t *done){
 (void)ctx;assert(h==42&&opened>=0);assert(n<=512);fixture *f=files+opened;
 if(offset>f->bytes)return ACX_RANGE;if(n>f->bytes-offset)n=f->bytes-offset;memcpy(p,f->data+offset,n);*done=n;return 0;
}
static acx_result write_fixture(void *ctx,acx_handle h,uint32_t offset,const void *p,uint32_t n,uint32_t *done){
 (void)ctx;assert(h==42&&opened==5);assert(n<=512);fixture *f=files+opened;
 if(offset>f->bytes||n>f->capacity-offset)return ACX_RANGE;memcpy(f->data+offset,p,n);if(offset+n>f->bytes)f->bytes=offset+n;*done=n;return 0;
}
static acx_result flush_fixture(void *ctx,acx_handle h){(void)ctx;assert(h==42);return 0;}
static acx_result close_fixture(void *ctx,acx_handle h){(void)ctx;assert(h==42&&opened>=0);opened=-1;return 0;}
static acx_storage_v1 storage={{ACX_VERSION,sizeof(storage),0},limits,claim,release,list_files,stat_file,open_fixture,read_fixture,write_fixture,flush_fixture,close_fixture};
static acx_push_status push_status={sizeof(push_status),0,0,0,0};
static unsigned submitted_bytes,submitted_writes;
static uint8_t video_ram[65536];
static int check_mode7_groups;
static uint8_t old_mode7[16384];
static void check_groups(void){
 for(unsigned cy=0;cy<24;cy++)for(unsigned group=0;group<16;group++){
  int old=1,fresh=1;
  for(unsigned plane=0;plane<2;plane++)for(unsigned byte=0;byte<2;byte++){
   unsigned col=group*2+byte,a=(plane?0x7800:0x5800)+cy*32+col;
   old&=video_ram[a]==old_mode7[a-0x4000];fresh&=video_ram[a]==attributes[plane*768+cy*32+col];
   for(unsigned row=0;row<8;row++){
    unsigned y=cy*8+row,b=(y&192)*32+(y&7)*256+(y&56)*4+col,addr=(plane?0x6000:0x4000)+b;
    old&=video_ram[addr]==old_mode7[addr-0x4000];fresh&=video_ram[addr]==output[plane*6144+b];
   }
  }
  assert(old||fresh); /* never a new bitmap with stale colours between pages */
 }
}
static acx_result push_limits(void *ctx,acx_push_limits *v){(void)ctx;v->max_code=16368;v->max_write_budget=2048;return 0;}
static acx_result push_submit(void *ctx,const void *p,uint32_t bytes,uint32_t sp,uint32_t *tok){
 (void)ctx;assert(!push_status.state);assert(bytes<=2048);assert(sp==0xd800);
 submitted_bytes+=bytes;push_status.state=1;*tok=++push_status.token;
 /* Execute the generated PUSH subset and check every destination and return. */
 const uint8_t *b=p;unsigned at=0,reg_bc=0,reg_hl=0,reg_de=0,stack=0,a=0;
 assert(b[at++]==0xf3);
 while(at<bytes-7){unsigned op=b[at++];
   if(op==0x31){stack=get16(b+at);at+=2;}
   else if(op==0xc3){at=get16(b+at);assert(at<bytes-7);}
   else if(op==0x01){reg_bc=get16(b+at);at+=2;}
   else if(op==0x21){reg_hl=get16(b+at);at+=2;}
   else if(op==0x11){reg_de=get16(b+at);at+=2;}
   else if(op==0xed){assert(b[at++]==0xb0);assert(reg_hl+reg_bc<=bytes&&reg_de==0xe000&&reg_bc<=514);memcpy(video_ram+reg_de,b+reg_hl,reg_bc);}
   else if(op==0xc5||op==0xe5){stack-=2;unsigned value=op==0xc5?reg_bc:reg_hl;assert((stack>=0x4000&&stack+2<=0x8000)||(shape==25&&stack>=0xe000&&stack+2<=0xe202));put16(video_ram+stack,value);submitted_writes+=2;}
   else if(op==0x3e)a=b[at++];
   else if(op==0x32){unsigned addr=get16(b+at);at+=2;assert(addr>=0x4000&&addr<0x8000);video_ram[addr]=a;submitted_writes++;}
   else assert(!"unexpected opcode");
 }
 assert(at==bytes-7&&b[at]==0xed&&b[at+1]==0x7b&&get16(b+at+2)==sp&&b[at+4]==0xc3&&get16(b+at+5)==sp+2);
 if(check_mode7_groups&&shape==17)check_groups();return 0;
}
static acx_result push_poll(void *ctx,acx_push_status *s){(void)ctx;*s=push_status;return 0;}
static acx_module_push_v1 pushes={{ACX_VERSION,sizeof(pushes),0},push_limits,push_submit,push_poll};
static const void *query(uint32_t id,uint32_t major,uint32_t *n){assert(major==1);if(id==ACX_STORAGE){*n=sizeof(storage);return &storage;}if(id==ACX_MODULE_PUSH){*n=sizeof(pushes);return &pushes;}*n=0;return 0;}
static uint8_t frame[12288],palette[64],input[64];
static acx_services services={.legacy={.abi=2,.size=sizeof(services)},.query=query};
static ac_call call={.abi=2,.size=sizeof(call),.frame=frame,.palette=palette,.frame_bytes=sizeof(frame),.palette_bytes=64,.input=input,.input_bytes=64};
static int command(unsigned op){input[1]=op;call.event=AC_RUN;entry(&services.legacy,&call);return (int32_t)(frame[4]|(uint32_t)frame[5]<<8|(uint32_t)frame[6]<<16|(uint32_t)frame[7]<<24);}
static void make_fixture(void){
 memset(kernal,0xea,sizeof(kernal));
 /* Real 6510 instructions: set DEN, fill colour/control, start SID, loop. */
 const uint8_t program[]={0x78,0xa9,0x1b,0x8d,0x11,0xd0,0xa9,0xc8,0x8d,0x16,0xd0,0xa9,0x14,0x8d,0x18,0xd0,
 0xa9,6,0x8d,0x21,0xd0,0xa9,2,0x8d,0x20,0xd0,
 0xa9,0x55,0x8d,0x00,0xd4,0xa9,0x20,0x8d,0x01,0xd4,
 0xa9,0x21,0x8d,0x04,0xd4,0xa9,0,0x8d,0x05,0xd4,
 0xa9,0xf0,0x8d,0x06,0xd4,0xa9,15,0x8d,0x18,0xd4,
 0xee,0x00,0x02,0x4c,0x3a,0xe0};
 memcpy(kernal,program,sizeof(program));unsigned loop=0xe000+sizeof(program)-6;put16(kernal+sizeof(program)-2,loop);put16(kernal+0x1ffc,0xe000);put16(kernal+0x1ffa,loop);put16(kernal+0x1ffe,loop);
 memset(chars,0xff,sizeof(chars));prg[0]=0;prg[1]=0x30;memcpy(prg+2,"HELLO",5);
 uint32_t at;assert(!sector_offset(18,1,&at));uint8_t *dir=disk+at;
 dir[0]=0;dir[1]=255;dir[2]=0x82;dir[3]=1;dir[4]=0;memset(dir+5,0xa0,16);memcpy(dir+5,"HELLO",5);
 disk[0]=0;disk[1]=8;memcpy(disk+2,prg,7);
}
static void present(unsigned format){
  input[2]=0;input[3]=format==25?1:2;input[4]=format;put16(input+6,0xd800);
 command(19);assert(active&&push_status.state);
 for(;;){
   push_status.state=0;push_status.completed_token=push_status.token;
   if(cursor.done)break;command(20);assert(active&&push_status.state);
 }
 command(21);assert(!active);
 if(format==25){assert(get16(video_ram+0xe000)<=512);}
 else if(format==16){assert(!memcmp(video_ram+0x5800,attributes,768));assert(!memcmp(video_ram+0x7800,attributes+768,768));}
 else{assert(!memcmp(video_ram+0x4000,previous,6144));assert(!memcmp(video_ram+0x6000,previous+6144,6144));}
}
static void sid_write(unsigned reg,unsigned value){
 fast_get_registers();fast_registers saved_cpu=machine.cpu;
 uint8_t program[]={0xa9,value,0x8d,reg,0xd4,0x4c,5,0x34};
 memcpy(machine.ram+0x3400,program,sizeof(program));machine.cpu.PC=0x3400;machine.cpu.P|=4;
 fast_set_registers();execute(2016);machine.cpu=saved_cpu;fast_set_registers();
}
static void sprite_transfer_tests(void){
 memset(machine.fb,0,sizeof(machine.fb));memset(machine.dirty_rows,1,200);history_valid=0;present(17);
 for(unsigned step=0;step<12;step++){
  memcpy(old_mode7,video_ram+0x4000,sizeof(old_mode7));memset(machine.fb,0,sizeof(machine.fb));
  for(unsigned y=32+step*4;y<56+step*4;y++)for(unsigned x=step*9;x<step*9+30;x++){
   unsigned c=(step&1)?2:5;uint8_t *p=machine.fb+y*160+x/2;*p=(x&1)?(*p&15)|(c<<4):(*p&240)|c;
  }
  memset(machine.dirty_rows,1,200);memset(machine.dirty_blocks,255,sizeof(machine.dirty_blocks));
  check_mode7_groups=1;present(17);check_mode7_groups=0;
  assert(!memcmp(video_ram+0x5800,attributes,768)&&!memcmp(video_ram+0x7800,attributes+768,768));
 }
 puts("PASS: moving/erasing coloured sprites commit bitmap and attributes together at every PUSH page boundary");
}
static void pcm_tests(void){
 uint8_t ay_before[14],ay_after[14];fast_sid_ay(ay_before);pcm_dc=0;
 for(unsigned i=0;i<4096;i++)c64_audio_sample(128);
 audio_count=0;for(unsigned i=0;i<512;i++)c64_audio_sample((i&16)?328:-72);
 unsigned lo=15,hi=0;for(unsigned i=0;i<512;i++){if(audio_queue[i]<lo)lo=audio_queue[i];if(audio_queue[i]>hi)hi=audio_queue[i];}
 assert(hi>lo); /* original +/-200 samples with the 6581 bias all quantized to 11 */
 audio_count=0;c64_audio_sample(-32768);c64_audio_sample(32767);assert(audio_queue[0]==0&&audio_queue[1]==15);
 fast_sid_ay(ay_after);assert(!memcmp(ay_before,ay_after,14));audio_count=0;
 printf("PASS: alternate PCM DC removal/gain preserves quiet tone (AY levels %u..%u), safe clipping; default AY registers unchanged\n",lo,hi);
}
static void joystick_ports(unsigned port1,unsigned port2){
 fast_joystick(port1,port2);fast_get_registers();fast_registers saved_cpu=machine.cpu;
 const uint8_t program[]={0xa9,0,0x8d,2,0xdc,0x8d,3,0xdc,0xad,0,0xdc,0x8d,0,0x35,0xad,1,0xdc,0x8d,1,0x35,0x4c,0x14,0x34};
 memcpy(machine.ram+0x3400,program,sizeof(program));machine.cpu.PC=0x3400;machine.cpu.P|=4;
 fast_set_registers();execute(2016);
 assert(machine.ram[0x3500]==port2&&machine.ram[0x3501]==port1);
 machine.cpu=saved_cpu;fast_set_registers();
}
static void quad_tests(void){
 /* Set real VIC multicolor/DEN registers through the 6510. */
 const uint8_t program[]={0xa9,0x1b,0x8d,0x11,0xd0,0xa9,0x18,0x8d,0x16,0xd0,0x4c,10,0x34};
 memcpy(machine.ram+0x3400,program,sizeof(program));fast_get_registers();machine.cpu.PC=0x3400;fast_set_registers();execute(2016);
 assert(fast_multicolor());
 const uint8_t colours[4]={2,6,7,14};
 for(unsigned y=0;y<200;y++)for(unsigned x=0;x<160;x++)machine.fb[y*160+x]=colours[(x+y)&3]*17;
 assert(quad_suitable());put16(input+2,0);assert(!command(4)&&frame[9]==3);
 present(14);
 for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x++){
  unsigned at=y*32+x/8+(x%8>=4?6144:0),index=(previous[at]>>(6-2*(x%4)))&3;
  assert(quad_colours[index]==pixel(source_x(x,256),source_y(y,0,2)));
 }
 for(unsigned i=0;i<4;i++){
  const uint8_t *v=rgb[quad_colours[i]];assert(palette[i]==((v[1]&224)|((v[0]>>3)&28)|(v[2]>>6)));
 }
 uint8_t before[4];memcpy(before,quad_colours,4);
 /* Same colour set, very different frequencies: palette index order stays put. */
 memset(machine.fb,0xee,sizeof(machine.fb));machine.fb[0]=0x22;machine.fb[1]=0x66;machine.fb[2]=0x77;
 present(14);assert(!memcmp(before,quad_colours,4));
 machine.fb[3]=0x11;assert(!quad_suitable());put16(input+2,0);assert(!command(4)&&frame[9]==7);
 machine.fb[3]=0x26;assert(!quad_suitable());machine.fb[3]=0xee;assert(quad_suitable());
 browser_visible=1;assert(!quad_suitable());browser_visible=0;
 machine.ram[0x3406]=8;machine.cpu.PC=0x3400;fast_set_registers();execute(2016);assert(!fast_multicolor()&&!quad_suitable());
 puts("PASS: multicolor eligibility, four-colour exact 2bpp pixels/GGGRRRBB palette, stable indices and safe fallback");
}
static void fit_tests(void){
 unsigned top,fit;
 memset(machine.fb,0x66,sizeof(machine.fb));memset(machine.fb+8*160,0x11,184*160);
 top=0;fit=2;resolve_view(&top,&fit);assert(top==4&&!fit);
 /* Every one of the 184 nonblank rows is retained, including the glyph's
  * middle row at source y=12 which old 200->192 Fit discarded. */
 for(unsigned y=8;y<192;y++)assert(source_y(y-4,top,fit)==y);
 memset(machine.fb,0x11,8*160);machine.fb[0]=0x66;
 top=0;fit=2;resolve_view(&top,&fit);assert(top==0&&!fit);
 memset(machine.fb+(192*160),0x11,8*160);
 top=0;fit=2;resolve_view(&top,&fit);assert(fit==2); /* occupied edges: retain full-frame Fit */
 top=8;fit=0;resolve_view(&top,&fit);assert(top==8&&!fit);
 memset(machine.fb,0x66,sizeof(machine.fb));browser_visible=1;
 top=0;fit=2;resolve_view(&top,&fit);assert(top==0&&fit==2);browser_visible=0;
 puts("PASS: Smart Fit trims blank margins without dropping content/glyph rows; occupied edges, viewport and overlays remain safe");
}
static void crt_put16(uint8_t *p,unsigned v){p[0]=v>>8;p[1]=v;}
static void crt_put32(uint8_t *p,uint32_t v){crt_put16(p,v>>16);crt_put16(p+2,v);}
static void cartridge_tests(void){
 static uint8_t image[40000];fixture previous_file=files[3];
 memset(image,0,sizeof(image));memcpy(image,"C64 CARTRIDGE   ",16);crt_put32(image+16,64);crt_put16(image+20,0x100);crt_put16(image+22,32);image[24]=1;
 for(unsigned n=0;n<4;n++){
  unsigned at=64+n*8208;memcpy(image+at,"CHIP",4);crt_put32(image+at+4,8208);crt_put16(image+at+8,2);crt_put16(image+at+10,n/2);crt_put16(image+at+12,n&1?0xa000:0x8000);crt_put16(image+at+14,8192);memset(image+at+16,0x30+n,8192);
 }
 uint8_t *high=image+64+8208+16;
 const uint8_t reset[]={0x78,0xa9,0x42,0x8d,0xc0,2,0x4c,0,0xe0};memcpy(high,reset,sizeof(reset));put16(high+8190-2,0xe000);
 files[3]=(fixture){"/C64/TEST.CRT",64+4*8208,image,sizeof(image)};strcpy(selected,files[3].name);
 assert(!command(23));fast_get_registers();assert(machine.cpu.PC==0xe000);execute(2016);assert(machine.ram[0x2c0]==0x42);
 extern const uint8_t *c64_cart_vic(unsigned);
 assert(c64_cart_vic(0x3ffc)[0]==0&&c64_cart_vic(0x3ffc)[1]==0xe0);
 const uint8_t probe[]={0xa9,0x2f,0x85,0,0xa9,0x37,0x85,1,
  0xa9,1,0x8d,0,0xde,0xa9,7,0x8d,2,0xde,
  0xad,0,0x80,0x8d,0,0x35,0xad,0,0xa0,0x8d,1,0x35,
  0xa9,0x66,0x8d,0xf9,0xdf,0xad,0xf9,0xdf,0x8d,2,0x35,
  0xa9,0x77,0x8d,0,0x80,0xad,0,0x80,0x8d,3,0x35,
  0xa9,0x34,0x85,1,0xad,0,0x80,0x8d,4,0x35,
  0xa9,0x37,0x85,1,0xa9,4,0x8d,2,0xde,0xad,0,0x80,0x8d,5,0x35,
  0x4c,0x4d,0x34};
 memcpy(machine.ram+0x3400,probe,sizeof(probe));put16(machine.ram+0x3400+sizeof(probe)-2,0x3400+sizeof(probe)-3);
 fast_get_registers();machine.cpu.PC=0x3400;fast_set_registers();execute(2016);
 assert(machine.ram[0x3500]==0x32&&machine.ram[0x3501]==0x33&&machine.ram[0x3502]==0x66);
 assert(machine.ram[0x3503]==0x32&&machine.ram[0x3504]==0x77&&machine.ram[0x3505]==0x77);
 assert(crt_bytes<=16384);unsigned fills=crt_reads;
 fast_get_registers();machine.cpu.PC=0x3400;fast_set_registers();execute(2016);assert(crt_reads==fills);
 /* Bad loads must leave the active cartridge and CPU intact. */
 fast_get_registers();unsigned old_pc=machine.cpu.PC;
 crt_put16(image+22,33);assert(command(23)==ACX_UNSUPPORTED);fast_get_registers();assert(machine.cpu.PC==old_pc);
 crt_put16(image+22,32);crt_put32(image+64+4,8207);assert(command(23)==ACX_INVALID);crt_put32(image+64+4,8208);
 crt_put16(image+64+8208+10,0);crt_put16(image+64+8208+12,0x8000);assert(command(23)==ACX_INVALID);
 /* Standard 8K and combined 16K CHIP packets use the same PLA paths. */
 crt_put16(image+22,0);image[24]=0;image[25]=1;files[3].bytes=64+8208;
 uint8_t *low=image+80;const uint8_t normal8[]={0xa9,0x51,0x8d,0xc2,2,0x4c,0,0x80};memcpy(low,normal8,sizeof(normal8));
 assert(!command(23));fast_get_registers();machine.cpu.PC=0x8000;fast_set_registers();execute(2016);assert(machine.ram[0x2c2]==0x51);
 image[25]=0;crt_put32(image+68,16400);crt_put16(image+78,16384);files[3].bytes=64+16400;memset(low+8192,0x66,8192);
 const uint8_t normal16[]={0xad,0,0xa0,0x8d,0xc2,2,0x4c,0,0x80};memcpy(low,normal16,sizeof(normal16));
 assert(!command(23));fast_get_registers();machine.cpu.PC=0x8000;fast_set_registers();execute(2016);assert(machine.ram[0x2c2]==0x66);
 /* ROMH-only standard Ultimax starts directly from its cartridge vector. */
 image[24]=1;crt_put32(image+68,8208);crt_put16(image+76,0xe000);crt_put16(image+78,8192);files[3].bytes=64+8208;
 const uint8_t ultimax[]={0xa9,0x71,0x8d,0xc2,2,0x4c,0,0xe0};memcpy(low,ultimax,sizeof(ultimax));put16(low+8188,0xe000);
 assert(!command(23));execute(2016);assert(machine.ram[0x2c2]==0x71);
 /* FFD5 is cartridge code in Ultimax, not the KERNAL LOAD entry. */
 const uint8_t at_load[]={0xa9,0x7c,0x8d,0xc2,2,0x4c,0xd5,0xff};
 memcpy(low+0x1fd5,at_load,sizeof(at_load));put16(low+8188,0xffd5);
 assert(!command(23));execute(2016);assert(machine.ram[0x2c2]==0x7c);
 assert(!command(28));assert(!crt_path[0]);files[3]=previous_file;
 puts("PASS: standard 8K/16K/Ultimax and EasyFlash reset/banks/PLA/IO2/cache, invalid CRT rejection and eject");
}
static void binary_cartridge_tests(void){
 static uint8_t image[32768];fixture previous=files[3];
 memset(image,0xea,sizeof(image));memcpy(image+4,"\xc3\xc2\xcd\x38\x30",5);
 files[3]=(fixture){"/C64/RAW.bin",8192,image,sizeof(image)};
 /* Case-insensitive enumeration must expose BIN files too. */
 browse_cursor=3;assert(!command(22)&&!strcmp(selected,files[3].name));
 const uint8_t low[]={0xad,0,0x80,0x8d,0xc3,2,0x4c,0,0x34};
 assert(!command(23));assert(crt_offsets[0]==0&&crt_offsets[1]==UINT32_MAX);
 memcpy(machine.ram+0x3400,low,sizeof(low));
 fast_get_registers();machine.cpu.PC=0x3400;fast_set_registers();execute(2016);assert(machine.ram[0x2c3]==0xea);
 files[3].bytes=16384;image[8192]=0x63;
 const uint8_t high[]={0xad,0,0xa0,0x8d,0xc3,2,0x4c,0,0x34};
 assert(!command(23));memcpy(machine.ram+0x3400,high,sizeof(high));fast_get_registers();machine.cpu.PC=0x3400;fast_set_registers();execute(2016);assert(machine.ram[0x2c3]==0x63);
 /* No CBM80 signature: the high reset vector selects Ultimax. */
 image[4]=0;const uint8_t reset[]={0xa9,0x74,0x8d,0xc3,2,0x4c,0,0xe0};
 memcpy(image+8192,reset,sizeof(reset));put16(image+16380,0xe000);
 assert(!command(23));execute(2016);assert(machine.ram[0x2c3]==0x74&&crt_offsets[1]==8192);
 memmove(image,image+8192,8192);files[3].bytes=8192;
 assert(!command(23));execute(2016);assert(machine.ram[0x2c3]==0x74&&crt_offsets[0]==UINT32_MAX&&crt_offsets[1]==0);
 fast_get_registers();unsigned pc=machine.cpu.PC;
 /* Invalid mapping, large banked dumps, and truncated dumps preserve old cart. */
 put16(image+8188,0x1234);assert(command(23)==ACX_UNSUPPORTED);
 files[3].bytes=32768;assert(command(23)==ACX_UNSUPPORTED);
 files[3].bytes=8191;assert(command(23)==ACX_UNSUPPORTED);
 fast_get_registers();assert(machine.cpu.PC==pc&&!strcmp(crt_path,"/C64/RAW.bin"));
 assert(opened==-1);assert(!command(28));files[3]=previous;
 puts("PASS: raw BIN enumeration, 8K/16K ROM mapping, 8K/16K Ultimax boot and transactional rejection");
}
static void real_cartridge(const char *path){
 FILE *f=fopen(path,"rb");assert(f);assert(!fseek(f,0,SEEK_END));long bytes=ftell(f);assert(bytes>64&&bytes<2097152);rewind(f);
 uint8_t *image=malloc(bytes);assert(image&&fread(image,1,bytes,f)==(size_t)bytes);fclose(f);
 fixture previous_file=files[3];files[3]=(fixture){extension(path,".BIN")?"/C64/PRIVATE.BIN":"/C64/PRIVATE.CRT",bytes,image,bytes};strcpy(selected,files[3].name);assert(!command(23));
 for(unsigned frame_no=0;frame_no<2000;frame_no++){
  fast_joystick(255,frame_no>=1000&&frame_no<1010?239:255);
  if(frame_no==1500)c64_key_down(&machine,C64_KEY_SPACE);
  if(frame_no==1505)c64_key_up(&machine,C64_KEY_SPACE);
  execute(19656);
  if(frame_no%200==199){fast_get_registers();printf("CRT frame %u PC=%04x bank fills=%u bytes=%u\n",frame_no+1,machine.cpu.PC,crt_reads,crt_bytes);}
 }
 f=fopen("build/cartridge.ppm","wb");assert(f);fprintf(f,"P6\n320 200\n255\n");for(unsigned y=0;y<200;y++)for(unsigned x=0;x<320;x++)fwrite(rgb[pixel(x,y)],1,3,f);fclose(f);
 assert(crt_reads>2);assert(!command(28));files[3]=previous_file;free(image);
 puts("PASS: private cartridge executed for 2000 PAL frames with joystick/keyboard input");
}
static void real_basic(const char *directory){
 const char *names[]={"BASIC.ROM","KERNAL.ROM","CHAR.ROM"};uint8_t *roms[]={basic,kernal,chars};unsigned sizes[]={8192,8192,4096};
 for(unsigned i=0;i<3;i++){char path[512];snprintf(path,sizeof(path),"%s/%s",directory,names[i]);FILE *f=fopen(path,"rb");assert(f);assert(fread(roms[i],1,sizes[i],f)==sizes[i]);fclose(f);}
 assert(!boot(&services.legacy));browser_visible=0;
 unsigned ready_tick=0;
 for(unsigned i=0;i<2000;i++){
   execute(1966);
   if(!ready_tick)for(unsigned j=0;j<995;j++)if(!memcmp(machine.ram+0x400+j,(uint8_t[]){18,5,1,4,25,46},6))ready_tick=(i+1)*1966;
 }
 printf("BASIC READY first observed at %u guest ticks\n",ready_tick);
 const char *text="PRINT 2+2\r";
 for(unsigned i=0;text[i];i++){
   uint8_t rows[8]={0};unsigned ch=text[i],index=0;
   if(ch=='+'){index=32;rows[7]|=2;}
   else if(ch=='\r')index=30;
   else {for(index=0;index<40;index++)if(keys[index]==ch)break;assert(index<40);}
   rows[index/5]|=1u<<(index%5);keyboard(rows);execute(50000);
   memset(rows,0,8);keyboard(rows);execute(50000);
 }
 for(unsigned i=0;i<100;i++)execute(1966);
 char screen[1025];for(unsigned i=0;i<1000;i++){unsigned c=machine.ram[0x400+i]&127;screen[i]=c<32?c+64:c;}screen[1000]=0;
 printf("C64 screen:\n");for(unsigned y=0;y<25;y++)printf("%.40s\n",screen+y*40);
 assert(strstr(screen,"38911 BASIC BYTES FREE"));assert(strstr(screen,"PRINT 2+2"));
 int found=0;for(unsigned y=0;y<24;y++)if(!memcmp(screen+y*40,"PRINT 2+2",9)&&screen[(y+1)*40+1]=='4')found=1;assert(found);
 FILE *f=fopen("build/basic.ppm","wb");assert(f);fprintf(f,"P6\n320 200\n255\n");
 for(unsigned y=0;y<200;y++)for(unsigned x=0;x<320;x++)fwrite(rgb[pixel(x,y)],1,3,f);fclose(f);
 if(getenv("C64_CAPTURE_BASIC")){
  present(17);present(16);
  f=fopen("build/basic-fit-video.bin","wb");assert(f);assert(fwrite(video_ram+0x4000,1,16384,f)==16384);fclose(f);
  uint8_t pal[64];f=fopen("build/c64_palette.bin","rb");assert(f);assert(fread(pal,1,64,f)==64);fclose(f);pal[8]=palette[61];
  f=fopen("build/basic-fit-palette.bin","wb");assert(f);assert(fwrite(pal,1,64,f)==64);fclose(f);
  assert(render_top==4&&!render_fit);
 }
 puts("PASS: real BASIC ROM boot and raw TS2068 keyboard PRINT 2+2 -> 4");
}
static void real_disk(const char *path){
 int rudolph=getenv("C64_TEST_RUDOLPH")!=0,patched=0;
 FILE *f=fopen(path,"rb");assert(f);assert(!fseek(f,0,SEEK_END));unsigned bytes=ftell(f);rewind(f);
 uint8_t *data=malloc(bytes);assert(data&&fread(data,1,bytes,f)==bytes);fclose(f);
 fixture previous=files[4];files[4]=(fixture){"/C64/GAME.D64",bytes,data,bytes};strcpy(mounted,files[4].name);
 memcpy(machine.ram+0x277,"LOAD\"*\",8\r",10);machine.ram[0xc6]=10;
 for(unsigned frame_no=0;frame_no<3000;frame_no++){
  if(frame_no==100){memcpy(machine.ram+0x277,"RUN\r",4);machine.ram[0xc6]=4;}
  if(frame_no==200){machine.ram[0x277]='R';machine.ram[0xc6]=1;}
  if(rudolph&&frame_no==1400){
   /* Focus the private scene test by changing only the in-memory BASIC
    * line 400 from SYS intro to GOTO 540; the disk image is never changed. */
   for(unsigned p=0x801;p<0x0d00&&get16(machine.ram+p);p=get16(machine.ram+p))if(get16(machine.ram+p+2)==400){
    const uint8_t go[]={0x89,'5','4','0',':',0x8f};memcpy(machine.ram+p+4,go,sizeof(go));patched=1;break;
   }assert(patched);
  }
  if(frame_no==1500){machine.ram[0x277]=' ';machine.ram[0xc6]=1;}
  execute(19656);
  if(rudolph&&frame_no>=1550&&frame_no<1750){
   memcpy(old_mode7,video_ram+0x4000,sizeof(old_mode7));check_mode7_groups=1;present(17);check_mode7_groups=0;
  }
  if(frame_no%100==99){
   fast_get_registers();printf("DISK frame %u PC=%04x error=%d kb=%u filename=",frame_no+1,machine.cpu.PC,io_error,machine.ram[0xc6]);
   unsigned len=machine.ram[0xb7],ptr=get16(machine.ram+0xbb);for(unsigned i=0;i<len&&i<80;i++)putchar(machine.ram[(ptr+i)&65535]);putchar('\n');
  }
 }
 char screen[1001];for(unsigned i=0;i<1000;i++){unsigned c=machine.ram[0x400+i]&127;screen[i]=c<32?c+64:c;}screen[1000]=0;
 assert(!io_error&&!load_phase);
 if(!rudolph)assert(strstr(screen,"SEASONS GREETINGS")&&strstr(screen,"FROM COMMODORE"));else assert(patched);
 for(unsigned y=0;y<25;y++)printf("%.40s\n",screen+y*40);
 f=fopen(rudolph?"build/rudolph.ppm":"build/disk-demo.ppm","wb");assert(f);fprintf(f,"P6\n320 200\n255\n");for(unsigned y=0;y<200;y++)for(unsigned x=0;x<320;x++)fwrite(rgb[pixel(x,y)],1,3,f);fclose(f);
 files[4]=previous;mounted[0]=0;free(data);
 puts(rudolph?"PASS: private Rudolph scene: 200 rendered frames preserve bitmap/colour groups at every PUSH boundary":"PASS: private SX Christmas D64 chained screen-editor LOADs reach the demo (music/code/root), no stuck LOADING");
}
int main(int argc,char **argv){
 setbuf(stdout,0);
 extern void *c64_memcpy(void*,const void*,size_t);
 extern void *c64_memset(void*,int,size_t);
 for(unsigned a=0;a<8;a++)for(unsigned b=0;b<8;b++)for(unsigned n=0;n<=64;n++){
   uint8_t src[80],dst[80],want[80];
   for(unsigned i=0;i<80;i++)src[i]=i*37;
   memset(dst,0xa5,80);memcpy(want,dst,80);memcpy(want+a,src+b,n);
   assert(c64_memcpy(dst+a,src+b,n)==dst+a);assert(!memcmp(dst,want,80));
   memset(want+a,0x83,n);assert(c64_memset(dst+a,0x183,n)==dst+a);assert(!memcmp(dst,want,80));
 }
 make_fixture();call.event=AC_INIT;entry(&services.legacy,&call);assert(!ready);
 host_busy=1;assert(command(1)==ACX_BUSY&&!ready);host_busy=0;
 assert(!command(1)&&ready);assert(machine.rom_kernal[0]==0x78);
 memset(machine.ram+0x400,0,1000);memset(machine.color_ram,1,1024);
 put16(input+2,1966);for(unsigned i=0;i<60;i++)assert(!command(4));
 assert(ticks_total<=117960&&ticks_total>117897);assert(machine.ram[0x200]!=0);assert(pcm_samples>1000&&pcm_peak>0);
 unsigned border=0;for(unsigned y=0;y<200;y++)for(unsigned x=0;x<320;x++)border+=pixel(x,y)==2;
 printf("active crop border pixels=%u; core=%zu; SID samples=%u peak=%f\n",border,sizeof(machine),pcm_samples,pcm_peak);
 assert(!border);
 command(25);assert(get16(frame)==512&&audio_count==0);
 for(unsigned i=0;i<100;i++)audio_queue[i]=i&15;audio_count=100;present(25);assert(get16(video_ram+0xe000)==100);assert(!memcmp(video_ram+0xe002,audio_queue,100));
 uint8_t rows[8]={0};rows[0]=1;rows[3]=1;keyboard(rows);assert(key_state[15]==C64_KEY_F1);
 rows[7]=2;keyboard(rows);assert(key_state[15]==C64_KEY_F5);
 memset(rows,0,8);keyboard(rows);assert(!key_state[15]);
 kbd_update(&machine.kbd,1000000);fast_keyboard();joystick_ports(255,255);
 for(unsigned bit=0;bit<5;bit++){joystick_ports(255^(1u<<bit),255);joystick_ports(255,255^(1u<<bit));}
 joystick_ports(0xe0,0xe0);joystick_ports(0xea,0xf5);joystick_ports(255,255);
 assert(!command(22)&&!strcmp(selected,"/C64/HELLO.PRG"));assert(!command(23));assert(!memcmp(machine.ram+0x3000,"HELLO",5));
 assert(!command(22)&&!strcmp(selected,"/C64/GAME.D64"));assert(!command(23)&&mounted[0]);
 machine.ram[0xb7]=5;put16(machine.ram+0xbb,0x1000);memcpy(machine.ram+0x1000,"HELLO",5);machine.ram[0xba]=8;machine.ram[0xb9]=1;machine.cpu.A=0;
 memset(machine.ram+0x3000,0,5);assert(!guest_load());assert(!memcmp(machine.ram+0x3000,"HELLO",5));assert(machine.cpu.X==5&&machine.cpu.Y==0x30);
 machine.cpu.A=1;machine.ram[0x3000]='X';assert(guest_load()==ACX_CONFLICT);machine.cpu.A=0;
 disk[0]=1;disk[1]=0;assert(guest_load()==ACX_INVALID);disk[0]=0;disk[1]=8;
 unsigned dir_end;assert(!directory_load(0x801,&dir_end));assert(dir_end>0x820&&!memcmp(machine.ram+get16(machine.ram+0x801)+4,"\"HELLO\"",7));
 mounted[0]=0;assert(!directory_load(0x801,&dir_end));
 mounted[0]=0;machine.ram[0xb7]=3;memcpy(machine.ram+0x1000,"NEW",3);machine.cpu.A=0x20;put16(machine.ram+0x20,0x3000);machine.cpu.X=5;machine.cpu.Y=0x30;
 assert(!guest_save());assert(files[5].bytes==7&&get16(saved)==0x3000);assert(guest_save()==ACX_CONFLICT);
 /* Check the actual SYNC fetch hook and an emulated RTS to the JSR caller. */
 machine.ram[0xb7]=9;memcpy(machine.ram+0x1000,"HELLO.PRG",9);machine.ram[0xb9]=1;
 const uint8_t loader[]={0xa9,0,0x20,0xd5,0xff,0x8d,0x00,0x31,0x4c,0x08,0x32};
 fast_get_registers();memcpy(machine.ram+0x3200,loader,sizeof(loader));machine.cpu.PC=0x3200;machine.cpu.S=0xf0;machine.cpu.P|=4;fast_set_registers();
 execute(200);assert(machine.ram[0x3100]==0);assert(!memcmp(machine.ram+0x3000,"HELLO",5));
 browser_visible=0;
 for(unsigned i=0;i<sizeof(machine.fb);i++)machine.fb[i]=(i&15)|((15-(i&15))<<4);
 for(unsigned format=0;format<4;format++){unsigned f=(unsigned[]){13,8,17,14}[format];present(f);if(f==17)present(16);}
 memset(machine.fb,0x6e,sizeof(machine.fb));memset(machine.dirty_rows,1,200);history_valid=0;present(17);present(16);
 unsigned attr=attributes[0],group=attr>>6;
 unsigned actual_ink=((group>>1)*8)+(attr&7),actual_paper=((group&1)*8)+((attr>>3)&7);
 assert((actual_ink==6&&actual_paper==14)||(actual_ink==14&&actual_paper==6));assert(previous[0]!=0&&previous[0]!=255);
 unsigned cached=submitted_bytes;present(17);present(16);assert(submitted_bytes-cached==16);
 /* Sparse source updates, including 5-pixel cell/16-pixel dirty-block
  * boundaries, must match a full conversion byte for byte. */
 extern void c64_store_vic_row(unsigned,const uint8_t*);
 static uint8_t expected_bitmap[12288],expected_attributes[1536];
 for(unsigned step=0;step<48;step++){
   unsigned yy=(step*37)%200,xx=(step*17)%320;uint8_t row[320];
   for(unsigned x=0;x<320;x++)row[x]=pixel(x,yy);
   row[xx]=(row[xx]+step+1)&15;c64_store_vic_row(yy,row);
   present(17);present(16);
   memcpy(expected_bitmap,previous,12288);memcpy(expected_attributes,attributes,1536);
   history_valid=0;present(17);present(16);
   assert(!memcmp(expected_bitmap,previous,12288));assert(!memcmp(expected_attributes,attributes,1536));
 }
 memset(machine.fb,0,sizeof(machine.fb));memset(machine.dirty_rows,1,200);history_valid=0;present(17);present(16);
 assert((attributes[0]&0xc7)==0);assert((attributes[0]&0x38)!=0);assert(previous[0]==255);
 assert(palette[60]==2&&palette[61]==0x10);
 present(13);unsigned before=submitted_bytes;present(13);assert(submitted_bytes-before==8);
 /* GGGRRRBB red has red bits, not green bits. */
 memset(machine.fb,0x22,sizeof(machine.fb));input[2]=0;input[3]=2;input[4]=0;input[5]=16;command(18);assert(frame[0]==0x10);
 printf("PASS: 6510 execution, VIC-II crop, SID synthesis, busy storage, PRG/D64/VERIFY/SAVE, cycle rejection, KERNAL trap, four display packings, acknowledged dirty PUSH (%u bytes written)\n",submitted_writes);
 /* Exercise the real SID register/renderer path, not a mocked mapper. */
 uint8_t ay_frame[14];fast_sid_ay(ay_frame);
 assert(get16(ay_frame)==227&&ay_frame[8]>0&&!(ay_frame[7]&1)&&ay_frame[13]==255);
 sid_write(7,0);sid_write(8,64);sid_write(12,0);sid_write(13,0xf0);sid_write(11,0x11);
 sid_write(14,0);sid_write(15,16);sid_write(16,0);sid_write(17,8);sid_write(19,0);sid_write(20,0xf0);sid_write(18,0x41);
 execute(19656);fast_sid_ay(ay_frame);
 assert(get16(ay_frame+2)==115&&get16(ay_frame+4)==459&&ay_frame[9]>0&&ay_frame[10]>0);
 sid_write(24,0x8f);fast_sid_ay(ay_frame);assert(!ay_frame[10]);
 sid_write(24,0);fast_sid_ay(ay_frame);assert(!ay_frame[8]&&!ay_frame[9]&&!ay_frame[10]);
 sid_write(24,15);sid_write(2,0);sid_write(3,0);sid_write(4,0x41);
 fast_sid_ay(ay_frame);assert(!ay_frame[8]); /* zero-width pulse */
 sid_write(3,8);fast_sid_ay(ay_frame);assert(ay_frame[8]&&!(ay_frame[7]&1));
 sid_write(4,0x81);fast_sid_ay(ay_frame);assert(ay_frame[8]&&!(ay_frame[7]&8)&&(ay_frame[7]&1)&&ay_frame[6]>=1&&ay_frame[6]<=31);
 sid_write(4,0x89);fast_sid_ay(ay_frame);assert(!ay_frame[8]); /* TEST silences */
 sid_write(4,0x21);sid_write(4,0x20);for(unsigned i=0;i<8;i++)execute(19656);
 fast_sid_ay(ay_frame);assert(!ay_frame[8]); /* release completes */
 sid_write(4,0x21);execute(19656);audio_count=0;input[2]=0;input[3]=2;input[4]=25;put16(input+6,0xd800);
 command(19);assert(active&&cursor.done&&get16(video_ram+0xe000)==0x800e);
 push_status.state=0;push_status.completed_token=push_status.token;command(21);
 fast_sid_ay(ay_frame);assert(!memcmp(video_ram+0xe002,ay_frame,14));
 puts("PASS: SID-to-AY pitch, master volume, pulse width, noise, TEST, release and register transport");
 sprite_transfer_tests();pcm_tests();
 cartridge_tests();
 quad_tests();
 fit_tests();
 binary_cartridge_tests();
 if(argc>=2)real_basic(argv[1]);
 if(argc>=3){if(extension(argv[2],".D64"))real_disk(argv[2]);else real_cartridge(argv[2]);}
 assert(!command(30));assert(!lease&&!ready&&opened==-1);
 return 0;
}
