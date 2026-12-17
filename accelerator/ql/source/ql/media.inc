/* QLAY tape records and ZX8302 timing adapted from QLRun (MIT).
 * Generic file access remains in the runtime; all QL semantics live here. */
#include "accelerator_io.h"
static const acx_storage_v1 *media_api;
static acx_handle media_lease,media_file;
static struct {char path[96];uint32_t size,offset;} drives[2];
static uint8_t sector[686],cache_unit=255,cache_dirty;
static uint32_t cache_base;
static uint8_t opened_unit=255,md_ready,md_tracks,md_gap,md_silent;
static uint32_t md_anchor,md_latched,md_full_until;
static uint16_t md_latch_offset;
static uint8_t format_unit=255,format_verifying,format_verified;
static uint32_t format_offset,burst_start,burst_bytes;
static uint8_t *media_scratch;
static uint32_t md_reads,md_empty;
static uint32_t md_activity;
static int32_t md_io_error,media_result;
static char media_folder[96]="/QL",media_choice[96];
static int media_claim(void){
 if(media_lease)return 0;
 return media_api?media_api->claim(0,3,&media_lease):ACX_UNSUPPORTED;
}
static int media_open(unsigned u){
 if(opened_unit==u&&media_file)return 0;
 if(media_file){int r=media_api->close(0,media_file);if(r)return r;media_file=0;}
 int r=media_api->open(0,media_lease,drives[u].path,3,&media_file);
 opened_unit=r?255:u;return r;
}
static int cache_flush(void){
 if(!cache_dirty)return 0;
 int r=media_open(cache_unit);uint32_t n;
 if(!r)r=media_api->write(0,media_file,cache_base,sector,512,&n);
 if(!r&&n!=512)r=ACX_IO_ERROR;
 if(!r)r=media_api->write(0,media_file,cache_base+512,sector+512,174,&n);
 if(!r&&n!=174)r=ACX_IO_ERROR;
 if(!r)cache_dirty=0;
 return r;
}
static int cache_load(unsigned u,uint32_t offset){
 uint32_t base=offset-offset%686;
 if(cache_unit==u&&cache_base==base)return 0;
 int r=cache_flush();uint32_t n;
 if(!r)r=media_open(u);
 if(!r)r=media_api->read(0,media_file,base,sector,512,&n);
 if(!r&&n!=512)r=ACX_IO_ERROR;
 if(!r)r=media_api->read(0,media_file,base+512,sector+512,174,&n);
 if(!r&&n!=174)r=ACX_IO_ERROR;
 if(r){if(!cache_dirty)cache_unit=255;return r;}
 cache_unit=u;cache_base=base;return 0;
}
static int md_unit(void){for(unsigned i=0;i<2;i++)if((mdv_selected&(1u<<i))&&drives[i].size)return i;return -1;}
static int md_gap_at(unsigned offset){return sector[12]!=255||offset<6||(offset>=28&&offset<34)||offset>=((format_unit==cache_unit&&!format_verified)?652u:566u);}
static int md_preamble(unsigned offset){return (offset>=6&&offset<12)||(offset>=34&&offset<40)||((format_unit!=cache_unit||format_verified)&&(offset>=44&&offset<52));}
static void md_raise(void){if(interrupt_mask&32)interrupts|=1;}
static void mdv_advance(void){
 int u=md_unit();
 if(u<0){md_ready=0;if(!mdv_selected){md_anchor=guest_cycles;md_gap=0;}else if((uint32_t)(guest_cycles-md_anchor)>=36000&&!md_gap){md_gap=1;md_raise();}return;}
 if(md_io_error)return;
 /* The ROM waits on a RAM flag while ignoring unwanted record bodies.
  * Skip only after no status/track access for sixty byte times; active
  * readers, record headers, inter-record gaps, FORMAT and writes retain
  * their original timing. Do not accelerate a motor left on by a program. */
 unsigned idle_off=drives[u].offset%686;
 if((interrupt_mask&32)&&!(interrupts&1)&&((cpu.sr&0x700)<0x200)&&!(mdv_control&12)&&format_unit==255&&idle_off>=52&&idle_off<566&&(uint32_t)(guest_cycles-md_activity)>=18000){
  if((md_io_error=cache_load(u,drives[u].offset)))return;
  if(sector[12]==255){drives[u].offset+=566-idle_off;md_anchor=guest_cycles;md_ready=md_tracks=0;md_gap=1;md_raise();return;}
 }
 /* Transmitted bytes advance the logical record in mdv_write. Advancing
  * here as well inserts phantom bytes when the CPU takes longer between TX
  * writes (notably with 68008 bus contention during FORMAT). */
 if((mdv_control&4)||(format_unit==(unsigned)u&&!format_verified&&(mdv_control&8))){md_anchor=guest_cycles;return;}
 if((int32_t)(guest_cycles-md_anchor)<0)return;
 unsigned steps=(guest_cycles-md_anchor)/600;if(!steps)return;
 if(md_tracks){if((uint32_t)(guest_cycles-md_latched)<2400){md_anchor=guest_cycles;return;}md_tracks=0;}
 while(steps--){
  if((md_io_error=cache_load(u,drives[u].offset)))return;
  unsigned off=drives[u].offset%686,oldgap=md_gap_at(off);
  if(mdv_control&8){sector[off]=sector[(off+1)%686]=0;cache_dirty=1;}
  drives[u].offset+=2;if(drives[u].offset>=drives[u].size)drives[u].offset=0;
  if((md_io_error=cache_load(u,drives[u].offset)))return;
  off=drives[u].offset%686;unsigned gap=md_gap_at(off);
  if(sector[12]!=255){if(md_silent<60)md_silent++;}else md_silent=0;
  if(!gap)md_gap=0;else if(!md_gap){if(!oldgap||md_silent>=60){md_raise();md_gap=1;}else if(sector[12]==255)md_gap=1;}
  md_ready=!gap&&!md_preamble(off);md_anchor+=600;
 }
}
static unsigned mdv_status(void){
 md_activity=guest_cycles;mdv_advance();int u=md_unit();
 /* Account for 68008 I/O bus waits while the 68000-timed core polls an
  * in-record latch. This keeps the ROM's finite unrolled poll loop in sync. */
 if(u>=0&&!md_ready&&!md_tracks&&!md_io_error&&!md_gap_at(drives[u].offset%686)&&!md_preamble(drives[u].offset%686))hw_tick(24);
 unsigned s=(int32_t)(guest_cycles-md_full_until)<0?2:0;
 if(u<0)return s|8;
 if(md_io_error)return s|8;
 if(cache_load(u,drives[u].offset)){md_io_error=ACX_IO_ERROR;return s|8;}
 return s|(md_gap_at(drives[u].offset%686)?8:md_ready?4:0);
}
static unsigned mdv_track(unsigned track){
 md_activity=guest_cycles;mdv_advance();int u=md_unit();
 if(u<0||!md_ready||md_io_error){md_empty++;return 0;}
 unsigned bit=1u<<track,off=drives[u].offset%686;
 if(!md_tracks||(md_tracks&bit)){md_latch_offset=off;md_tracks=0;md_latched=guest_cycles;}
 unsigned value=sector[(md_latch_offset+track)%686];md_reads++;md_tracks|=bit;
 if(md_tracks==3){md_tracks=0;md_ready=0;md_anchor=guest_cycles;}
 return value;
}
static int format_finish(void){
 if(format_unit==255)return 0;
 unsigned u=format_unit;int r=cache_flush();
 if(format_verified&&!r){
  unsigned found=0;
  for(uint32_t base=0;base<drives[u].size;base+=686){
   if((r=cache_load(u,base)))break;
   if(sector[12]==255&&!sector[13]){api->copy(media_scratch,sector+52,512);found=1;break;}
  }
  if(found&&!r)for(uint32_t base=0;base<drives[u].size;base+=686){
   if((r=cache_load(u,base)))break;
   if(media_scratch[sector[13]*2]==255){sector[12]=0;cache_dirty=1;}
  }
  if(!r)r=cache_flush();
 }
 format_unit=255;format_verifying=format_verified=0;return r;
}
static void mdv_control_write(unsigned value){
 mdv_advance();int u=md_unit();unsigned old=mdv_control;
 /* The consumed header-checksum latch is behind the erase head. Do not
  * erase it when a fast 68000-timed CPU enables erase before the next pair. */
 if(u>=0&&!(old&8)&&(value&8)&&!md_ready&&!md_tracks&&drives[u].offset%686==26){drives[u].offset+=2;md_anchor=guest_cycles;}

 if(u>=0&&(old&8)&&!(old&4)&&(value&4)){
  if(format_unit==(unsigned)u&&!format_verified)drives[u].offset=format_offset;
  else{
  uint32_t base=drives[u].offset-drives[u].offset%686;
  if(drives[u].offset%686<12)base=base?base-686:drives[u].size-686;
  drives[u].offset=base+28;
  }
  burst_start=drives[u].offset;burst_bytes=0;md_anchor=guest_cycles;md_full_until=0;
 }
 if((old&4)&&!(value&4)){
  if(u>=0&&format_unit==(unsigned)u&&!format_verified){
   format_offset=drives[u].offset;
   if(burst_bytes!=28){format_offset+=34;if(format_offset>=drives[u].size-686)format_offset=0;}
   drives[u].offset=format_offset;md_anchor=guest_cycles;
  }
  md_io_error=cache_flush();
 }
 if(u>=0&&format_unit==(unsigned)u&&(old&8)&&!(value&12))format_verifying=1;
 if(u>=0&&format_unit==(unsigned)u&&format_verifying&&!(old&12)&&(value&8)){format_verified=1;format_verifying=0;}
 if((old&2)&&!(value&2)){
  unsigned selected=((mdv_selected<<1)|(value&1))&3;
  if(selected!=mdv_selected){md_io_error=selected?cache_flush():format_finish();if(!md_io_error)md_io_error=cache_flush();mdv_selected=selected;md_tracks=md_ready=md_gap=md_silent=0;md_anchor=guest_cycles;md_full_until=0;}
 }
 if((old^value)&4){md_tracks=0;md_full_until=0;}
 mdv_control=value;
}
static void mdv_write(unsigned value){
 mdv_advance();int u=md_unit();if(u<0||!(mdv_control&4)||!(md_tx&16)||md_io_error||(int32_t)(guest_cycles-md_full_until)<0)return;
 if((md_io_error=cache_load(u,drives[u].offset)))return;
 if(format_unit==255&&burst_bytes==12&&value==255){
  uint8_t preamble[12];api->copy(preamble,sector+burst_start%686,12);
  format_unit=u;format_verified=format_verifying=0;format_offset=0;
  drives[u].offset=12;if((md_io_error=cache_load(u,0)))return;
  api->copy(sector,preamble,12);cache_dirty=1;
 }
 unsigned off=drives[u].offset%686;
 sector[off]=(format_unit==(unsigned)u&&!format_verified&&drives[u].offset-off==drives[u].size-1372&&off>=308)?0:value;
 cache_dirty=1;burst_bytes++;
 if(++drives[u].offset>=drives[u].size)drives[u].offset=0;
 md_ready=0;md_tracks=0;md_full_until=guest_cycles+300;md_anchor=md_full_until;
}
static void mdv_hw_reset(void){md_activity=0;md_anchor=md_latched=md_full_until=0;md_ready=md_tracks=md_gap=md_silent=0;md_tx=16;mdv_control=6;format_unit=255;format_verified=format_verifying=0;}
static int media_eject(unsigned unit){
 if(unit>2)return ACX_INVALID;
 if((mdv_control&4)&&(mdv_selected&(unit==2?3u:1u<<unit)))return ACX_BUSY;
 int r=cache_flush();if(r)return r;
 if(unit<2){drives[unit].size=0;drives[unit].path[0]=0;}else{drives[0].size=drives[1].size=0;drives[0].path[0]=drives[1].path[0]=0;}
 if(media_file){r=media_api->close(0,media_file);media_file=0;opened_unit=255;}
 cache_unit=255;md_ready=md_tracks=0;md_io_error=0;
 if(!drives[0].size&&!drives[1].size&&media_lease){int q=media_api->release(0,media_lease);media_lease=0;if(!r)r=q;}
 return r;
}
static int media_same_path(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return !*a&&!*b;}
static int suffix_mdv(const char *s){unsigned n=0;while(s[n])n++;return n>=4&&s[n-4]=='.'&&(s[n-3]|32)=='m'&&(s[n-2]|32)=='d'&&(s[n-1]|32)=='v';}
static void media_command(ac_call *c,unsigned op){
 const uint8_t *p=c->input;int r=0;
 if(op==22){
  r=media_claim();acx_storage_entry info={.size=sizeof info};uint32_t cursor=le16(p+2);
  if(!r)r=media_api->list(0,media_lease,media_folder,&cursor,&info);
  if(!r){unsigned n=0;while(media_folder[n])n++;unsigned k=0;while(info.name[k])k++;
   if(n+k+2>sizeof(media_choice))r=ACX_RANGE;
   else{api->copy(media_choice,media_folder,n);media_choice[n++]='/';api->copy(media_choice+n,info.name,k+1);}
  }
  response(c,0,op,0);put32(c->frame+64,(uint32_t)r);put32(c->frame+68,cursor);
  if(!r){put32(c->frame+72,info.flags);put32(c->frame+76,info.bytes);api->copy(c->frame+80,info.name,96);}return;
 }
 if(op==23){
  unsigned u=p[2];if(u>1)r=ACX_INVALID;
  else if((mdv_control&4)&&(mdv_selected&(1u<<u)))r=ACX_BUSY;
  else if(drives[1-u].size&&media_same_path(drives[1-u].path,media_choice))r=ACX_CONFLICT;
  else if(!suffix_mdv(media_choice))r=ACX_UNSUPPORTED;
  else{r=media_claim();acx_storage_entry info={.size=sizeof info};if(!r)r=media_api->stat(0,media_lease,media_choice,&info);
   if(!r&&(!info.bytes||info.bytes%686||info.bytes>2097152))r=ACX_INVALID;
   if(!r)r=cache_flush();
   if(!r&&media_file){r=media_api->close(0,media_file);media_file=0;opened_unit=255;}
   if(!r){r=media_api->open(0,media_lease,media_choice,3,&media_file);if(!r){api->copy(drives[u].path,media_choice,96);drives[u].size=info.bytes;drives[u].offset=0;opened_unit=u;cache_unit=255;md_io_error=0;md_ready=md_tracks=md_gap=0;md_anchor=guest_cycles;}}
  }
 }else if(op==24)r=media_eject(p[2]);
 else if(op==26){r=cache_flush();if(!r)md_io_error=0;}
 else if(op==27){unsigned n=0;while(n<60&&p[2+n])n++;if(!n||n==60)r=ACX_INVALID;else{api->copy(media_folder,p+2,n);media_folder[n]=0;media_choice[0]=0;}}
 media_result=r;response(c,0,op,0);put32(c->frame+64,(uint32_t)r);put32(c->frame+68,(uint32_t)md_io_error);
 c->frame[72]=!!drives[0].size;c->frame[73]=!!drives[1].size;c->frame[74]=!!media_lease;c->frame[75]=mdv_selected;put32(c->frame+76,drives[0].offset);
 if(op==25){put32(c->frame+272,md_reads);put32(c->frame+340,md_empty);api->copy(c->frame+80,drives[0].path,96);api->copy(c->frame+176,drives[1].path,96);}
}
