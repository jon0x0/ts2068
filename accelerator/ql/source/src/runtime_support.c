/* Resolve the core's generic memory operations through the ABI-2 services. */
#include "accelerator_v2.h"
/* Byte loops avoid depending on libc initialization and work before INIT. */
__attribute__((used,externally_visible,noinline))
void *memset(void *d,int c,size_t n) {uint8_t *p=d;while(n--) *p++=(uint8_t)c;return d;}
__attribute__((used,externally_visible,noinline))
void *memcpy(void *d,const void *s,size_t n) {uint8_t *p=d;const uint8_t *q=s;while(n--) *p++=*q++;return d;}
