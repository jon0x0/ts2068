/* SPDX-License-Identifier: MIT */
#include "wad.h"
#include <string.h>
#include <stddef.h>
static uint32_t le32(const uint8_t *p){return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static int exact(dw_wad *w,uint32_t at,void *out,uint32_t n){
 uint8_t *p=out;
 if(at>w->bytes||n>w->bytes-at)return DW_BAD_WAD;
 while(n){
  uint32_t take=n<w->transfer?n:w->transfer,done=0;
  int r=w->io->read(w->io->base.context,w->file,at,p,take,&done);
  if(r!=ACX_OK)return r;
  if(!done||done>take)return ACX_IO_ERROR;
  at+=done;p+=done;n-=done;
 }
 return ACX_OK;
}
int dw_close(dw_wad *w){
 int first=ACX_OK,r;
 if(w->io&&w->file){first=w->io->close(w->io->base.context,w->file);w->file=0;}
 if(w->io&&w->lease){r=w->io->release(w->io->base.context,w->lease);if(first==ACX_OK)first=r;w->lease=0;}
 return first;
}
int dw_open(dw_wad *w,const ac_services *services,const char *path){
 /* Fresh or closed reader required: never discard an existing lease. */
 if(w->lease||w->file)return ACX_BUSY;
 memset(w,0,sizeof(*w));
 const acx_services *s=acx_services_available(services);
 uint32_t size=0;
 if(!s||!s->query)return ACX_UNSUPPORTED;
 w->io=s->query(ACX_STORAGE,1,&size);
 if(!w->io||size<sizeof(*w->io)||w->io->base.size<sizeof(*w->io)||
    (w->io->base.version>>16)!=1||!w->io->limits||!w->io->claim||
    !w->io->release||!w->io->stat||!w->io->open||!w->io->read||!w->io->close)return ACX_UNSUPPORTED;
 acx_storage_limits limits={0};limits.size=sizeof(limits);
 int r=w->io->limits(w->io->base.context,&limits);
 if(r!=ACX_OK)return r;
 if(!limits.max_transfer||!limits.max_path||!limits.max_open)return ACX_UNSUPPORTED;
 if(!path)return ACX_INVALID;
 uint32_t length=0;while(length<limits.max_path&&path[length])length++;
 if(length==limits.max_path)return ACX_RANGE;
 w->transfer=limits.max_transfer;
 r=w->io->claim(w->io->base.context,ACX_STORAGE_READ,&w->lease);
 if(r!=ACX_OK)return r;
 acx_storage_entry e={0};e.size=sizeof(e);
 r=w->io->stat(w->io->base.context,w->lease,path,&e);
 if(r!=ACX_OK)goto fail;
 if(e.flags&ACX_STORAGE_DIRECTORY){r=ACX_INVALID;goto fail;}
 w->bytes=e.bytes;
 r=w->io->open(w->io->base.context,w->lease,path,ACX_STORAGE_READ,&w->file);
 if(r!=ACX_OK)goto fail;
 uint8_t h[12];r=exact(w,0,h,sizeof(h));if(r!=ACX_OK)goto fail;
 if(memcmp(h,"IWAD",4)&&memcmp(h,"PWAD",4)){r=DW_BAD_WAD;goto fail;}
 w->count=le32(h+4);w->directory=le32(h+8);
 if(w->directory>w->bytes||w->count>(w->bytes-w->directory)/16){r=DW_BAD_WAD;goto fail;}
 return ACX_OK;
fail:
 dw_close(w);return r;
}
int dw_directory(dw_wad *w,uint32_t index,dw_lump *l){
 if(!w->file||!l)return ACX_INVALID;
 if(index>=w->count)return ACX_RANGE;
 uint8_t p[16];int r=exact(w,w->directory+16*index,p,sizeof(p));
 if(r!=ACX_OK)return r;
 l->offset=le32(p);l->bytes=le32(p+4);memcpy(l->name,p+8,8);
 /* Zero-length markers may carry meaningless offsets. */
 if(l->bytes&&(l->offset>w->bytes||l->bytes>w->bytes-l->offset))return DW_BAD_WAD;
 return ACX_OK;
}
static unsigned upper(unsigned c){return c>='a'&&c<='z'?c-'a'+'A':c;}
int dw_find(dw_wad *w,const char *name,dw_lump *l){
 if(!name||!l||!w->file)return ACX_INVALID;
 unsigned n=0;while(n<9&&name[n])n++;
 if(!n||n>8)return ACX_INVALID;
 for(uint32_t i=w->count;i;i--){
  dw_lump candidate;int r=dw_directory(w,i-1,&candidate);if(r!=ACX_OK)return r;
  unsigned k=0;for(;k<8;k++)if(upper((unsigned char)candidate.name[k])!=(k<n?upper((unsigned char)name[k]):0))break;
  if(k==8){*l=candidate;return ACX_OK;}
 }
 return DW_NOT_FOUND;
}
int dw_read(dw_wad *w,const dw_lump *l,uint32_t offset,void *out,uint32_t n){
 if(!w->file||!l||(!out&&n))return ACX_INVALID;
 if(offset>l->bytes||n>l->bytes-offset)return ACX_RANGE;
 if(!n)return ACX_OK;
 if(l->offset>w->bytes||l->bytes>w->bytes-l->offset)return DW_BAD_WAD;
 return exact(w,l->offset+offset,out,n);
}
