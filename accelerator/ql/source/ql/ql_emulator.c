/* QL boot target. ZX8302 IPC implementation derived from QLRun (MIT). */
#include "protocol.h"
#ifdef QL_AJTAJI
#include "experimental/ajtaji_compat.h"
#else
#include "m68k.h"
#endif

#define ROM_BYTES 49152u
#define RAM_BYTES 131072u
static uint8_t rom[ROM_BYTES], ram[RAM_BYTES];
static M68kCpu cpu;
static uint32_t loaded, total_steps, last_steps, last_us;
static uint8_t ready, display_control;
static const ac_services *api;
static uint8_t attributes7[1536];
#ifdef QL_MODULE_PUSH
/* Raster scratch is dead before the compiled display stream is created.
 * Share its storage with that stream rather than reserving both at once. */
static union {
 struct {uint8_t histogram[64][8],pixels[512],pair[64];} raster;
 uint8_t code[
#ifdef QL_STORAGE
 1152
#else
 4096
#endif
 ];
} display_work;
#define histogram7 display_work.raster.histogram
#define pixels7 display_work.raster.pixels
#define pair7 display_work.raster.pair
#define mp_code display_work.code
#else
static uint8_t histogram7[64][8],pixels7[512],pair7[64];
#endif
static uint8_t rgb9_valid,rgb9_control[2],rgb9_top[2],rgb9_policy[2];
#ifdef QL_PUSH_BUILD
static uint8_t push_attribute_valid,push_generation;
#endif
#ifdef QL_DIRTY_BUILD
static uint8_t previous_display[13824],previous_format,display_valid,display_generation;
static unsigned differs(const uint8_t *a,const uint8_t *b,unsigned n){while(n--)if(*a++!=*b++)return 1;return 0;}
static void display_changes(ac_call *c,unsigned format){
    unsigned force=!display_valid || previous_format!=format;
    if(!(++display_generation&63u))force=1;
    uint8_t attribute_changes[24];
    api->fill(c->palette,0,64);
    c->palette[0]='Q';c->palette[1]='D';c->palette[2]='0';c->palette[3]='1';
    for(unsigned cy=0;cy<24;cy++) attribute_changes[cy]=(uint8_t)(format==7 && (force ||
        differs(attributes7+cy*32,previous_display+12288+cy*32,32) ||
        differs(attributes7+768+cy*32,previous_display+12288+768+cy*32,32)));
    for(unsigned y=0;y<192;y++){
        unsigned at=((y&192u)<<5)|((y&7u)<<8)|((y&56u)<<2);
        if(force || attribute_changes[y/8] || differs(c->frame+at,previous_display+at,32) ||
           differs(c->frame+6144+at,previous_display+6144+at,32)){
            c->palette[4+y/8]|=(uint8_t)(1u<<(y&7));
            api->copy(previous_display+at,c->frame+at,32);
            api->copy(previous_display+6144+at,c->frame+6144+at,32);
        }
    }
    if(format==7)api->copy(previous_display+12288,attributes7,1536);
    previous_format=(uint8_t)format;display_valid=1;
}
#endif
#ifndef __arm__
#include <stdio.h>
void ql_debug(void) {
    printf("SR=%04x IR=%04x",cpu.sr,cpu.ir);
    for(unsigned i=0;i<8;i++) printf(" D%u=%08x A%u=%08x",i,cpu.d_regs[i].l,i,cpu.a_regs[i].l);
    puts("");
}
#endif

#ifdef QL_STORAGE
static uint8_t md_tx;
static void hw_tick(unsigned);
static void mdv_advance(void),mdv_control_write(unsigned),mdv_write(unsigned),mdv_hw_reset(void);
static unsigned mdv_status(void),mdv_track(unsigned);
#endif
#include "hardware.inc"
#include "qsound.inc"

