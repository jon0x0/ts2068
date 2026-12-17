/* C64Emu2068: portable PAL core hosted in an ABI-2 PicoCart module. */
#include <string.h>
#include <assert.h>
#define CHIPS_IMPL
#define CHIPS_ASSERT(c) ((void)0)
#include "fastcore.h"
#include "keymap.inc"
#include "accelerator_io.h"
#include "push_presenter.h"
#include "storage.h"
#include "crt_storage.h"

fast_machine machine;
static uint8_t ready;
static uint32_t ticks_total, pcm_samples;
static unsigned cycle_remainder;
static float pcm_peak;
static int32_t pcm_dc;
static uint8_t audio_queue[512];
static unsigned audio_count;
static uint32_t audio_dropped;
static uint8_t previous[13824], code[2048];
static uint8_t attribute_valid,render_top,render_fit;
static uint8_t history_valid, history_shape, active, shape, refresh;
static const acx_module_push_v1 *push_api;
static pp_plane planes[2];
static pp_frame display;
static pp_cursor cursor;
static uint32_t token;
static uint16_t saved_sp;
static uint8_t *output;
static uint8_t key_state[40];
static fast_registers load_registers;
static uint8_t load_phase;
static uint8_t attributes[1536];
static uint8_t quad_colours[4];
static uint32_t mode7_rows;
static uint8_t browser_visible;
static uint8_t recommended_video=7;
/* Quad colour has one global palette. Require actual paired pixels and
 * <=4 colours across the full VIC frame, including sprites/raster effects. */
static unsigned quad_suitable(void){
 if(!fast_multicolor()||browser_visible)return 0;
 unsigned mask=0,count=0;
 for(unsigned i=0;i<sizeof(machine.fb);i++){
  unsigned b=machine.fb[i],v=b&15;
  if(v!=(b>>4))return 0;
  if(!(mask&(1u<<v))){mask|=1u<<v;if(++count>4)return 0;}
 }
 return 1;
}
static const uint8_t rgb[16][3]={
 {0,0,0},{255,255,255},{136,0,0},{170,255,238},
 {204,68,204},{0,204,85},{0,0,170},{238,238,119},
 {221,136,85},{102,68,0},{255,119,119},{51,51,51},
 {119,119,119},{170,255,102},{0,136,255},{187,187,187}
};
static const uint8_t zx_rgb[8][3]={{0,0,0},{0,0,215},{215,0,0},{215,0,215},{0,215,0},{0,215,215},{215,215,0},{215,215,215}};
static uint8_t zx_index[16];
static uint16_t colour_choice[16][16];
static uint32_t distance(const uint8_t *a,const uint8_t *b){
 int r=(int)a[0]-b[0],g=(int)a[1]-b[1],v=(int)a[2]-b[2];return 2*r*r+3*g*g+v*v;
}
static void init_colours(void){
 for(unsigned i=0;i<16;i++){unsigned best=0;for(unsigned j=1;j<8;j++)if(distance(rgb[i],zx_rgb[j])<distance(rgb[i],zx_rgb[best]))best=j;zx_index[i]=best;}
 for(unsigned paper=0;paper<16;paper++)for(unsigned ink=0;ink<16;ink++){
   unsigned mask=0;for(unsigned v=0;v<16;v++)if(distance(rgb[v],rgb[ink])<distance(rgb[v],rgb[paper]))mask|=1u<<v;
   colour_choice[paper][ink]=mask;
 }
}
static uint8_t pixel(unsigned x,unsigned y){
 if(browser_visible&&y<8){unsigned col=x/8;const char *label=selected[0]?selected:"/C64: NO PRG OR D64";
   unsigned ch=col<strlen(label)?upper(label[col]):32;
   return machine.rom_char[(ch&63)*8+y]&(128>>(x&7))?1:6;
 }
 uint8_t v=machine.fb[y*160+x/2];return x&1?v>>4:v&15;
}
static unsigned source_y(unsigned y,unsigned top,unsigned fit){return fit?(y*200+100)/192:y+top;}
static unsigned source_x(unsigned x,unsigned width){return (x*320+160)/width;}
/* Prefer removing eight uniform background rows to deleting glyph scanlines.
 * The physical video mode remains 192 lines; nonblank edges still use Fit. */
