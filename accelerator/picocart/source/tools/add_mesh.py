from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();s=s.replace('void terrain_render(uint8_t *frame,unsigned quality){','#include "terrain_mesh.inc"\nvoid terrain_render(uint8_t *frame,unsigned quality){',1)
s=s.replace(' static uint8_t rgb[256*192],coverage[256*192],block_hit[128*96];',''' static uint8_t rgb[256*192];
 static union {
  struct {uint8_t coverage[256*192],block_hit[128*96];} ray;
  uint16_t depth[256*192];
 } workspace;
 uint8_t *coverage=workspace.ray.coverage,*block_hit=workspace.ray.block_hit;''',1)
s=s.replace(' float cs=cosf(heading),sn=sinf(heading),cp=cosf(pitch),sp=sinf(pitch),cr=cosf(roll),sr=sinf(roll);\n float fx=', ''' if(quality==3){
  mesh_render(rgb,workspace.depth);
  /* Forward conversion is safe: coverage writes are behind depth reads. */
  for(unsigned i=0;i<256*192;i++){unsigned land=workspace.depth[i]!=65535;coverage[i]=land*4;SET_HIT(i,land);}
#ifdef CP_PROFILE_HUD
  base_us=profile_us()-profile_start;
#endif
 }else{
 float cs=cosf(heading),sn=sinf(heading),cp=cosf(pitch),sp=sinf(pitch),cr=cosf(roll),sr=sinf(roll);
 float fx=''',1)
anchor='#ifdef CP_DIAGNOSTIC\n memcpy(terrain_debug_rgb';assert anchor in s;s=s.replace(anchor,' } /* ray marcher */\n'+anchor,1)
s=s.replace(' edge_us=profile_us()-profile_start-base_us;',' edge_us=quality==3?0:profile_us()-profile_start-base_us;',1);p.write_text(s)
p=Path('firmware/coprocessor.c');s=p.read_text().replace('(data[6]==1||data[6]==2)','(data[6]>=1&&data[6]<=3)');p.write_text(s)
p=Path('emulator/runtime.c');s=p.read_text().replace('q=q==2?2:1;','q=q==3?3:q==2?2:1;');p.write_text(s)
p=Path('tools/algorithm.py');s=p.read_text().replace("'.apc',7)","'.apc',39)").replace("'.amb',11)","'.amb',43)").replace('data[6] not in (1,2)','data[6] not in (1,2,3)');p.write_text(s)
p=Path('firmware/accelerator_format.h');s=p.read_text().replace('#define ACC_PICOCART_CAPS','#define ACC_TERRAIN_MESH 32u\n#define ACC_PICOCART_CAPS',1).replace('(ACC_ECM|ACC_FLIGHT|ACC_DOCK_RAM)','(ACC_ECM|ACC_FLIGHT|ACC_DOCK_RAM|ACC_TERRAIN_MESH)').replace('(ACC_ECM|ACC_FLIGHT|ACC_BANK_RAM)','(ACC_ECM|ACC_FLIGHT|ACC_BANK_RAM|ACC_TERRAIN_MESH)');p.write_text(s)
