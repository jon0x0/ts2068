/* Feasibility harness: real 68000 core, QL memory map, bounded ABI-2 calls.
 * No IPC, frame interrupt, storage or QDOS boot support yet. */
#include "ql_probe.h"
#include "m68k.h"

#define ROM_BYTES 49152u
#define RAM_BYTES 131072u
static uint8_t rom[ROM_BYTES], ram[RAM_BYTES];
static M68kCpu cpu;
static uint32_t loaded, total_steps, last_steps, last_us;
static uint8_t ready, display_control;
static const ac_services *api;

static uint8_t read8(M68kCpu *c, uint32_t a) {
    (void)c; a &= 0xfffffu;
    if (a < ROM_BYTES) return rom[a];
    if (a >= 0x20000u && a < 0x40000u) return ram[a-0x20000u];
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
    if (a >= 0x20000u && a < 0x40000u) ram[a-0x20000u]=v;
    else if (a == 0x18063u) display_control=v;
}
static void write16(M68kCpu *c, uint32_t a, uint16_t v) {
    write8(c,a,(uint8_t)(v>>8)); write8(c,a+1,(uint8_t)v);
}
static void write32(M68kCpu *c, uint32_t a, uint32_t v) {
    write16(c,a,(uint16_t)(v>>16)); write16(c,a+2,(uint16_t)v);
}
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
}
/* Decode a complete QL row. Mode 8 expands its 256 pixels to 512.
 * Flash uses a host-selected phase; no raster-time display effects yet. */
static void row(uint8_t *out, unsigned y, unsigned flash) {
    unsigned base=(display_control&128u)?32768u:0u;
    const uint8_t *s=ram+base+y*128u;
    unsigned flashing=0,background=0;
    for (unsigned x=0;x<512;x++) {
        unsigned a=s[(x/8u)*2u],b=s[(x/8u)*2u+1u],colour;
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
__attribute__((section(".text.entry")))
void entry(const ac_services *services, ac_call *c) {
    if (!services || !c || services->abi!=2 || c->abi!=2 ||
        services->size<sizeof(*services) || c->size<sizeof(*c) ||
        !services->fill || !services->copy || !c->frame || !c->palette ||
        c->frame_bytes<12288 || c->palette_bytes<64) return;
    api=services;
    if (c->event==AC_INIT) {
        api->fill(rom,0,sizeof(rom));api->fill(ram,0,sizeof(ram));
        m68k_init(&cpu,0,0);
        cpu.read8_cb=read8;cpu.read16_cb=read16;cpu.read32_cb=read32;
        cpu.write8_cb=write8;cpu.write16_cb=write16;cpu.write32_cb=write32;
        loaded=total_steps=last_steps=last_us=0;ready=display_control=0;
        api->fill(c->palette,0,64);
        /* Every ECM cell uses white ink and black paper. */
        for(unsigned i=0;i<4;i++) c->palette[i*16+7]=255;
        api->fill(c->frame,0,12288);response(c,QL_OK,QL_STATUS,0);return;
    }
    if (c->event!=AC_RUN) return;
    api->fill(c->frame,0,12288);
    if (!c->input || c->input_bytes<2) {response(c,QL_BAD_PACKET,0,0);return;}
    const uint8_t *p=c->input;
    unsigned op=p[1],status=QL_OK,n=0;
    last_steps=last_us=0;
    switch(op) {
    case QL_STATUS: break;
    case QL_ROM_BEGIN: loaded=ready=0; break;
    case QL_ROM_DATA:
        if(c->input_bytes<8) {status=QL_BAD_PACKET;break;}
        n=p[4];
        if(!n || n>56 || c->input_bytes<8+n) {status=QL_BAD_PACKET;break;}
        if(ready || le16(p+2)!=loaded || loaded+n>ROM_BYTES) {status=QL_BAD_RANGE;break;}
        api->copy(rom+loaded,p+8,n);loaded+=n;n=0;break;
    case QL_RESET:
        if(loaded!=ROM_BYTES) {status=QL_NOT_READY;break;}
        api->fill(ram,0,sizeof(ram));display_control=0;
        m68k_reset(&cpu);ready=1;total_steps=0;break;
    case QL_RUN: {
        if(!ready) {status=QL_NOT_READY;break;}
        if(c->input_bytes<4) {status=QL_BAD_PACKET;break;}
        unsigned limit=le16(p+2);
        if(!limit || limit>4096) {status=QL_BAD_RANGE;break;}
        uint32_t start=api->micros?api->micros():0;
        for(;last_steps<limit;last_steps++) {
            /* Reset the core's signed per-step cycle counter to avoid overflow. */
            cpu.cycles_remaining=0;cpu.target_cycles=0;
            m68k_step(&cpu);
            if(api->micros && (last_steps&15u)==15u &&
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
    default: status=QL_BAD_PACKET;
    }
    response(c,(uint8_t)status,(uint8_t)op,n);
}