static void resolve_view(unsigned *top,unsigned *fit){
 if(!*fit||browser_visible)return;
 unsigned colour=machine.fb[0]&15,blank=colour*17,upper=0,lower=0;
 for(unsigned y=0;y<8;y++){
  unsigned x=0;while(x<160&&machine.fb[y*160+x]==blank)x++;
  if(x!=160)break;upper++;
 }
 for(unsigned y=0;y<8;y++){
  unsigned x=0;while(x<160&&machine.fb[(199-y)*160+x]==blank)x++;
  if(x!=160)break;lower++;
 }
 if(upper+lower<8)return;
 unsigned crop=4;if(crop>upper)crop=upper;if(crop+lower<8)crop=8-lower;
 *top=crop;*fit=0;
}
void c64_audio_sample(int16_t sample){
 /* PCM-only conditioning. The default autonomous AY mapper is unchanged.
  * Remove DC (~20 Hz cutoff) and restore 12 dB before coarse AY quantization. */
 static const uint16_t levels[16]={0,836,1212,1773,2619,3875,5397,8823,10392,16706,23339,29292,36969,46421,55195,65535};
   pcm_samples++;float a=(sample<0?-(int32_t)sample:sample)/32768.0f;if(a>pcm_peak)pcm_peak=a;
   pcm_dc+=((int32_t)sample*256-pcm_dc)/128;
   int32_t value=((int32_t)sample-pcm_dc/256)*4+32768;
   unsigned v=value<0?0:value>65535?65535:(unsigned)value;
   unsigned level=0;for(unsigned j=1;j<16;j++)if(v>=(levels[j-1]+levels[j])/2)level=j;
   if(audio_count<512)audio_queue[audio_count++]=level;else audio_dropped++;
}
static unsigned get16(const uint8_t *p){return p[0]|(unsigned)p[1]<<8;}
static void put16(uint8_t *p,unsigned v){p[0]=v;p[1]=v>>8;}
static void put32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=v>>(8*i);}
static void report(ac_call *c,int result){
 memset(c->frame,0,64);memcpy(c->frame,"C640",4);put32(c->frame+4,result);
 c->frame[8]=ready;c->frame[9]=recommended_video;put32(c->frame+12,ticks_total);put32(c->frame+16,pcm_samples);
 put32(c->frame+28,crt_reads);put32(c->frame+32,crt_bytes);
 put32(c->frame+20,sizeof(machine));
 put32(c->frame+24,audio_dropped);
}

