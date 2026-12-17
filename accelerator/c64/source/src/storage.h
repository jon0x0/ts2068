#pragma once
#include "accelerator_io.h"
/* The module owns exactly one lease and opens at most one file at a time. */
static const acx_storage_v1 *store;
static acx_handle lease;
static int io_error;
static uint8_t io_buf[512];
static char mounted[96], selected[96];
static uint32_t browse_cursor;
static int service_valid(const acx_table *t, uint32_t bytes, size_t need) {
    return t && bytes>=need && t->size>=need && t->version==ACX_VERSION;
}
static int storage_bind(const ac_services *s) {
    const acx_services *x=acx_services_available(s); uint32_t n=0;
    store=x?x->query(ACX_STORAGE,1,&n):0;
    if (!service_valid((const acx_table*)store,n,sizeof(*store))) {store=0;return ACX_UNSUPPORTED;}
    acx_storage_limits limits={.size=sizeof(limits)};
    int r=store->limits(store->base.context,&limits);
    if(r || limits.max_transfer<512 || limits.max_path<96 || !limits.max_open)return ACX_UNSUPPORTED;
    return store->claim(store->base.context,ACX_STORAGE_READ|ACX_STORAGE_WRITE,&lease);
}
static int open_file(const char *name,unsigned flags,acx_handle *file) {
    return store && lease ? store->open(store->base.context,lease,name,flags,file):ACX_UNSUPPORTED;
}
static int read_exact(acx_handle file,uint32_t offset,void *dst,unsigned bytes) {
    uint8_t *p=dst;
    while(bytes){unsigned n=bytes>512?512:bytes;uint32_t done=0;
        int r=store->read(store->base.context,file,offset,p,n,&done);
        if(r || done!=n)return r?r:ACX_IO_ERROR;
        offset+=n;p+=n;bytes-=n;
    }return ACX_OK;
}
static int close_file(acx_handle file,int result) {
    int r=store->close(store->base.context,file);return result?result:r;
}
static int rom_file(const char *name,uint8_t *dst,unsigned bytes) {
    acx_storage_entry stat={.size=sizeof(stat)};acx_handle file;
    int r=store->stat(store->base.context,lease,name,&stat);
    if(r)return r;if(stat.bytes!=bytes || stat.flags&ACX_STORAGE_DIRECTORY)return ACX_RANGE;
    r=open_file(name,ACX_STORAGE_READ,&file);if(r)return r;
    return close_file(file,read_exact(file,0,dst,bytes));
}
static unsigned upper(unsigned c){return c>='a'&&c<='z'?c-32:c;}
static int extension(const char *s,const char *ext) {
    size_t n=strlen(s);if(n<4)return 0;s+=n-4;
    for(unsigned i=0;i<4;i++)if(upper(s[i])!=(unsigned)ext[i])return 0;return 1;
}
static int make_path(char *dst,const uint8_t *name,unsigned len) {
    if(!len || len>80)return ACX_RANGE;
    memcpy(dst,"/C64/",5);
    for(unsigned i=0;i<len;i++){
        unsigned c=name[i];
        if(c<32 || c>126 || c==':' || c=='/' || c=='\\' || c=='*' || c=='?')return ACX_INVALID;
        dst[5+i]=(char)c;
    }
    dst[5+len]=0;
    if((len==1&&name[0]=='.')||(len==2&&name[0]=='.'&&name[1]=='.'))return ACX_INVALID;
    return ACX_OK;
}
static int browse_next(void) {
    acx_storage_entry e={.size=sizeof(e)};
    for(unsigned pass=0;pass<2;pass++) {
        int r;
        while((r=store->list(store->base.context,lease,"/C64",&browse_cursor,&e))==ACX_OK){
            if(!(e.flags&ACX_STORAGE_DIRECTORY)&&(extension(e.name,".PRG")||extension(e.name,".D64")||extension(e.name,".CRT")||extension(e.name,".BIN"))){
                r=make_path(selected,(uint8_t*)e.name,strlen(e.name));if(!r)return 0;
            }
        }
        if(r!=ACX_END)return r;browse_cursor=0;
    }selected[0]=0;return ACX_END;
}

/* Streaming 35/40-track D64 reader. No disk image allocation and no drive CPU. */
static unsigned sectors(unsigned t){return t<1||t>40?0:t<=17?21:t<=24?19:t<=30?18:17;}
static int sector_offset(unsigned t,unsigned s,uint32_t *offset) {
    if(s>=sectors(t) || !sectors(t))return ACX_RANGE;
    unsigned n=s;for(unsigned i=1;i<t;i++)n+=sectors(i);*offset=n*256;return 0;
}
static int sector_read(acx_handle file,unsigned t,unsigned s,uint8_t *dst){
    uint32_t offset;int r=sector_offset(t,s,&offset);return r?r:read_exact(file,offset,dst,256);
}
static uint8_t seen_sector[100];
static int visit_sector(unsigned t,unsigned s){
    uint32_t offset;int r=sector_offset(t,s,&offset);if(r)return r;
    unsigned n=offset/256;if(seen_sector[n/8]&(1u<<(n&7)))return ACX_INVALID;
    seen_sector[n/8]|=1u<<(n&7);return 0;
}
static int disk_find(acx_handle f,const uint8_t *name,unsigned len,unsigned *track,unsigned *sector) {
    unsigned t=18,s=1;uint8_t directory_seen[100]={0};
    for(unsigned count=0;t && count<144;count++){
        uint32_t offset;int r=sector_offset(t,s,&offset);if(r)return r;
        unsigned n=offset/256;if(directory_seen[n/8]&(1u<<(n&7)))return ACX_INVALID;
        directory_seen[n/8]|=1u<<(n&7);
        r=sector_read(f,t,s,io_buf);if(r)return r;
        t=io_buf[0];s=io_buf[1];
        for(unsigned i=0;i<8;i++){
            uint8_t *e=io_buf+i*32;
            if((e[2]&0x87)!=0x82)continue;
            int match=1;unsigned j=0;
            for(;j<16 && j<len && name[j]!='*';j++){
                if(name[j]!='?' && upper(name[j])!=upper(e[5+j])){match=0;break;}
            }
            if(match && (j<len && name[j]=='*' || j==len && (j==16 || e[5+j]==0xa0))){
                *track=e[3];*sector=e[4];return 0;
            }
        }
    }return ACX_IO_ERROR;
}
