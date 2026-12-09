from pathlib import Path
p=Path('firmware/terrain_mesh.inc');s=p.read_text().replace('unsigned encoded=(unsigned)(z*32);','unsigned encoded=z>=2047?65535:(unsigned)(z*32);');p.write_text(s)
p=Path('tests/test_mesh.c');s=p.read_text();i=s.index('int main(void){');s=s[:i]+'''static void test_depth_and_clipping(void){
 static uint8_t a[49152],b[49152];static uint16_t d[49152];
 mesh_vertex front[3]={{-1,-1,5,1,20,0},{1,-1,5,1,20,0},{0,1,5,1,20,0}};
 mesh_vertex back[3]={{-2,-2,10,0,95,0},{2,-2,10,0,95,0},{0,2,10,0,95,0}};
 memset(d,255,sizeof d);memset(a,0,sizeof a);
 mesh_triangle(front[0],front[1],front[2],a,d);mesh_triangle(back[0],back[1],back[2],a,d);
 assert(d[96*256+128]==160);
 memset(d,255,sizeof d);memset(b,0,sizeof b);
 mesh_triangle(back[0],back[1],back[2],b,d);mesh_triangle(front[0],front[1],front[2],b,d);
 assert(!memcmp(a,b,sizeof a));
 front[0].z=.5f;memset(d,255,sizeof d);mesh_triangle(front[0],front[1],front[2],a,d);
 unsigned count=0;for(unsigned i=0;i<49152;i++){if(d[i]!=65535){assert(d[i]>=31);count++;}}
 assert(count>100);
 front[1].z=front[2].z=.5f;memset(d,255,sizeof d);mesh_triangle(front[0],front[1],front[2],a,d);
 for(unsigned i=0;i<49152;i++)assert(d[i]==65535);
}
''' +s[i:];s=s.replace(' uint8_t palette[64],frame[12288];',' uint8_t palette[64],frame[12288];terrain_palette(palette);test_depth_and_clipping();');p.write_text(s)