/* PRG transfers stream into guest memory. VERIFY compares instead of writing. */
static int prg_transfer(acx_handle file,unsigned bytes,unsigned address,int use_header,int verify,unsigned *end){
 if(bytes<2)return ACX_INVALID;
 int r=read_exact(file,0,io_buf,2);if(r)return r;
 if(use_header)address=get16(io_buf);
 if(bytes-2>65536-address)return ACX_RANGE;
 unsigned at=2;
 while(at<bytes){unsigned n=bytes-at;if(n>512)n=512;r=read_exact(file,at,io_buf,n);if(r)return r;
   if(verify){if(memcmp(machine.ram+address,io_buf,n))return ACX_CONFLICT;}
   else memcpy(machine.ram+address,io_buf,n);
   at+=n;address+=n;
 }*end=address;return 0;
}
static int disk_load(acx_handle f,const uint8_t *name,unsigned len,unsigned address,int use_header,int verify,unsigned *end){
 unsigned t,s;int r=disk_find(f,name,len,&t,&s);if(r)return r;
 memset(seen_sector,0,sizeof(seen_sector));unsigned header=0;
 while(t){
   r=visit_sector(t,s);if(r)return r;r=sector_read(f,t,s,io_buf);if(r)return r;
   unsigned next_t=io_buf[0],next_s=io_buf[1],n=next_t?254:next_s?next_s-1:256;
   if(n>254)return ACX_INVALID;
   unsigned first=2;
   if(!header){if(n<2)return ACX_INVALID;if(use_header)address=get16(io_buf+2);first+=2;n-=2;header=1;}
   if(n>65536-address)return ACX_RANGE;
   if(verify){if(memcmp(machine.ram+address,io_buf+first,n))return ACX_CONFLICT;}
   else memcpy(machine.ram+address,io_buf+first,n);
   address+=n;t=next_t;s=next_s;
 }*end=address;return 0;
}
static int host_load(const char *path,unsigned address,int use_header,int verify,unsigned *end){
 acx_storage_entry e={.size=sizeof(e)};acx_handle f;
 int r=store->stat(store->base.context,lease,path,&e);if(r)return r;
 r=open_file(path,ACX_STORAGE_READ,&f);if(r)return r;
 return close_file(f,prg_transfer(f,e.bytes,address,use_header,verify,end));
}
static int directory_line(unsigned *address,unsigned number,const uint8_t *text,unsigned bytes){
 if(*address>65536-(bytes+5))return ACX_RANGE;
 unsigned at=*address;put16(machine.ram+at,at+bytes+5);put16(machine.ram+at+2,number);
 memcpy(machine.ram+at+4,text,bytes);machine.ram[at+4+bytes]=0;*address+=bytes+5;return 0;
}
static int directory_load(unsigned address,unsigned *end){
 const uint8_t title[]="\"C64 PICOCART\"";
 int r=directory_line(&address,0,title,sizeof(title)-1);if(r)return r;
 if(mounted[0]){
   acx_handle f;r=open_file(mounted,ACX_STORAGE_READ,&f);if(r)return r;
   unsigned t=18,s=1;memset(seen_sector,0,sizeof(seen_sector));
   while(t&&!r){
     r=visit_sector(t,s);if(r)break;r=sector_read(f,t,s,io_buf);if(r)break;t=io_buf[0];s=io_buf[1];
     for(unsigned i=0;i<8&&!r;i++){
       const uint8_t *e=io_buf+32*i;if((e[2]&0x87)!=0x82)continue;
       uint8_t text[23];text[0]='"';unsigned n=0;while(n<16&&e[n+5]!=0xa0){text[n+1]=e[n+5];n++;}
       text[++n]='"';memcpy(text+n+1," PRG",4);r=directory_line(&address,get16(e+30),text,n+5);
     }
   }
   r=close_file(f,r);if(r)return r;
 }else{
   acx_storage_entry e={.size=sizeof(e)};uint32_t next=0;
   while((r=store->list(store->base.context,lease,"/C64",&next,&e))==ACX_OK){
     if(e.flags&ACX_STORAGE_DIRECTORY)continue;
     uint8_t text[96];unsigned n=strlen(e.name);if(n>80)n=80;text[0]='"';
     for(unsigned i=0;i<n;i++)text[i+1]=upper(e.name[i]);text[n+1]='"';
     r=directory_line(&address,(e.bytes+253)/254,text,n+2);if(r)return r;
   }if(r!=ACX_END)return r;
 }
 if(address>65534)return ACX_RANGE;put16(machine.ram+address,0);*end=address+2;return 0;
}
static int guest_load(void){
 unsigned len=machine.ram[0xb7],ptr=get16(machine.ram+0xbb),end=0;
 if(machine.ram[0xba]!=8 || !len || len>80 || ptr+len>65536)return ACX_INVALID;
 uint8_t name[80];memcpy(name,machine.ram+ptr,len);
 unsigned address=machine.cpu.X|machine.cpu.Y<<8;
 int r;
 if(len==1&&name[0]=='$'){
   if(machine.cpu.A)return ACX_UNSUPPORTED;
   r=directory_load(machine.ram[0xb9]?0x801:address,&end);
 }else if(mounted[0]){
   acx_handle f;r=open_file(mounted,ACX_STORAGE_READ,&f);if(r)return r;
   r=close_file(f,disk_load(f,name,len,address,machine.ram[0xb9]!=0,machine.cpu.A!=0,&end));
 }else{
   char path[96];r=make_path(path,name,len);
   if(!r)r=host_load(path,address,machine.ram[0xb9]!=0,machine.cpu.A!=0,&end);
   if(r && len<=76){
     /* BASIC names without an extension conventionally refer to PRG files. */
     int has_dot=0;for(unsigned i=0;i<len;i++)if(name[i]=='.')has_dot=1;
     if(!has_dot){memcpy(name+len,".PRG",4);r=make_path(path,name,len+4);if(!r)r=host_load(path,address,machine.ram[0xb9]!=0,machine.cpu.A!=0,&end);}
   }
 }
 if(!r){machine.cpu.X=end;machine.cpu.Y=end>>8;put16(machine.ram+0xae,end);}return r;
}
static int guest_save(void){
 unsigned len=machine.ram[0xb7],ptr=get16(machine.ram+0xbb);
 if(mounted[0] || machine.ram[0xba]!=8 || ptr+len>65536)return ACX_UNSUPPORTED;
 char path[96];int r=make_path(path,machine.ram+ptr,len);if(r)return r;
 unsigned begin=machine.ram[machine.cpu.A]|(unsigned)machine.ram[(uint8_t)(machine.cpu.A+1)]<<8,end=machine.cpu.X|machine.cpu.Y<<8;
 if(end<begin)return ACX_RANGE;
 acx_handle f;r=open_file(path,ACX_STORAGE_READ|ACX_STORAGE_WRITE|ACX_STORAGE_CREATE,&f);if(r)return r;
 put16(io_buf,begin);uint32_t done=0;
 r=store->write(store->base.context,f,0,io_buf,2,&done);if(!r&&done!=2)r=ACX_IO_ERROR;
 unsigned offset=2;
 while(!r && begin<end){unsigned n=end-begin;if(n>512)n=512;done=0;
   r=store->write(store->base.context,f,offset,machine.ram+begin,n,&done);
   if(!r&&done!=n)r=ACX_IO_ERROR;begin+=done;offset+=done;
 }
 if(!r)r=store->flush(store->base.context,f);return close_file(f,r);
}
static int load_message(unsigned address,unsigned phase){
 /* Synthetic JSR, returning to the trapped public LOAD entry. The real ROM
  * screen editor/CHROUT runs normally, including message flags and IRQs. */
 machine.ram[0x100+machine.cpu.S--]=0xff;
 machine.ram[0x100+machine.cpu.S--]=0xd4;
 machine.cpu.PC=address;load_phase=phase;return 2;
}
int c64_host_trap(uint16_t pc){
 if(pc==0xffd5){
  if(load_phase&&machine.cpu.S!=load_registers.S)load_phase=0;
  if(load_phase){
   unsigned phase=load_phase;machine.cpu=load_registers;load_phase=0;
   if(phase==2)return 1; /* return the completed LOAD result after its message */
  }else if(machine.ram[0xba]==8&&
       !memcmp(machine.rom_kernal+0x15af,"\xa5\x9d\x10\x1e",4)&&
       !memcmp(machine.rom_kernal+0x15d2,"\xa0\x49\xa5\x93\xf0\x02\xa0\x59\x4c\x2b\xf1",11)){
   load_registers=machine.cpu;machine.ram[0x93]=machine.cpu.A;
   put16(machine.ram+0xc3,machine.cpu.X|machine.cpu.Y<<8);machine.ram[0x90]=0;
   return load_message(0xf5af,1);
  }
 }
 io_error=pc==0xffd5?guest_load():guest_save();
 machine.cpu.P=(machine.cpu.P&~1u)|(io_error?1u:0u);
 machine.cpu.A=io_error==ACX_CONFLICT?28:io_error?4:0;
 machine.ram[0x90]=io_error?0x80:0;
 if(pc==0xffd5&&!io_error&&
    !memcmp(machine.rom_kernal+0x15d2,"\xa0\x49\xa5\x93\xf0\x02\xa0\x59\x4c\x2b\xf1",11)){
  load_registers=machine.cpu;return load_message(0xf5d2,2);
 }
 return 1;
}
static void execute(unsigned ticks){
 ticks+=cycle_remainder;cycle_remainder=ticks%63;ticks-=cycle_remainder;
 while(ticks){
   unsigned n=ticks>2016?2016:ticks;
   fast_keyboard();unsigned actual=fast_run(n);ticks_total+=actual;
   /* A bounded raster chunk fits this multiply in 32 bits. */
   kbd_update(&machine.kbd,actual*1000000u/C64_FREQUENCY);
   ticks=ticks>actual?ticks-actual:0;
 }
}
static void type_run(void){memcpy(machine.ram+0x277,"RUN\r",4);machine.ram[0xc6]=4;}
static int load_selected(void){
 if(!selected[0])return ACX_INVALID;
 if(extension(selected,".CRT")||extension(selected,".BIN")){
   int r=crt_load();if(!r){load_phase=0;_c64_init_key_map(&machine);memset(key_state,0,sizeof(key_state));audio_count=0;history_valid=attribute_valid=0;}return r;
 }
 if(extension(selected,".D64")){
   acx_storage_entry e={.size=sizeof(e)};int r=store->stat(store->base.context,lease,selected,&e);
   if(r)return r;if(e.bytes!=174848&&e.bytes!=175531&&e.bytes!=196608&&e.bytes!=197376)return ACX_INVALID;
   strcpy(mounted,selected);return 0;
 }
 unsigned end;int r=host_load(selected,0,1,0,&end);
 if(!r){mounted[0]=0;put16(machine.ram+0x2d,end);put16(machine.ram+0x2f,end);put16(machine.ram+0x31,end);type_run();}return r;
}
/* Matrix packet follows the TS2068 rows FE,FD,FB,F7,EF,DF,BF,7F. */
static const uint8_t keys[40]={
 0,'Z','X','C','V','A','S','D','F','G','Q','W','E','R','T',
 '1','2','3','4','5','0','9','8','7','6','P','O','I','U','Y',
 C64_KEY_RETURN,'L','K','J','H',' ',0,'M','N','B'
};
static const uint8_t symbol_keys[40]={
 0,':','~','?','/','A','S','D','F','G','Q','W','E','<','>',
 '!','"','#','$','%','_',')','(','\'','&','"',';', 'I','U','Y',
 C64_KEY_RETURN,'=','+','-','H',C64_KEY_CBM,0,'.',',','*'
};
static void keyboard(const uint8_t *rows){
 int shift=rows[0]&1,symbol=rows[7]&2;
 for(unsigned i=0;i<40;i++){
   unsigned key=symbol?symbol_keys[i]:keys[i];int down=!!(rows[i/5]&(1u<<(i%5)));
   if(!key)continue;
   if(shift&&symbol){
     if(i>=15&&i<=18)key=C64_KEY_F5+i-15;
     else if(i==20)key=C64_KEY_HOME;
     else if(i==30)key=C64_KEY_CTRL;
     else down=0;
   }
   if(shift&&!symbol){
     if(i==15)key=C64_KEY_F1;
     else if(i>=16&&i<=18)key=C64_KEY_F1+(i-15);
     else if(i==19)key=C64_KEY_CSRLEFT;
     else if(i==20)key=C64_KEY_DEL;
     else if(i==21)key=C64_KEY_STOP;
     else if(i==22)key=C64_KEY_CSRRIGHT;
     else if(i==23)key=C64_KEY_CSRUP;
     else if(i==24)key=C64_KEY_CSRDOWN;
     else if(i==30)key=C64_KEY_RESTORE;
     else if(key>='A'&&key<='Z')key+=32;
   }
   unsigned desired=down?key:0;
   if(key_state[i]!=desired){if(key_state[i])c64_key_up(&machine,key_state[i]);key_state[i]=desired;}
   if(desired)c64_key_down(&machine,desired);
 }
}
static void rgb_strip(ac_call *c,unsigned top,unsigned fit,unsigned y0,unsigned rows){
 resolve_view(&top,&fit);
 for(unsigned y=0;y<rows;y++)for(unsigned x=0;x<512;x++){
   unsigned colour=pixel(source_x(x,512),source_y(y0+y,top,fit));const uint8_t *v=rgb[colour];
   c->frame[y*512+x]=(v[1]&0xe0)|((v[0]>>3)&0x1c)|(v[2]>>6);
 }
}
/* Two screen planes. ECM uses per-scanline attributes; mode 7 uses 8x8 cells. */
static void render(unsigned format,unsigned top,unsigned fit){
 resolve_view(&top,&fit);
 unsigned reuse=format==17&&history_valid&&history_shape==17&&render_top==top&&render_fit==fit;
 if(reuse)memcpy(output,previous,12288);else memset(output,0,12288);
 render_top=top;render_fit=fit;
 if(format==14){
   unsigned counts[16]={0};
   for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x++)counts[pixel(source_x(x,256),source_y(y,top,fit))]++;
   unsigned chosen=0;
   for(unsigned i=0;i<4;i++){unsigned best=0;for(unsigned j=1;j<16;j++)if(counts[j]>counts[best])best=j;if(!counts[best])break;chosen|=1u<<best;counts[best]=0;}
   /* Stable index order avoids changing packed pixels when only colour
    * frequency changes. Build nearest-colour decisions once, not per pixel. */
   memset(quad_colours,0,sizeof(quad_colours));
   for(unsigned v=0,i=0;v<16;v++)if(chosen&(1u<<v))quad_colours[i++]=v;
   uint8_t map[16];
   for(unsigned v=0;v<16;v++){
     unsigned best=0;for(unsigned i=1;i<4;i++)if(distance(rgb[v],rgb[quad_colours[i]])<distance(rgb[v],rgb[quad_colours[best]]))best=i;
     map[v]=best;
   }
   for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x++){
     unsigned best=map[pixel(source_x(x,256),source_y(y,top,fit))];
     unsigned at=y*32+x/8+(x%8>=4?6144:0);output[at]|=best<<(6-(x%4)*2);
   }
 }else if(format==13){
   for(unsigned y=0;y<192;y++)for(unsigned cell=0;cell<32;cell++){
     unsigned counts[8]={0};uint8_t row[8];
     for(unsigned b=0;b<8;b++){row[b]=zx_index[pixel(source_x(cell*8+b,256),source_y(y,top,fit))];counts[row[b]]++;}
     unsigned paper=0,ink=0;for(unsigned i=1;i<8;i++)if(counts[i]>counts[paper])paper=i;
     ink=paper?0:7;for(unsigned i=0;i<8;i++)if(i!=paper&&counts[i]>counts[ink])ink=i;
     unsigned at=((y&192)*32+(y&7)*256+(y&56)*4)+cell;
     output[6144+at]=0x40|(paper<<3)|ink;
     for(unsigned b=0;b<8;b++)if(distance(zx_rgb[row[b]],zx_rgb[ink])<distance(zx_rgb[row[b]],zx_rgb[paper]))output[at]|=128>>b;
   }
 }else if(format==8){
   for(unsigned y=0;y<192;y++)for(unsigned x=0;x<512;x++){
     unsigned v=pixel(source_x(x,512),source_y(y,top,fit));
     if(v && v!=6 && v!=9){unsigned at=(y&192)*32+(y&7)*256+(y&56)*4;output[at+((x>>3)&1)*6144+x/16]|=128>>(x&7);}
   }
 }else{
   mode7_rows=0;
   uint8_t ys[192];for(unsigned y=0;y<192;y++)ys[y]=source_y(y,top,fit);
   for(unsigned cy=0;cy<24;cy++){
    uint32_t changed=reuse?0:0xfffffu;
    for(unsigned y=0;y<8;y++){
      unsigned yy=ys[cy*8+y];
      if(machine.dirty_rows[yy])changed|=machine.dirty_blocks[yy]?machine.dirty_blocks[yy]:0xfffffu;
    }
    if(!changed)continue;
    mode7_rows|=1u<<cy;
    for(unsigned cx=0;cx<64;cx++){
     unsigned first=cx*5/16,last=(cx*5+4)/16;
     if(!(changed&((1u<<first)|(1u<<last))))continue;
     uint8_t counts[16]={0},tile[8][5];
     /* Each eight host pixels are exactly five C64 pixels, repeated
      * 2/1/2/1/2 times. Decode once and retain all sixteen C64 colours. */
     for(unsigned y=0;y<8;y++)for(unsigned x=0;x<5;x++){
       unsigned xx=cx*5+x,yy=ys[cy*8+y];
       unsigned v=machine.fb[yy*160+xx/2];v=(xx&1)?v>>4:v&15;
       if(browser_visible&&yy<8)v=pixel(xx,yy);
       tile[y][x]=v;counts[v]+=(x&1)?1:2;
     }
     unsigned paper=0,ink;for(unsigned i=1;i<16;i++)if(counts[i]>counts[paper])paper=i;
     ink=paper?0:1;for(unsigned i=0;i<16;i++)if(i!=paper&&counts[i]>counts[ink])ink=i;
     /* Keep pair orientation stable when only coverage changes. */
     if(ink>paper){unsigned swap=ink;ink=paper;paper=swap;}
     /* ULA+ BORDER is CLUT-0 paper 0. Reserve that entry for VIC $D020;
      * swap this one pair orientation so black pixels use an ink entry. */
     if(paper==0&&ink<8){unsigned swap=paper;paper=ink;ink=swap;}
     unsigned group=((ink>>3)<<1)|(paper>>3);
     attributes[(cx&1)*768+cy*32+cx/2]=(group<<6)|((paper&7)<<3)|(ink&7);
     unsigned mask=colour_choice[paper][ink];
     for(unsigned y=0;y<8;y++){
       unsigned yy=cy*8+y,at=(yy&192)*32+(yy&7)*256+(yy&56)*4+(cx&1)*6144+cx/2;
       const uint8_t *v=tile[y];
       output[at]=((mask>>v[0]&1)?0xc0:0)|((mask>>v[1]&1)?0x20:0)|((mask>>v[2]&1)?0x18:0)|((mask>>v[3]&1)?4:0)|((mask>>v[4]&1)?3:0);
     }
   }
   }
 }
}
static __attribute__((noinline)) int push_ack(void){acx_push_status s={.size=sizeof(s)};return !push_api->status(push_api->base.context,&s)&&!s.state&&s.completed_token==token;}
#include "mode7_push.inc"
static int push_compile(ac_call *c){
 if(shape==17)return mode7_compile(c);
 pp_result r;if(pp_compile(&display,&cursor,code,sizeof(code),2048,&r)<0)return ACX_INVALID;
 int result=push_api->submit(push_api->base.context,code,r.code_bytes,saved_sp,&token);c->palette[63]=cursor.done;return result;
}
static int push_begin(ac_call *c,const uint8_t *p){
 if(active || !ready || (p[4]!=13&&p[4]!=8&&p[4]!=17&&p[4]!=16&&p[4]!=14&&p[4]!=25))return ACX_INVALID;
 shape=p[4];saved_sp=get16(p+6);output=c->frame;
 unsigned border=fast_border();const uint8_t *bc=rgb[border];
 c->palette[60]=border;c->palette[61]=(bc[1]&224)|((bc[0]>>3)&28)|(bc[2]>>6);c->palette[62]=zx_index[border];
 if(shape==25){
   uint8_t ay[14];unsigned harmonic=p[3]==2;
   if(harmonic)fast_sid_ay(ay);
   unsigned n=harmonic?14:p[3]?audio_count:0,bytes=(n+3)&~1u,at=0,last=65536;
   code[at++]=0xf3;code[at++]=0x31;put16(code+at,0xe000+bytes);at+=2;
   for(unsigned i=bytes;i;i-=2){
     const uint8_t *source=harmonic?ay:audio_queue;
     unsigned offset=i-2,lo=offset==0?(n&255):offset<n+2?source[offset-2]:0;
     unsigned hi=offset==0?(harmonic?128:n>>8):offset+1<n+2?source[offset-1]:0,value=lo|(hi<<8);
     if(value!=last){code[at++]=0x01;put16(code+at,value);at+=2;last=value;}
     code[at++]=0xc5;
   }
   audio_count=0;
   code[at++]=0xed;code[at++]=0x7b;put16(code+at,saved_sp);at+=2;
   code[at++]=0xc3;put16(code+at,saved_sp+2);at+=2;
   int r=push_api->submit(push_api->base.context,code,at,saved_sp,&token);
   if(!r){cursor.done=1;active=1;c->palette[63]=1;}return r;
 }
 unsigned plane=shape==16?768:6144,rows=shape==16?24:192;
 if(shape==16)memcpy(output,attributes,1536);else render(shape,p[2],p[3]);
 if(shape==14)for(unsigned i=0;i<4;i++){const uint8_t *v=rgb[quad_colours[i]];c->palette[i]=(v[1]&0xe0)|((v[0]>>3)&0x1c)|(v[2]>>6);}
 if(shape==17){
  display.force=!history_valid||history_shape!=17||!attribute_valid||!(++refresh&63);
  cursor=(pp_cursor){0};active=1;return push_compile(c);
 }
 unsigned history=shape==16?attribute_valid:history_valid&&history_shape==shape;
 unsigned hist_offset=shape==16?12288:0;
 for(unsigned i=0;i<2;i++)planes[i]=(pp_plane){output+i*plane,history?previous+hist_offset+i*plane:0,12288-i*plane,history?(shape==16?1536:12288)-i*plane:0,rows,32,32,shape==16?(i?0x7800:0x5800):(i?0x6000:0x4000),32,PP_LINEAR};
 unsigned force=!history;if(shape!=16)++refresh;if(!(refresh&63))force=1;
 display=(pp_frame){planes,2,saved_sp,force};
 if(pp_begin(&display,&cursor))return ACX_INVALID;active=1;return push_compile(c);
}
static int boot(const ac_services *s){
 ready=0;load_phase=0;
 if(lease&&store)store->release(store->base.context,lease);lease=0;
 int r=storage_bind(s);if(r)return r;
 r=rom_file("/C64/BASIC.ROM",machine.rom_basic,8192);if(r)return r;
 r=rom_file("/C64/KERNAL.ROM",machine.rom_kernal,8192);if(r)return r;
 r=rom_file("/C64/CHAR.ROM",machine.rom_char,4096);if(r)return r;
 crt_path[0]=0;fast_cart_detach();_c64_init_key_map(&machine);
 init_colours();ready=1;return 0;
}
__attribute__((section(".text.entry")))
void entry(const ac_services *s,ac_call *c){
 if(!s||!c||s->abi!=2||s->size<sizeof(*s)||c->abi!=2||c->size<sizeof(*c)||!c->frame||c->frame_bytes<12288||!c->palette||c->palette_bytes<64)return;
 if(c->event==AC_INIT){
   const acx_services *x=acx_services_available(s);uint32_t n=0;push_api=x?x->query(ACX_MODULE_PUSH,1,&n):0;
   if(!service_valid((const acx_table*)push_api,n,sizeof(*push_api)))push_api=0;
   ready=active=history_valid=attribute_valid=browser_visible=load_phase=0;cycle_remainder=0;ticks_total=pcm_samples=audio_dropped=audio_count=0;pcm_peak=0;pcm_dc=0;mounted[0]=selected[0]=0;browse_cursor=0;memset(key_state,0,sizeof(key_state));
   memset(c->palette,0,64);report(c,0);return;
 }
 if(c->event!=AC_RUN)return;
 if(!c->input||c->input_bytes<2){report(c,ACX_INVALID);return;}
 const uint8_t *p=c->input;unsigned op=p[1];int r=0;
 if(active&&op!=20&&op!=21){active=0;history_valid=attribute_valid=0;report(c,ACX_CANCELLED);return;}
 if(op==1){r=boot(s);report(c,r);return;}
 if(op==0){report(c,io_error);return;}
 if(op==30){r=lease&&store?store->release(store->base.context,lease):0;lease=0;ready=0;report(c,r);return;}
 if(!ready){report(c,ACX_INVALID);return;}
 switch(op){
 case 3:load_phase=0;fast_reset();_c64_init_key_map(&machine);memset(key_state,0,sizeof(key_state));history_valid=0;audio_count=0;break;
 case 4:{unsigned n=c->input_bytes>=4?get16(p+2):0;if(n>19656)n=19656;execute(n);recommended_video=quad_suitable()?3:7;break;}
 case 9:if(c->input_bytes<12)r=ACX_INVALID;else{keyboard(p+2);fast_joystick(p[11],p[10]);}break;
 case 18:if(c->input_bytes<6||p[2]>8||p[3]>2||!p[5]||p[5]>24||(unsigned)p[4]+p[5]>192)r=ACX_RANGE;else{rgb_strip(c,p[2],p[3],p[4],p[5]);return;}break;
 case 19:if(c->input_bytes<8||!push_api||p[2]>8||p[3]>2)r=ACX_INVALID;else{r=push_begin(c,p);if(!r)return;}break;
 case 20:if(!active||!push_ack()||cursor.done)r=ACX_INVALID;else{r=push_compile(c);if(!r)return;}break;
 case 21:if(!active||!push_ack()||!cursor.done)r=ACX_INVALID;else{if(shape==25){active=0;return;}if(shape!=16){memcpy(previous,c->frame,12288);history_shape=shape;history_valid=1;memset(machine.dirty_rows,0,200);memset(machine.dirty_blocks,0,sizeof(machine.dirty_blocks));}if(shape==16||shape==17){memcpy(previous+12288,attributes,1536);attribute_valid=1;}active=0;return;}break;
 case 22:r=browse_next();history_valid=0;report(c,r);strncpy((char*)c->frame+64,selected,95);return;
 case 23:r=load_selected();if(!r)browser_visible=0;history_valid=0;break;
 case 24:mounted[0]=0;break;
 case 25:memset(c->frame,0,64);put16(c->frame,audio_count);memcpy(c->frame+64,audio_queue,audio_count);audio_count=0;return;
 case 26:history_valid=attribute_valid=0;browse_cursor=0;break;
 case 27:if(c->input_bytes<6||get16(p+4)>256||get16(p+2)+get16(p+4)>65536)r=ACX_RANGE;else{memcpy(c->frame+64,machine.ram+get16(p+2),get16(p+4));report(c,0);return;}break;
 case 28:load_phase=0;crt_path[0]=0;fast_cart_detach();_c64_init_key_map(&machine);memset(key_state,0,sizeof(key_state));history_valid=attribute_valid=0;audio_count=0;break;
 default:r=ACX_UNSUPPORTED;
 }if(r){active=history_valid=attribute_valid=0;}report(c,r);
}
