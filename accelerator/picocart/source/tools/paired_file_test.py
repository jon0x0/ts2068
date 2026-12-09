from pathlib import Path
p=Path('tests/fake_fatfs/ff.h');s=p.read_text().replace('#include <stdint.h>','#include <stdint.h>\n#include <dirent.h>\n#include <strings.h>');s=s.replace('f->handle=fopen(name,"rb");return f->handle?0:1;', 'f->handle=fopen(name,"rb");if(!f->handle){DIR*d=opendir(".");if(d){struct dirent*e;while((e=readdir(d)))if(!strcasecmp(e->d_name,name)){f->handle=fopen(e->d_name,"rb");break;}closedir(d);}}return f->handle?0:1;');p.write_text(s)
p=Path('tests/test_picocart.c');s=p.read_text().replace(' puts("PicoCart pairing,', ''' assert(chdir("..")==0);FILE*real=fopen("Terrain Flight Demo.dck","rb");assert(real);uint8_t header[9];assert(fread(header,1,9,real)==9);memset(image,255,sizeof image);assert(fread(image+0x8000,1,16384,real)==16384);fclose(real);
 pc_bind(image,true,"Terrain Flight Demo.dck");pc_poll();memcpy(image+0xb1f8,"MBSTART!",8);pc_poll();request=0;
 assert(command(3)==3&&image[0xb103]==4); // native accepted; desktop deliberately does not execute ARM
 puts("Real named .dck/.apc pair fingerprint and case-insensitive support lookup: PASS");
 puts("PicoCart pairing,''');p.write_text(s)
p=Path('firmware/picocart/coproc'+'essor_cart.h');s=p.read_text().replace('Stages ALGO.MBP using FatFs','Stages the selected .APC payload using FatFs');p.write_text(s)
p=Path('firmware/picocart/coproc'+'essor_cart.c');s=p.read_text().replace('printf("algorithm store: %s (%d)\\n",r==1?', 'printf("accelerator %s: %s (%d)\\n",support_name,r==1?');p.write_text(s)
p=Path('tools/algorithm.py');s=p.read_text().replace('  validate(data[32:])', "  if data[32:36] not in (b'MBNA',b'MBP1'):raise ValueError('Nested accelerator envelopes are not supported')\n  validate(data[32:])");p.write_text(s)
p=Path('docs/accelerators.md');s=p.read_text().replace('The `.apc` is a support file and does not appear as a separate menu entry.', 'The `.apc` is a support file and does not appear as a separate menu entry. A red border during cartridge launch indicates failure; Space returns to BASIC, and the USB serial console identifies the support-file error.');p.write_text(s)
