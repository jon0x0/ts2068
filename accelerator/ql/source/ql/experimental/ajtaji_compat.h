#pragma once
#include <stdint.h>
#include <stddef.h>
#include "ajtaji_state.h"
typedef union {uint32_t l;} M68kRegister;
typedef struct M68kCpu M68kCpu;
struct M68kCpu {
 M68kRegister d_regs[8],a_regs[8];
 uint32_t pc;uint16_t sr,ir;
 int stopped,halted,cycles_remaining,target_cycles;
 uint8_t (*read8_cb)(M68kCpu*,uint32_t);
 uint16_t (*read16_cb)(M68kCpu*,uint32_t);
 uint32_t (*read32_cb)(M68kCpu*,uint32_t);
 void (*write8_cb)(M68kCpu*,uint32_t,uint8_t);
 void (*write16_cb)(M68kCpu*,uint32_t,uint16_t);
 void (*write32_cb)(M68kCpu*,uint32_t,uint32_t);
 AjState core;
};
void m68k_init(M68kCpu*,void*,unsigned);
void m68k_map_ql(M68kCpu*,uint8_t*,uint8_t*);
void m68k_reset(M68kCpu*);
void m68k_set_irq(M68kCpu*,int);
void m68k_step(M68kCpu*);
unsigned m68k_run_chunk(M68kCpu*,unsigned,unsigned);
/* Optional, append-only resident-service extension. Output spans are measured
 * in eight-pixel source words; the guest remains paused until final ACK. */
typedef struct {
 uint32_t size;
 uint8_t top,policy,control,page;
 uint16_t cursor,force;
 uint8_t *frame;
 uint32_t frame_bytes;
 uint8_t *pixels;
 void (*row)(uint8_t*,unsigned,unsigned);
} aj_video_request;
int m68k_video_spans(M68kCpu*,const aj_video_request*);
int m68k_video_ack(M68kCpu*,unsigned);
void m68k_video_mark(M68kCpu*,unsigned);

