from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text().replace('float threshold=(bayer[((y/stride)&3)*4+((x/stride)&3)]+.5f)/16;', 'float threshold=stride?(bayer[((y/stride)&3)*4+((x/stride)&3)]+.5f)/16:.5f;');s=s.replace('fz+rightz*u-upz*w,x,y,1,&surface)', 'fz+rightz*u-upz*w,x,y,0,&surface)');p.write_text(s)
p=Path('tests/test_trace.c');s=p.read_text().replace(' px=pz=0;', ' for(unsigned y=0;y<4;y++)for(unsigned x=0;x<4;x++)assert(shade_level(10.3f,x,y,0)==10);\n px=pz=0;',1);p.write_text(s)
