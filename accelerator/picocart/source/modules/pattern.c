#include "module_abi.h"
/* A genuinely uploaded renderer: no call to the resident terrain routine. */
void entry(const mb_services *api,mb_call *call){
 (void)api;unsigned phase=call->scratch[0]++;
 for(unsigned y=0;y<192;y++)for(unsigned x=0;x<32;x++){
  unsigned offset=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)|x;
  unsigned band=(x+(y>>3)+(phase>>2));
  call->frame[offset]=(unsigned char)(0x81u>>((phase+y)&3));
  call->frame[6144+offset]=(unsigned char)(((band>>3)&3)<<6|((band+3)&7)<<3|(band&7));
 }
}
