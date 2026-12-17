#pragma once
#include <stdint.h>
#include <stddef.h>
/* Bounded raw LZ4 block decoder. Also compiled natively in the bootstrap test. */
static int unpack(const uint8_t *in,size_t bytes,uint8_t *out,size_t capacity){
 size_t ip=0,op=0;
 while(ip<bytes){
   unsigned token=in[ip++];size_t n=token>>4;
   if(n==15){unsigned v;do{if(ip==bytes)return 0;v=in[ip++];if(n>capacity||v>capacity-n)return 0;n+=v;}while(v==255);}
   if(n>bytes-ip||n>capacity-op)return 0;
   while(n--)out[op++]=in[ip++];
   if(ip==bytes)return op==capacity;
   if(bytes-ip<2)return 0;unsigned offset=in[ip]|(unsigned)in[ip+1]<<8;ip+=2;
   if(!offset||offset>op)return 0;n=(token&15)+4;
   if((token&15)==15){unsigned v;do{if(ip==bytes)return 0;v=in[ip++];if(n>capacity||v>capacity-n)return 0;n+=v;}while(v==255);}
   if(n>capacity-op)return 0;
   while(n--){out[op]=out[op-offset];op++;}
 }return op==capacity;
}