static uint8_t read8(M68kCpu *c, uint32_t a) {
    (void)c; a &= 0xfffffu;
    if (a < ROM_BYTES) return rom[a
#ifdef QL_AJTAJI
        ^1u
#endif
        ];
    if (a >= 0x20000u && a < 0x40000u) return ram[(a-0x20000u)
#ifdef QL_AJTAJI
        ^1u
#endif
        ];
    if (a>=0x18000u && a<0x1c000u) return hw_read(a);
    if(a>=0xc0000u&&a<0xc4000u)return qs_read(a);
    return 0xff;
}
static uint16_t read16(M68kCpu *c, uint32_t a) {
    return (uint16_t)((read8(c,a)<<8)|read8(c,a+1));
}
static uint32_t read32(M68kCpu *c, uint32_t a) {
    return ((uint32_t)read16(c,a)<<16)|read16(c,a+2);
}
static void write8(M68kCpu *c, uint32_t a, uint8_t v) {
    (void)c; a &= 0xfffffu;
    if (a >= 0x20000u && a < 0x40000u) {
        unsigned offset=(a-0x20000u)
#ifdef QL_AJTAJI
        ^1u
#endif
        ;
#ifdef QL_TRACKED_SPANS
        if(a<0x30000u&&ram[offset]!=v)m68k_video_mark(&cpu,(a-0x20000u)>>1);
#endif
        ram[offset]=v;
    }
    else if (a == 0x18063u) display_control=v;
    else if(a>=0x18000u && a<0x1c000u) {
        hw_write(a,v);
#ifdef QL_AJTAJI_BATCH
        if(a==0x18021u)m68k_set_irq(&cpu,interrupts?2:0);
#endif
    }
    else if(a>=0xc0000u&&a<0xc4000u)qs_write(a,v);
}
static void write16(M68kCpu *c, uint32_t a, uint16_t v) {
    write8(c,a,(uint8_t)(v>>8)); write8(c,a+1,(uint8_t)v);
}
static void write32(M68kCpu *c, uint32_t a, uint32_t v) {
    write16(c,a,(uint16_t)(v>>16)); write16(c,a+2,(uint16_t)v);
}
#ifdef QL_TEST_HOOKS
void ql_test_poke8(uint32_t a,uint8_t v){write8(&cpu,a,v);}
uint8_t ql_test_peek8(uint32_t a){return read8(&cpu,a);}
M68kCpu *ql_test_cpu(void){return &cpu;}
#endif
static uint32_t le16(const uint8_t *p) { return p[0]|((uint32_t)p[1]<<8); }
static void put32(uint8_t *p, uint32_t v) {
    for (unsigned i=0;i<4;i++) p[i]=(uint8_t)(v>>(8*i));
}
static void response(ac_call *c, uint8_t status, uint8_t op, uint32_t bytes) {
    uint8_t *p=c->frame;
    p[0]='Q';p[1]='L';p[2]='P';p[3]='1';p[4]=status;p[5]=op;
    p[6]=ready;p[7]=display_control;
    put32(p+8,cpu.pc);put32(p+12,cpu.d_regs[0].l);
    put32(p+16,total_steps);put32(p+20,last_steps);put32(p+24,last_us);
    put32(p+28,loaded);put32(p+32,bytes);put32(p+36,sizeof(cpu));
    p[40]=cpu.stopped;p[41]=cpu.halted;put32(p+44,cpu.a_regs[7].l);
    put32(p+48,rtc_seconds);p[52]=interrupts;p[53]=key_count;p[54]=ipc_received;p[55]=ipc_wait;
    put32(p+56,ipc_commands);put32(p+60,key_reads);
}
/* Decode a complete QL row. Mode 8 expands its 256 pixels to 512.
 * Flash uses a host-selected phase; no raster-time display effects yet. */
