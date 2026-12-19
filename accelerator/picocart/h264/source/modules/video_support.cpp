#include <stddef.h>
#include <stdarg.h>
void operator delete(void*) noexcept {}
void operator delete(void*,size_t) noexcept {}
extern "C" {
int abs(int v){return v<0?-v:v;}
int memcmp(const void *a,const void *b,size_t n){auto p=(const unsigned char*)a;auto q=(const unsigned char*)b;while(n--){int d=*p++-*q++;if(d)return d;}return 0;}
int printf(const char*,...){return 0;}
int vprintf(const char*,va_list){return 0;}
void *memset(void *d,int v,size_t n){auto p=(unsigned char*)d;while(n--)*p++=v;return d;}
void *memcpy(void *d,const void *s,size_t n){auto p=(unsigned char*)d;auto q=(const unsigned char*)s;while(n--)*p++=*q++;return d;}
void *memmove(void *d,const void *s,size_t n){auto p=(unsigned char*)d;auto q=(const unsigned char*)s;if(p<q)while(n--)*p++=*q++;else {p+=n;q+=n;while(n--)*--p=*--q;}return d;}
}
