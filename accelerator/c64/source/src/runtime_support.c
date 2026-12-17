/* Resolve the core's generic memory operations through the ABI-2 services. */
#include "accelerator_v2.h"
/* Aligned word copies need no libc initialization and also work before INIT.
 * may_alias permits accessing byte arrays through the aligned word path. */
typedef uint32_t memory_word __attribute__((__may_alias__));
__attribute__((used,externally_visible,noinline))
void *memset(void *d,int c,size_t n) {
 uint8_t *p=d;while(n&&((uintptr_t)p&3)){*p++=(uint8_t)c;--n;}
 uint32_t v=(uint8_t)c;v*=0x01010101u;
 while(n>=4){*(memory_word*)p=v;p+=4;n-=4;}
 while(n--)*p++=(uint8_t)c;return d;
}
__attribute__((used,externally_visible,noinline))
void *memcpy(void *d,const void *s,size_t n) {
 uint8_t *p=d;const uint8_t *q=s;
 if(!(((uintptr_t)p^(uintptr_t)q)&3)){
  while(n&&((uintptr_t)p&3)){*p++=*q++;--n;}
  while(n>=4){*(memory_word*)p=*(const memory_word*)q;p+=4;q+=4;n-=4;}
 }
 while(n--)*p++=*q++;return d;
}