static void row(uint8_t *out, unsigned y, unsigned flash) {
    unsigned base=(display_control&128u)?32768u:0u;
    const uint8_t *s=ram+base+y*128u;
    if(!(display_control&8u)){
        for(unsigned group=0;group<64;group++){
#ifdef QL_AJTAJI
            unsigned a=s[group*2+1],b=s[group*2];
#else
            unsigned a=s[group*2],b=s[group*2+1];
#endif
            /* Four pixels per word; memcpy permits byte-aligned destinations. */
            static const uint32_t spread[16]={0x0u,0x1000000u,0x10000u,0x1010000u,0x100u,0x1000100u,0x10100u,0x1010100u,0x1u,0x1000001u,0x10001u,0x1010001u,0x101u,0x1000101u,0x10101u,0x1010101u};
            for(unsigned half=0;half<2;half++){
                unsigned shift=half?0:4;
                uint32_t p1=spread[(a>>shift)&15],p2=spread[(b>>shift)&15];
                uint32_t packed=(p1<<2)|(p2<<1)|(p1&p2);
                __builtin_memcpy(out+group*8+half*4,&packed,4);
            }
        }
        return;
    }
    if(!flash){
        if(display_control&2u){api->fill(out,0,512);return;}
        for(unsigned group=0;group<64;group++){
#ifdef QL_AJTAJI
            unsigned a=s[group*2+1],b=s[group*2];
#else
            unsigned a=s[group*2],b=s[group*2+1];
#endif
            for(unsigned pixel=0;pixel<4;pixel++){
                unsigned shift=6-pixel*2,colour=(((a>>shift)&2u)<<1)|((b>>shift)&3u);
                out[group*8+pixel*2]=out[group*8+pixel*2+1]=(uint8_t)colour;
            }
        }
        return;
    }
    unsigned flashing=0,background=0;
    for (unsigned x=0;x<512;x++) {
        unsigned a=s[(x/8u)*2u
#ifdef QL_AJTAJI
        +1u
#endif
        ],b=s[(x/8u)*2u
#ifndef QL_AJTAJI
        +1u
#endif
        ],colour;
        if (display_control&8u) {
            unsigned shift=6u-(x%8u&6u),p1=(a>>shift)&3u,p2=(b>>shift)&3u;
            colour=((p1&2u)<<1)|p2;
            if (flash) {
                if (flashing) colour=background;
                if (!(x&1u) && (p1&1u)) {
                    if (!flashing) background=colour;
                    flashing^=1u;
                }
                /* Both expanded pixels must have the same colour. */
                if (x&1u) colour=out[x-1];
            }
        } else {
            unsigned shift=7u-x%8u,p1=(a>>shift)&1u,p2=(b>>shift)&1u;
            colour=(p1<<2)|(p2<<1)|(p1&p2);
        }
        out[x]=(display_control&2u)?0:(uint8_t)colour;
    }
}
/* Smart Fit removes only a shared solid background at the screen edges.
 * Prefer 32 rows per edge; never discard content to obtain a 192-row crop.
 * Decode pixels so mode 4/8 and the alternate screen use identical rules. */
static void resolve_view(unsigned *top,unsigned *policy){
 if(*policy!=3)return;
 *policy=2;
 row(pixels7,0,0);
 unsigned background=pixels7[0],upper=0,lower=0;
 for(unsigned edge=0;edge<2;edge++){
  unsigned count=0;
  for(unsigned y=0;y<64;y++){
   row(pixels7,edge?255-y:y,0);
   unsigned x=0;while(x<512 && pixels7[x]==background)x++;
   if(x!=512)break;
   count++;
  }
  if(edge)lower=count;else upper=count;
 }
 if(upper+lower<64)return;
 unsigned crop=32;
 if(crop>upper)crop=upper;
 if(crop+lower<64)crop=64-lower;
 *top=crop;*policy=0;
}
/* Policy 1 retains legacy floor sampling. Policy 2 samples output-pixel
 * centres: never merge cursor/text rows or combine their colour bits. */
static void display_row(uint8_t *out,unsigned y,unsigned top,unsigned policy){
 unsigned sy=!policy?top+y:policy==2?(y*4u+2u)/3u:y*4u/3u;
 row(out,sy,0);
}
/* Palette bytes 32..53 accompany existing display transfers; no audio RPC.
 * AY = IPC BEEP, QY = converted QSound regs at 36..49, envelope serial 50..53.
 * Byte 63 remains owned by the module display compiler. */
