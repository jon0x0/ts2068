/* SPDX-License-Identifier: MIT
 * Bounded WAD reader for the generic emulator runtime's STORAGE v1 service.
 * No WAD-sized allocation; directory records are fetched on demand. */
#ifndef PICOCART_DOOM_WAD_H
#define PICOCART_DOOM_WAD_H
#include "accelerator_io.h"
enum { DW_BAD_WAD=-100, DW_NOT_FOUND=-101 };
typedef struct {
 const acx_storage_v1 *io;
 acx_handle lease,file;
 uint32_t bytes,count,directory,transfer;
} dw_wad;
typedef struct {uint32_t offset,bytes;char name[8];} dw_lump;
int dw_open(dw_wad *,const ac_services *,const char *path);
int dw_close(dw_wad *);
int dw_directory(dw_wad *,uint32_t index,dw_lump *);
/* DOOM resolves duplicate names from the last directory entry. */
int dw_find(dw_wad *,const char *name,dw_lump *);
int dw_read(dw_wad *,const dw_lump *,uint32_t offset,void *,uint32_t bytes);
#endif
