/* PicoCart photograph conversion. The caller supplies a streaming JPEG reader. */
#ifndef JPEG_IMAGE_H
#define JPEG_IMAGE_H
#include <stdint.h>
#include <stddef.h>
#include "tjpgd.h"
enum { JI_ECM=0, JI_ULAPLUS=1, JI_HDMI=2 };
typedef size_t (*ji_read)(void *,uint8_t *,size_t);
typedef struct {
 /* RGB444 pairs during decode, compact display bytes after conversion. */
 uint8_t pixels[512*192*3/2];
 float colors[256][3],errors[2][514][3],linear[256];
 uint32_t histogram[256];
 uint8_t palette[64],row[512];
 uint8_t pool[8192];
 JDEC decoder;
 ji_read read; void *device;
 unsigned mode,width,fit_w,fit_h,left,top,source_w,source_h;
 unsigned brightness,contrast,saturation;
} ji_image;
/* Baseline JPEG only; EXIF orientation is not applied. Returns TJpgDec status. */
int ji_decode(ji_image *,ji_read,void *,unsigned mode,unsigned brightness,unsigned contrast,unsigned saturation);
/* Sierra Lite, serpentine, linear RGB. ECM output is 192 rows of 32 bits + 32 attrs.
 * HDMI output is 512*192 GGGRRRBB bytes. ULA+ palette is private to this image. */
void ji_convert(ji_image *);
#endif