static void audio_publish(ac_call *c){
 if(qs_active){
  c->palette[32]='Q';c->palette[33]='Y';
  api->copy(c->palette+36,qs_regs,14);
  for(unsigned r=0;r<6;r+=2){unsigned p=qs_period(qs_regs[r]|(qs_regs[r+1]<<8),4095);c->palette[36+r]=(uint8_t)p;c->palette[37+r]=(uint8_t)(p>>8);}
  c->palette[42]=(uint8_t)qs_period(qs_regs[6],31);
  unsigned p=qs_period(qs_regs[11]|(qs_regs[12]<<8),65535);
  c->palette[47]=(uint8_t)p;c->palette[48]=(uint8_t)(p>>8);
  put32(c->palette+50,qs_envelope);return;
 }
 c->palette[32]='A';c->palette[33]='Y';c->palette[34]=sound_generation;c->palette[35]=sound_active()|(sound_on<<1);
 api->copy(c->palette+36,sound_data,8);
 put32(c->palette+44,(uint32_t)(guest_cycles-sound_started)/540u);
}
#ifdef QL_MODULE_PUSH
#include "module_display.inc"
#else
#define mp_output(c) audio_publish(c)
#endif
#ifdef QL_STORAGE
#include "media.inc"
#endif
#ifdef QL_TRACKED_SPANS
#include "spans_display.inc"
#else
#include "rgb9_delta.inc"
#endif
__attribute__((section(".text.entry")))
void entry(const ac_services *services, ac_call *c) {
    if (!services || !c || services->abi!=2 || c->abi!=2 ||
        services->size<sizeof(*services) || c->size<sizeof(*c) ||
        !services->fill || !services->copy || !c->frame || !c->palette ||
        c->frame_bytes<12288 || c->palette_bytes<64) return;
    api=services;
#ifdef QL_AJTAJI_RESIDENT
    extern int ajtaji_bind(const ac_services *);
    if(!ajtaji_bind(services)) {
        api->fill(c->frame,0,64);response(c,QL_NOT_READY,QL_STATUS,0);return;
    }
#endif
#ifdef QL_MODULE_PUSH
    if(!mp_bind(services)){response(c,QL_NOT_READY,QL_STATUS,0);return;}
#endif
    if (c->event==AC_INIT) {
#ifdef QL_STORAGE
        const acx_services *mx=acx_services_available(services);uint32_t mb=0;
        media_api=mx?mx->query(ACX_STORAGE,1,&mb):0;
        if(media_api&&(mb<sizeof(*media_api)||media_api->base.size<sizeof(*media_api)||media_api->base.version!=ACX_VERSION))media_api=0;
        media_lease=media_file=0;opened_unit=cache_unit=255;cache_dirty=0;drives[0].size=drives[1].size=0;md_io_error=0;
#endif
#ifdef QL_MODULE_PUSH
        mp_active=mp_valid=mp_refresh=0;
#endif
#ifdef QL_PUSH_BUILD
        push_attribute_valid=push_generation=0;
#endif
#ifdef QL_DIRTY_BUILD
        display_valid=display_generation=0;
#endif
        api->fill(rom,0,sizeof(rom));api->fill(ram,0,sizeof(ram));
        m68k_init(&cpu,0,0);
#ifdef QL_AJTAJI
        m68k_map_ql(&cpu,rom,ram);
#endif
        cpu.read8_cb=read8;cpu.read16_cb=read16;cpu.read32_cb=read32;
        cpu.write8_cb=write8;cpu.write16_cb=write16;cpu.write32_cb=write32;
        loaded=total_steps=last_steps=last_us=0;ready=display_control=0;qs_reset();rgb9_valid=0;
#ifdef QL_TRACKED_SPANS
        span_busy=0;
#endif
        api->fill(c->palette,0,64);
        /* Every ECM cell uses white ink and black paper. */
        for(unsigned i=0;i<4;i++) c->palette[i*16+7]=255;
        api->fill(c->frame,0,12288);response(c,QL_OK,QL_STATUS,0);return;
    }
    if (c->event!=AC_RUN) return;
    if (!c->input || c->input_bytes<2) {response(c,QL_BAD_PACKET,0,0);return;}
    const uint8_t *p=c->input;
    unsigned op=p[1],status=QL_OK,n=0;
#ifdef QL_TRACKED_SPANS
    if(span_busy&&op==QL_RUN){response(c,QL_BAD_PACKET,op,0);return;}
    if(op!=QL_RGB9_SPANS&&op!=QL_RGB9_SPAN_ACK&&op!=QL_RGB9&&op!=QL_RUN&&op!=QL_KEYS&&op!=QL_TIMING&&op!=QL_STATUS&&op!=QL_PEEK){m68k_video_spans(&cpu,0);span_busy=0;}
#else
    if(op!=QL_RGB9_DELTA && op!=QL_RGB9_TILES && op!=QL_RGB9 && op!=QL_RUN && op!=QL_KEYS && op!=QL_TIMING && op!=QL_STATUS)rgb9_valid=0;
#endif
#ifdef QL_STORAGE
    media_scratch=c->frame+4096;
#endif
#ifdef QL_STORAGE
    if(op>=22&&op<=27){mp_valid=0;media_command(c,op);return;}
#endif
#ifdef QL_MODULE_PUSH
    mp_requested=0;
    if(op==QL_MODULE_NEXT){mp_next(c);return;}
    if(op==QL_MODULE_COMMIT){mp_commit(c);return;}
    if(op==QL_MODULE_BEGIN){
        if(c->input_bytes<8||(p[4]!=QL_ECM&&p[4]!=QL_HIRES&&p[4]!=QL_PUSH7&&p[4]!=QL_PUSH_ATTRIBUTES)){mp_fail(c);return;}
        op=p[4];mp_shape=op;mp_saved_sp=(uint16_t)le16(p+6);mp_requested=1;
    }
#endif
#ifdef QL_PUSH_BUILD
    unsigned push_op=op;
    if(op==QL_PUSH7)op=QL_COLOUR7;
#endif
#ifdef QL_DIRTY_BUILD
    unsigned dirty_op=op;
    if(op==QL_DIRTY_ECM)op=QL_ECM;
    if(op==QL_DIRTY7)op=QL_COLOUR7;
#endif
    unsigned view_top=c->input_bytes>2?p[2]:0;
    unsigned view_policy=c->input_bytes>3?p[3]:0;
    if(ready && view_top<=64 && (op==QL_HIRES || op==QL_COLOUR7 || op==QL_ECM || op==QL_RGB9))
        resolve_view(&view_top,&view_policy);
    /* Control calls publish only their header/payload. Avoid clearing a whole
     * screen on each CPU timeslice or ROM/keyboard packet. */
    api->fill(c->frame,0,(op==QL_HIRES || op==QL_COLOUR7 || op==QL_ECM || op==QL_MONO || op==QL_RGB9)?12288:64);
    last_steps=last_us=0;
    switch(op) {
    case QL_STATUS: break;
    case QL_ROM_BEGIN: loaded=ready=0; break;
    case QL_ROM_DATA:
        if(c->input_bytes<8) {status=QL_BAD_PACKET;break;}
        n=p[4];
        if(!n || n>56 || c->input_bytes<8+n) {status=QL_BAD_PACKET;break;}
        if(ready || le16(p+2)!=loaded || loaded+n>ROM_BYTES) {status=QL_BAD_RANGE;break;}
#ifdef QL_AJTAJI
        for(unsigned i=0;i<n;i++)rom[(loaded+i)^1u]=p[8+i];
#else
        api->copy(rom+loaded,p+8,n);
#endif
        loaded+=n;n=0;break;
    case QL_RESET:
#ifdef QL_PUSH_BUILD
        push_attribute_valid=push_generation=0;
#endif
#ifdef QL_DIRTY_BUILD
        display_valid=0;
#endif
        if(loaded!=ROM_BYTES) {status=QL_NOT_READY;break;}
        api->fill(ram,0,sizeof(ram));display_control=0;qs_reset();
        hw_reset();m68k_reset(&cpu);ready=1;total_steps=0;break;
    case QL_RUN: {
        if(!ready) {status=QL_NOT_READY;break;}
        if(c->input_bytes<4) {status=QL_BAD_PACKET;break;}
        unsigned limit=le16(p+2);
        if(!limit || limit>4096) {status=QL_BAD_RANGE;break;}
        uint32_t start=api->micros?api->micros():0;
        for(;last_steps<limit;last_steps++) {
#ifdef QL_STORAGE
            if(md_io_error)break;
#endif
            /* Reset the core's signed per-step cycle counter to avoid overflow. */
            cpu.cycles_remaining=0;cpu.target_cycles=0;
            m68k_set_irq(&cpu,interrupts?2:0);
#ifdef QL_AJTAJI_BATCH
            /* Keep fine polling during microdrive transfers. Otherwise amortize
             * service calls over more instructions, bounded by the next IRQ. */
            unsigned budget=mdv_selected?128u:4096u;
            if(149760u-frame_cycles<budget)budget=149760u-frame_cycles;
            if(mdv_selected && !gap_active && 36000u-gap_cycles<budget)budget=36000u-gap_cycles;
            unsigned done=m68k_run_chunk(&cpu,limit-last_steps,budget);
            if(done)last_steps+=done-1;
#else
            m68k_step(&cpu);
#endif
            hw_tick((unsigned)(-cpu.cycles_remaining));
            if(api->micros &&
#ifndef QL_AJTAJI_BATCH
               (last_steps&15u)==15u &&
#endif
               (uint32_t)(api->micros()-start)>=2000u) {last_steps++;break;}
        }
        last_us=api->micros?(uint32_t)(api->micros()-start):0;
        total_steps+=last_steps;break;
    }
    case QL_MONO:
    case QL_COLOUR: {
        if(!ready) {status=QL_NOT_READY;break;}
        if(c->input_bytes<5) {status=QL_BAD_PACKET;break;}
        unsigned top=p[2],first=p[3],flash=p[4]&1u;
        if(top>64 || (op==QL_COLOUR && first>176)) {status=QL_BAD_RANGE;break;}
        uint8_t pixels[512];
        if(op==QL_MONO) {
            /* 512x192 -> 256x192; either pixel in a pair lights the result.
             * Header lives at 0; bitmap at 64. */
            for(unsigned y=0;y<192;y++) {
                row(pixels,top+y,flash);
                unsigned at=((y&192u)<<5)|((y&7u)<<8)|((y&56u)<<2);
                for(unsigned x=0;x<256;x++)
                    if(pixels[x*2]||pixels[x*2+1]) c->frame[64+at+x/8]|=(uint8_t)(128u>>(x&7));
            }
            /* Attributes are synthesized by the client: 6144 bytes of 7.
             * Sending a bitmap only avoids fitting header+ECM into 12288. */
            n=6144;
        } else {
            for(unsigned y=0;y<16;y++) {
                row(pixels,top+first+y,flash);
                for(unsigned x=0;x<512;x++) {
                    unsigned v=pixels[x];
                    c->frame[64+y*512+x]=(uint8_t)(((v&4)?224:0)|((v&2)?28:0)|((v&1)?3:0));
                }
            }
            n=8192;
        }
        break;
    }
    case QL_PEEK:
        if(c->input_bytes<7) {status=QL_BAD_PACKET;break;}
        n=p[6];if(!n || n>64) {status=QL_BAD_RANGE;n=0;break;}
        for(unsigned i=0;i<n;i++) c->frame[64+i]=read8(&cpu,
            ((uint32_t)p[2]|((uint32_t)p[3]<<8)|((uint32_t)p[4]<<16))+i);
        break;
    case QL_KEYS:
        if(c->input_bytes<11) {status=QL_BAD_PACKET;break;}
        keys_update(p+2,p[10]);break;
    case QL_TIMING:
        put32(c->frame+64,guest_cycles);put32(c->frame+68,rtc_seconds);
        put32(c->frame+72,rtc_cycles);n=12;break;
    case QL_ATTRIBUTES7:
        api->copy(c->frame+64,attributes7,sizeof(attributes7));n=sizeof(attributes7);break;
#ifdef QL_PUSH_BUILD
    case QL_PUSH_ATTRIBUTES:
        api->copy(c->frame,attributes7,sizeof(attributes7));mp_output(c);return;
#endif
#ifdef QL_TRACKED_SPANS
    case QL_RGB9_SPANS:
        if(!ready||c->input_bytes<8||p[2]>64||p[3]>3||le16(p+4)>12288||p[6]>1||span_output(c,p)){status=QL_BAD_PACKET;break;}
        return;
    case QL_RGB9_SPAN_ACK:
        if(c->input_bytes<3||m68k_video_ack(&cpu,p[2])){status=QL_BAD_PACKET;break;}
        span_busy=0;break;
#else
    case QL_RGB9_DELTA:
        if(!ready || c->input_bytes<7 || p[2]>64 || p[3]>3 || p[4]>192 || p[5]>1){status=QL_BAD_PACKET;break;}
        rgb9_delta(c,p,0);return;
    case QL_RGB9_TILES:
        if(!ready || c->input_bytes<8 || p[2]>64 || p[3]>3 || le16(p+4)>768 || p[6]>1){status=QL_BAD_PACKET;break;}
        rgb9_delta(c,p,1);return;
#endif
    case QL_RGB9: {
        audio_publish(c);
        if(!ready || c->input_bytes<6 || p[2]>64 || p[3]>3 || !p[5] || p[5]>24 || (unsigned)p[4]+p[5]>192){status=QL_BAD_PACKET;break;}
        for(unsigned y=0;y<p[5];y++){
            display_row(pixels7,p[4]+y,view_top,view_policy);
            for(unsigned x=0;x<512;x++){
                unsigned v=pixels7[x];
                c->frame[y*512+x]=(uint8_t)(((v&4)?224:0)|((v&2)?28:0)|((v&1)?3:0));
            }
        }
        return;
    }
    case QL_ECM: {
        if(!ready || c->input_bytes<4 || p[2]>64) {status=QL_BAD_PACKET;break;}
        for(unsigned y=0;y<192;y++) {
            display_row(pixels7,y,view_top,view_policy);
            api->fill(histogram7,0,32*8);
            for(unsigned x=0;x<256;x++) {
                unsigned a=pixels7[x*2],b=pixels7[x*2+1];
                unsigned v=(a==7 || b==7)?7:a;
                pixels7[x]=(uint8_t)v;histogram7[x/8][v]++;
            }
            unsigned at=((y&192u)<<5)|((y&7u)<<8)|((y&56u)<<2);
            for(unsigned cx=0;cx<32;cx++) {
                unsigned paper=0,ink;
                for(unsigned v=1;v<8;v++) if(histogram7[cx][v]>histogram7[cx][paper]) paper=v;
                ink=paper?0:7;
                for(unsigned v=0;v<8;v++) if(v!=paper && histogram7[cx][v]>histogram7[cx][ink]) ink=v;
                if(paper!=7 && histogram7[cx][7]) ink=7;
                c->frame[6144+at+cx]=(uint8_t)(64|(paper<<3)|ink);
                for(unsigned bit=0;bit<8;bit++) {
                    unsigned v=pixels7[cx*8+bit],a=v^paper,b=v^ink;
                    unsigned da=(a&1)+((a>>1)&1)+((a>>2)&1),db=(b&1)+((b>>1)&1)+((b>>2)&1);
                    if(db<da) c->frame[at+cx]|=(uint8_t)(128u>>bit);
                }
            }
        }
#ifdef QL_DIRTY_BUILD
        if(dirty_op==QL_DIRTY_ECM)display_changes(c,2);
#endif
        mp_output(c);
        return;
    }
    case QL_COLOUR7: {
        /* One lookup per cell replaces colour-distance arithmetic per pixel. */
        static const uint8_t ink_mask[8][8]={
            {0,170,204,136,240,160,192,232},
            {85,0,68,204,80,240,212,192},
            {51,34,0,170,48,178,240,160},
            {17,51,85,0,113,48,80,240},
            {15,10,12,142,0,170,204,136},
            {5,15,77,12,85,0,68,204},
            {3,43,15,10,51,34,0,170},
            {23,3,5,15,17,51,85,0}
        };
        if(!ready || c->input_bytes<4 || p[2]>64) {status=QL_BAD_PACKET;break;}
#ifdef QL_PUSH_BUILD
        unsigned force_attributes=!push_attribute_valid;
        if(!(++push_generation&63u))force_attributes=1;
        if(push_op==QL_PUSH7){api->fill(c->palette,0,64);c->palette[0]='Q';c->palette[1]='P';c->palette[2]='0';c->palette[3]='1';}
#endif
        for(unsigned cy=0;cy<24;cy++) {
            api->fill(histogram7,0,sizeof(histogram7));
            for(unsigned dy=0;dy<8;dy++) {
                unsigned y=cy*8+dy;
                display_row(pixels7,y,view_top,view_policy);
                for(unsigned x=0;x<512;x++) histogram7[x/8][pixels7[x]]++;
            }
            for(unsigned cx=0;cx<64;cx++) {
                unsigned paper=0,ink;
                for(unsigned v=1;v<8;v++) if(histogram7[cx][v]>histogram7[cx][paper]) paper=v;
                ink=paper?0:7;
                for(unsigned v=0;v<8;v++) if(v!=paper && histogram7[cx][v]>histogram7[cx][ink]) ink=v;
                /* Preserve white text even in cells crossing a window edge. */
                if(paper!=7 && histogram7[cx][7]) ink=7;
                pair7[cx]=ink_mask[paper][ink];
                unsigned ai=(cx&1)*768+cy*32+cx/2;
                uint8_t av=(uint8_t)(64|(paper<<3)|ink);
#ifdef QL_PUSH_BUILD
                if(push_op==QL_PUSH7 && (force_attributes || attributes7[ai]!=av))c->palette[28+cy/8]|=(uint8_t)(1u<<(cy&7));
#endif
                attributes7[ai]=av;
            }
            for(unsigned dy=0;dy<8;dy++) {
                unsigned y=cy*8+dy;
                display_row(pixels7,y,view_top,view_policy);
                unsigned at=((y&192u)<<5)|((y&7u)<<8)|((y&56u)<<2);
                for(unsigned cx=0;cx<64;cx++) {
                    unsigned bits=0,mask=pair7[cx];
                    const uint8_t *cell=pixels7+cx*8;
                    for(unsigned bit=0;bit<8;bit++)bits=(bits<<1)|((mask>>cell[bit])&1u);
                    c->frame[at+(cx&1)*6144+cx/2]=(uint8_t)bits;
                }
            }
        }
#ifdef QL_DIRTY_BUILD
        if(dirty_op==QL_DIRTY7)display_changes(c,7);
#endif
#ifdef QL_PUSH_BUILD
        if(push_op==QL_PUSH7)push_attribute_valid=1;
#endif
        mp_output(c);
        return;
    }
    case QL_HIRES: {
        if(!ready || c->input_bytes<3 || p[2]>64) {status=QL_BAD_PACKET;break;}
        uint8_t pixels[512];
        /* Solid monochrome avoids stippling away thin text on QL coloured paper. */
        for(unsigned y=0;y<192;y++) {
            display_row(pixels,y,view_top,view_policy);
            unsigned at=((y&192u)<<5)|((y&7u)<<8)|((y&56u)<<2);
            for(unsigned x=0;x<512;x++)
                if(pixels[x])
                    c->frame[at+((x>>3)&1)*6144+(x>>4)]|=(uint8_t)(128u>>(x&7));
        }
        mp_output(c);
        return;
    }
    default: status=QL_BAD_PACKET;
    }
    response(c,(uint8_t)status,(uint8_t)op,n);
}
