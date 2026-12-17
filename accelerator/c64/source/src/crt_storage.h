/* Read-only CRT bank store. Parsing is transactional; missing flash banks
 * read erased (FF). The active image is never modified. */
static char crt_path[96];
static uint32_t crt_offsets[128],crt_staged[128],crt_reads,crt_bytes;
static unsigned be16(const uint8_t *p){return (unsigned)p[0]<<8|p[1];}
static uint32_t be32(const uint8_t *p){return (uint32_t)be16(p)<<16|be16(p+2);}
int c64_cart_fill(unsigned bank,unsigned side,unsigned start,uint8_t *destination,unsigned bytes){
 memset(destination,255,bytes);
 if(bank>=64||side>=2||start>8192||bytes>8192-start||!crt_path[0])return ACX_INVALID;
 uint32_t offset=crt_offsets[bank*2+side];if(offset==UINT32_MAX)return 0;
 acx_handle f;int r=open_file(crt_path,ACX_STORAGE_READ,&f);
 if(!r)r=close_file(f,read_exact(f,offset+start,destination,bytes));
 if(r){memset(destination,255,bytes);io_error=r;}
 else{crt_reads++;crt_bytes+=bytes;}
 return r;
}
static int crt_load(void){
 acx_storage_entry e={.size=sizeof(e)};acx_handle f;
 int r=store->stat(store->base.context,lease,selected,&e);if(r)return r;
 if(e.flags&ACX_STORAGE_DIRECTORY||e.bytes<80||e.bytes>2*1024*1024)return ACX_INVALID;
 r=open_file(selected,ACX_STORAGE_READ,&f);if(r)return r;
 unsigned type=255,x=1,g=1;uint32_t at=0;
 memset(crt_staged,255,sizeof(crt_staged));
 if(extension(selected,".BIN")){
  /* Raw dumps have no hardware ID. Recognize normal CBM80 autostart
   * cartridges or an Ultimax reset vector; never guess a bank mapper. */
  if(e.bytes!=8192&&e.bytes!=16384){r=ACX_UNSUPPORTED;goto finish;}
  r=read_exact(f,0,io_buf,9);if(r)goto finish;
  type=0;
  if(!memcmp(io_buf+4,"\xc3\xc2\xcd\x38\x30",5)){
   x=0;g=e.bytes==8192;crt_staged[0]=0;
   if(!g)crt_staged[1]=8192;
  }else{
   r=read_exact(f,e.bytes-4,io_buf,2);if(r)goto finish;
   if(io_buf[1]<0xe0){r=ACX_UNSUPPORTED;goto finish;}
   x=1;g=0;crt_staged[1]=e.bytes-8192;
   if(e.bytes==16384)crt_staged[0]=0;
  }
  goto finish;
 }
 r=read_exact(f,0,io_buf,64);if(r)goto finish;
 if(memcmp(io_buf,"C64 CARTRIDGE   ",16)||be16(io_buf+20)<0x100||be16(io_buf+20)>0x101){r=ACX_INVALID;goto finish;}
 type=be16(io_buf+22);x=io_buf[24];g=io_buf[25];at=be32(io_buf+16);
 if(type!=0&&type!=32){r=ACX_UNSUPPORTED;goto finish;}
 if(x>1||g>1||at<64||at>e.bytes-16||(type==0&&x&&g)){r=ACX_INVALID;goto finish;}
 while(at<e.bytes){
  if(e.bytes-at<16){r=ACX_INVALID;break;}
  r=read_exact(f,at,io_buf,16);if(r)break;
  uint32_t n=be32(io_buf+4);unsigned chip=be16(io_buf+8),bank=be16(io_buf+10),address=be16(io_buf+12),size=be16(io_buf+14);
  if(memcmp(io_buf,"CHIP",4)||n!=size+16u||n>e.bytes-at||bank>=64||(chip!=0&&chip!=2)||(type==0&&bank)){r=ACX_INVALID;break;}
  unsigned side=address==0x8000?0:1;
  if(address!=0x8000&&address!=0xa000&&address!=0xe000){r=ACX_UNSUPPORTED;break;}
  if(size!=8192&&!(type==0&&size==16384&&address==0x8000)){r=ACX_UNSUPPORTED;break;}
  unsigned slot=bank*2+side;
  if(crt_staged[slot]!=UINT32_MAX||(size==16384&&crt_staged[1]!=UINT32_MAX)){r=ACX_INVALID;break;}
  crt_staged[slot]=at+16;
  if(size==16384)crt_staged[1]=at+16+8192;
  at+=n;
 }
 if(!r&&((!x&&crt_staged[0]==UINT32_MAX)||(!g&&crt_staged[1]==UINT32_MAX)))r=ACX_INVALID;
finish:
 r=close_file(f,r);if(r)return r;
 memcpy(crt_offsets,crt_staged,sizeof(crt_offsets));strcpy(crt_path,selected);
 crt_reads=crt_bytes=0;fast_cart_attach(type,x,g);return 0;
}
