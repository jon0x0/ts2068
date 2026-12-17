#pragma once
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#define FRODO_RP2350 1
#define CAN_ACCESS_UNALIGNED
#define C64_SCREEN_FREQ 50
#define C64_SID_OFFLOAD 0
#define SID_CYCLE_EXACT 0
#ifndef __aligned
#define __aligned(n) __attribute__((aligned(n)))
#endif
extern "C" void c64_store_vic_row(unsigned,const uint8_t*);
extern "C" const uint8_t *c64_cart_vic(unsigned);
