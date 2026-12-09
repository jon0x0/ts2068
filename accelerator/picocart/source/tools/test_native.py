from pathlib import Path
p=Path('tests/test_runtime.c');s=p.read_text();s=s.replace(' puts("protocol,', ''' cp_write(0x22,1);cp_poll();
 FILE *native=fopen("build/flight.mbp","rb");assert(native);
 int byte;while((byte=fgetc(native))!=EOF)cp_write(0x24,(unsigned char)byte);fclose(native);
 cp_write(0x22,2);cp_poll();assert(cp_read(0x22)==0);
 cp_write(0x22,3);cp_poll();assert(cp_read(0x23)==4);
 cp_write(0x22,1);cp_poll();
 native=fopen("build/flight.mbp","rb");assert(native);unsigned idx=0;
 while((byte=fgetc(native))!=EOF){if(idx++==20)byte^=1;cp_write(0x24,(unsigned char)byte);}fclose(native);
 cp_write(0x22,2);cp_poll();assert(cp_read(0x23)==1);
 puts("native checksum/activation and desktop execution guard: PASS");
 puts("protocol,''');p.write_text(s)
