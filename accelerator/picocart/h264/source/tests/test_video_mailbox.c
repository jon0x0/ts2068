// Run the existing packet API regression with the new extension enabled,
// then exercise the new command's separate bounds and buffer ownership.
#define main legacy_packet_tests
#include "../build/video-runtime/tests/test_mailbox_packets.c"
#undef main
static uint8_t bulk_copy[4096];
static unsigned bulk_count,bulk_length;
void cp_set_video_input(const uint8_t *p,unsigned n){assert(n<=4096);memcpy(bulk_copy,p,n);bulk_length=n;bulk_count++;}
int main(void){
 legacy_packet_tests();
 memset(image,0,sizeof image);pc_bind(image,true,"Video.dck");pc_poll();
 memcpy(image+0xb1f8,"MBSTART!",8);pc_poll();seq=0;
 assert(!memcmp(image+0xb12c,"VID1",4));
 assert(!memcmp(image+0xb128,"YLD1",4));
 const unsigned bad[]={0,1,3,4097,65535};
 for(unsigned i=0;i<sizeof bad/sizeof *bad;i++){
  image[0xb114]=bad[i];image[0xb115]=bad[i]>>8;assert(send(29)==6);assert(!bulk_count);
 }
 for(unsigned n=4;n<=4096;n+=4092){
  for(unsigned i=0;i<n;i++)image[0x8000+i]=(i*31+7)&255;
  image[0xb114]=n;image[0xb115]=n>>8;
  assert(send(29)==0);assert(bulk_length==n);assert(!memcmp(bulk_copy,image+0x8000,n));
 }
 image[0xb114]=64;image[0xb115]=0;memset(image+0xb180,0xa7,64);
 assert(send(12)==0);assert(input[1]==0xa7);assert(send(13)==0);
 assert(send(9)==0);unsigned before=bulk_count;image[0xb114]=4;
 assert(send(29)==6);assert(bulk_count==before);assert(send(10)==0);
 puts("Video bulk bounds, prepared-frame ownership, extension discovery and legacy 64-byte packet isolation: PASS");
 return 0;
}
