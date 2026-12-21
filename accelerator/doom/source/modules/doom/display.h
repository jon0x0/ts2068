/* SPDX-License-Identifier: MIT */
#ifndef PICOCART_DOOM_DISPLAY_H
#define PICOCART_DOOM_DISPLAY_H
#include <stdint.h>
enum { DD_ECM=0, DD_ECM_ULA=1, DD_MODE9=2 };
typedef struct {
 uint16_t distance[256][64];
 uint8_t palette[64],direct[256],nearest[256],halves[256][8];
 unsigned mode;
} dd_display;
/* RGB8 DOOM PLAYPAL (including damage/bonus palette changes). */
int dd_palette(dd_display *,const uint8_t rgb[768],unsigned mode);
/* Source is a stable indexed framebuffer; scales the whole image to 256x192.
 * Output is DF1 bitmap followed by DF2 per-scanline attributes, 6144 bytes each.
 * Uses an exact two-colour cell fit against the selected display palette. */
int dd_ecm(const dd_display *,const uint8_t *source,unsigned width,unsigned height,
           unsigned stride,uint8_t output[12288]);
/* Evaluate cached endpoint pairs in both orientations of each legal bank. */
int dd_ecm_fast(const dd_display *,const uint8_t *,unsigned,unsigned,unsigned,uint8_t *);
/* Ordered halftone for the standard eight-colour ECM bank. */
int dd_ecm_contrast(const uint8_t *source,uint8_t output[12288],unsigned strength);
int dd_ecm_dither(const uint8_t *source,uint8_t output[12288]);
/* One 512-byte GGGRRRBB scanline, for bounded Mode 9 packet generation. */
int dd_mode9_row(const dd_display *,const uint8_t *source,unsigned width,
                unsigned height,unsigned stride,unsigned y,uint8_t output[512]);
void dd_mode9_cache(const uint8_t *pixels,uint8_t cache[6]);
unsigned dd_mode9_code(const uint8_t *,unsigned part,const uint8_t cache[6],uint8_t output[16384]);
int dd_palette_block64(dd_display *,const uint8_t rgb[768]);
int dd_ecm_block64(const dd_display *,const uint8_t *,uint8_t attributes[6144]);
int dd_ecm_block128(const dd_display *,const uint8_t *,uint8_t output[12288]);
unsigned dd_mode9_code_small(const uint8_t *,unsigned,const uint8_t cache[6],uint8_t output[16384]);
#endif
