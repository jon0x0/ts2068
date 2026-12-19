/* Run exactly the C decoder/converter intended for the PicoCart module. */
#include "jpeg_image.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static ji_image image;
static size_t reader(void *p,uint8_t *out,size_t n){
 if(out)return fread(out,1,n,(FILE*)p);
 /* Validate skipped APP/EXIF segments against EOF rather than fseek past EOF. */
 size_t got=0;while(got<n&&fgetc((FILE*)p)!=EOF)got++;return got;
}
int main(int argc,char **argv){
 if(argc!=4){fprintf(stderr,"usage: jpeg-image-bench JPEG MODE OUTPUT_PREFIX\n");return 2;}
 FILE *f=fopen(argv[1],"rb");if(!f){perror(argv[1]);return 2;}
 clock_t begin=clock();int rc=ji_decode(&image,reader,f,atoi(argv[2]),60,70,60);clock_t decoded=clock();fclose(f);
 if(rc){fprintf(stderr,"JPEG error %d\n",rc);return 1;}
 ji_convert(&image);clock_t end=clock();
 char path[4096];snprintf(path,sizeof(path),"%s.bin",argv[3]);f=fopen(path,"wb");if(!f)return 2;
 fwrite(image.pixels,1,image.mode==JI_HDMI?98304:12288,f);fclose(f);
 snprintf(path,sizeof(path),"%s.pal",argv[3]);f=fopen(path,"wb");if(!f)return 2;fwrite(image.palette,1,64,f);fclose(f);
 printf("{\"decode_ms\":%.3f,\"convert_ms\":%.3f,\"total_ms\":%.3f,\"workspace_bytes\":%zu,\"source\":[%u,%u],\"fit\":[%u,%u,%u,%u]}\n",
  1000.*(decoded-begin)/CLOCKS_PER_SEC,1000.*(end-decoded)/CLOCKS_PER_SEC,1000.*(end-begin)/CLOCKS_PER_SEC,
  sizeof(image),image.decoder.width,image.decoder.height,image.left,image.top,image.fit_w,image.fit_h);
 return 0;
}
