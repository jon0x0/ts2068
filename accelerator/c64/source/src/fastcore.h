#pragma once
#include <stdint.h>
#include "kbd.h"
#define C64_FREQUENCY 985248
#define C64_KEY_SPACE 0x20
#define C64_KEY_CSRLEFT 0x08
#define C64_KEY_CSRRIGHT 0x09
#define C64_KEY_CSRDOWN 0x0a
#define C64_KEY_CSRUP 0x0b
#define C64_KEY_DEL 0x01
#define C64_KEY_INST 0x10
#define C64_KEY_HOME 0x0c
#define C64_KEY_CLR 0x02
#define C64_KEY_RETURN 0x0d
#define C64_KEY_CTRL 0x0e
#define C64_KEY_CBM 0x0f
#define C64_KEY_RESTORE 0xff
#define C64_KEY_STOP 0x03
#define C64_KEY_RUN 0x07
#define C64_KEY_LEFT 0x04
#define C64_KEY_F1 0xf1
#define C64_KEY_F2 0xf2
#define C64_KEY_F3 0xf3
#define C64_KEY_F4 0xf4
#define C64_KEY_F5 0xf5
#define C64_KEY_F6 0xf6
#define C64_KEY_F7 0xf7
#define C64_KEY_F8 0xf8
typedef struct {uint8_t A,X,Y,S,P;uint16_t PC;} fast_registers;
typedef struct {
 fast_registers cpu;
 kbd_t kbd;
 uint8_t ram[65536],color_ram[1024];
 uint8_t rom_char[4096],rom_basic[8192],rom_kernal[8192];
 uint8_t fb[32000];
 uint8_t dirty_rows[200];
 uint32_t dirty_blocks[200]; /* Twenty 16-pixel source blocks per row. */
} fast_machine;
#ifdef __cplusplus
extern "C" {
#endif
extern fast_machine machine;
void fast_init(void);
void fast_reset(void);
void fast_cart_attach(unsigned type,unsigned exrom,unsigned game);
void fast_cart_detach(void);
int c64_cart_fill(unsigned bank,unsigned side,unsigned offset,uint8_t *destination,unsigned bytes);
unsigned fast_run(unsigned ticks);
void fast_keyboard(void);
void fast_joystick(uint8_t port1,uint8_t port2);
void fast_nmi(void);
unsigned fast_border(void);
unsigned fast_multicolor(void);
void fast_sid_ay(uint8_t registers[14]);
void fast_get_registers(void);
void fast_set_registers(void);
int c64_host_trap(uint16_t pc); /* 1: complete via RTS, 2: execute redirected ROM code */
void c64_audio_sample(int16_t sample);
#ifdef __cplusplus
}
#endif
