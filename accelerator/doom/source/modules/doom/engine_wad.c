/* SPDX-License-Identifier: GPL-2.0-or-later
 * DOOM's portable WAD file class backed by the same STORAGE reader used by APC.
 * The host test supplies a STORAGE table; the native adapter supplies runtime
 * services. Never expose a mapped pointer to a filesystem-backed WAD. */
#include "w_file.h"
#include "wad.h"
extern const ac_services *doom_storage_services;
static dw_wad reader;
static wad_file_t file;
extern wad_file_class_t stdc_wad_file;
static wad_file_t *open_wad(char *path){
 if(dw_open(&reader,doom_storage_services,path)!=ACX_OK)return 0;
 file.file_class=&stdc_wad_file;file.mapped=0;file.length=reader.bytes;
 return &file;
}
static void close_wad(wad_file_t *f){(void)f;dw_close(&reader);}
static size_t read_wad(wad_file_t *f,unsigned offset,void *out,size_t bytes){
 (void)f;
 if(bytes>UINT32_MAX)return 0;
 dw_lump whole={.offset=0,.bytes=reader.bytes};
 return dw_read(&reader,&whole,offset,out,(uint32_t)bytes)==ACX_OK?bytes:0;
}
wad_file_class_t stdc_wad_file={open_wad,close_wad,read_wad};
