#include "coprocessor.h"
#include "accelerator_format.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 unsigned char module[]={ 'M','B','P','1',0x10,0x20,1,0x30,0xff};
 assert(cp_read(0x20)==0xc7);assert(cp_read(0x21)==1);
 cp_write(0x22,3);assert(cp_read(0x22)==1);cp_poll();assert(cp_read(0x23)==3);
 cp_write(0x22,1);cp_poll();cp_write(0x24,0);cp_write(0x22,2);cp_poll();assert(cp_read(0x23)==1);
 cp_write(0x22,1);cp_poll();for(int i=0;i<9;i++)cp_write(0x24,module[i]);
 cp_write(0x22,2);cp_poll();assert(cp_read(0x22)==0);
 cp_write(0x22,3);cp_write(0x24,0);cp_write(0x22,1); // rejected while busy
 cp_poll();assert(cp_read(0x22)==2);assert(cp_read(0x2c)==1);
 unsigned char f[12288],p[64];for(int i=0;i<12288;i++)f[i]=cp_read(0x24);
 assert(cp_read(0x24)==255);cp_write(0x22,4);
 for(int i=0;i<64;i++)p[i]=cp_read(0x25);assert(cp_read(0x25)==255);
 for(int i=0;i<64;i++)for(int j=i+1;j<64;j++)assert(p[i]!=p[j]);
 unsigned gray=0;for(int i=0;i<64;i++){unsigned blue[4]={0,3,5,7};gray+=((p[i]>>2)&7)==(p[i]>>5)&&blue[p[i]&3]==(p[i]>>5);}assert(gray==4);
 FILE *out=fopen("build/preview.ecm","wb");assert(out);fwrite(p,1,64,out);fwrite(f,1,12288,out);fclose(out);
 unsigned nonzero=0;for(int i=0;i<12288;i++)nonzero+=f[i]!=0;assert(nonzero>1000);
 for(int i=0;i<100;i++){cp_write(0x22,3);cp_poll();assert(cp_read(0x22)==2);}
 cp_write(0x22,1);cp_poll();for(int i=0;i<CP_PROGRAM_MAX+1;i++)cp_write(0x24,0);
 assert(cp_read(0x23)==2);
 cp_write(0x22,1);cp_poll();
 FILE *native=fopen("build/flight.mbp","rb");assert(native);
 int byte;while((byte=fgetc(native))!=EOF)cp_write(0x24,(unsigned char)byte);fclose(native);
 cp_write(0x22,2);cp_poll();assert(cp_read(0x22)==0);
 cp_write(0x22,3);cp_poll();assert(cp_read(0x23)==4);
 cp_write(0x22,1);cp_poll();
 native=fopen("build/flight.mbp","rb");assert(native);unsigned idx=0;
 while((byte=fgetc(native))!=EOF){if(idx++==20)byte^=1;cp_write(0x24,(unsigned char)byte);}fclose(native);
 cp_write(0x22,2);cp_poll();assert(cp_read(0x23)==1);
 unsigned char envelope[41]={0};memcpy(envelope,"AMB1",4);envelope[4]=1;envelope[6]=32;envelope[8]=ACC_ECM|ACC_BANK_RAM;envelope[12]=9;memcpy(envelope+32,module,9);
 uint32_t h=acc_fnv(module,9);for(unsigned i=0;i<4;i++)envelope[16+i]=h>>(i*8);
 cp_write(0x22,1);cp_poll();for(unsigned i=0;i<41;i++)cp_write(0x24,envelope[i]);cp_write(0x22,2);cp_poll();assert(cp_read(0x22)==0);
 memcpy(envelope,"APC1",4);cp_write(0x22,1);cp_poll();for(unsigned i=0;i<41;i++)cp_write(0x24,envelope[i]);cp_write(0x22,2);cp_poll();assert(cp_read(0x23)==1);
 cp_write(0x22,3);cp_poll();assert(cp_read(0x22)==2); // last good AMB still runs
 memcpy(envelope,"APV1",4);cp_write(0x22,1);cp_poll();for(unsigned i=0;i<41;i++)cp_write(0x24,envelope[i]);cp_write(0x22,2);cp_poll();assert(cp_read(0x23)==1);
 memcpy(envelope,"AMB1",4);envelope[8]=ACC_ECM|ACC_FLIGHT|ACC_TERRAIN_MESH;envelope[38]=3;
 h=acc_fnv(envelope+32,9);for(unsigned i=0;i<4;i++)envelope[16+i]=h>>(i*8);
 unsigned payload;uint32_t checksum;
 assert(acc_header(envelope,ACC_MEGABANK,ACC_MEGABANK_CAPS,&payload,&checksum));
 assert(!acc_header(envelope,ACC_MEGABANK,11,&payload,&checksum)); // pre-mesh firmware rejects
 cp_write(0x22,1);cp_poll();for(unsigned i=0;i<41;i++)cp_write(0x24,envelope[i]);
 cp_write(0x22,2);cp_poll();assert(cp_read(0x22)==0);
 cp_write(0x22,3);cp_poll();assert(cp_read(0x22)==2);
 puts("Mesh reference service execution and old-firmware capability rejection: PASS");
 puts("Megabank target envelopes, wrong-device rejection and active-module retention: PASS");
 puts("native checksum/activation and desktop execution guard: PASS");
 puts("protocol, malformed upload, busy ownership, output bounds, 101 flight frames: PASS");
}
