from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text().replace('static uint8_t pal[64],color_error[256][64];','static uint8_t pal[64],color_error[256][64],palette_banks[256];');s=s.replace(' memset(fit_cache,0,sizeof fit_cache);',' memset(fit_cache,0,sizeof fit_cache);memset(palette_banks,0,sizeof palette_banks);',1)
s=s.replace(' for(unsigned c=0;c<256;c++)for(unsigned i=0;i<64;i++){',' for(unsigned i=0;i<64;i++)palette_banks[pal[i]]|=1u<<(i/16);\n for(unsigned c=0;c<256;c++)for(unsigned i=0;i<64;i++){',1)
s=s.replace('  unsigned cache_index=', '  if(quality==4)cov_key|=0x80000000u;\n  unsigned cache_index=',1)
s=s.replace('   unsigned limit=1u<<n;','''   unsigned limit=1u<<n,allowed=15;
   if(quality==4){
    for(unsigned j=0;j<n;j++)allowed&=palette_banks[unique[j]];
    /* Keep a material's own ramp in ordinary interior cells. Silhouette
     * and mixed-material cells still search the complete legal palette. */
    allowed=allowed?(allowed&(~allowed+1u)):15;
   }''',1)
s=s.replace('   for(unsigned bank=0;bank<4;bank++){','   for(unsigned bank=0;bank<4;bank++){\n    if(!(allowed&(1u<<bank)))continue;',1);p.write_text(s)
p=Path('tests/test_mesh.c');s=p.read_text().replace('double elapsed[2]={0}','double elapsed[3]={0}').replace('method<2','method<3').replace('method?3:1','method?method+2:1').replace('method?"mesh":"ray"','method==2?"mesh-fast":method?"mesh":"ray"');s=s.replace('elapsed[0]/elapsed[1]);','elapsed[0]/elapsed[1]);\n printf("20fps-target geometry, same display sampling: %.3f s across seven views\\n",elapsed[2]);');p.write_text(s)
p=Path('tests/test_picocart.c');s=p.read_text().replace('if(c==2&&image[0xb102])fprintf(stderr,"activate status %u error %u staged %d\\n",image[0xb102],image[0xb103],cp_staged_valid());','');p.write_text(s)
