from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();i=s.index('static float px,');s=s[:i]+'''#ifdef CP_TIMING_WORK
static uint32_t timing_work[3];
static unsigned timing_phase;
#define TIMING_WORK(n) (timing_work[timing_phase]+=(n))
void terrain_timing_work(uint32_t out[3]){memcpy(out,timing_work,sizeof timing_work);}
#else
#define TIMING_WORK(n) ((void)0)
#endif
''' +s[i:]
s=s.replace('  ray_noise n[3];float exit=650-d,local=bound;','  TIMING_WORK(4);\n  ray_noise n[3];float exit=650-d,local=bound;',1)
s=s.replace('   float at=d+t,ray_height=', '   TIMING_WORK(1);\n   float at=d+t,ray_height=',1)
s=s.replace(' int sky=shade_level(', ' TIMING_WORK(1);\n int sky=shade_level(',1)
s=s.replace(' if(*hit){',' if(*hit){\n    TIMING_WORK(8);',1)
s=s.replace('void terrain_render(uint8_t *frame,unsigned quality){','''void terrain_render(uint8_t *frame,unsigned quality){
#ifdef CP_TIMING_WORK
 memset(timing_work,0,sizeof timing_work);timing_phase=0;
#endif''',1)
s=s.replace(' /* Full display-resolution geometry','''#ifdef CP_TIMING_WORK
 timing_phase=1;
#endif
 /* Full display-resolution geometry''',1)
s=s.replace(' /* Fit every 8x1 cell','''#ifdef CP_TIMING_WORK
 timing_phase=2;
#endif
 /* Fit every 8x1 cell''',1)
s=s.replace(' for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x+=8){',' for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x+=8){\n  TIMING_WORK(1);',1)
s=s.replace('    for(unsigned subset=1;subset<limit;subset++){','    for(unsigned subset=1;subset<limit;subset++){\n     TIMING_WORK(8);',1)
s=s.replace('    for(unsigned subset=0;subset<limit;subset++){','    for(unsigned subset=0;subset<limit;subset++){\n     TIMING_WORK(16);',1)
s=s.replace('   unsigned err=0,mask=0,reverse=0,reverse_mask=0;','   TIMING_WORK(8/fit_stride);\n   unsigned err=0,mask=0,reverse=0,reverse_mask=0;',1)
p.write_text(s)
p=Path('firmware/coprocessor.h');s=p.read_text().replace('void terrain_palette(uint8_t *palette);','void terrain_palette(uint8_t *palette);\n#ifdef CP_TIMING_WORK\nvoid terrain_timing_work(uint32_t out[3]);\n#endif');p.write_text(s)
p=Path('emulator/runtime.c');s=p.read_text().replace('unsigned char output[12356];','unsigned char output[12356];');s=s.replace('  if(fwrite(output,1,sizeof output,stdout)!=sizeof output)return 3;','''  if(fwrite(output,1,sizeof output,stdout)!=sizeof output)return 3;
#ifdef CP_TIMING_WORK
  uint32_t work[3];uint8_t encoded[12];terrain_timing_work(work);
  for(unsigned i=0;i<3;i++)for(unsigned j=0;j<4;j++)encoded[i*4+j]=work[i]>>(8*j);
  if(fwrite(encoded,1,sizeof encoded,stdout)!=sizeof encoded)return 3;
#endif''');p.write_text(s)
p=Path('tools/build_emulator.sh');s=p.read_text().replace('-DCP_DESKTOP','-DCP_DESKTOP -DCP_TIMING_WORK');p.write_text(s)
