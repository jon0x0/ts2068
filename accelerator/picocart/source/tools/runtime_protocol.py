from pathlib import Path
p=Path('emulator/runtime.c');s=p.read_text().replace('#include <stdio.h>','#include <stdio.h>\n#include <string.h>');s=s.replace('int main(void){','''int main(int argc,char **argv){
 if(argc>1&&!strcmp(argv[1],"--protocol")){
#ifdef CP_TIMING_WORK
  puts("MBEMU2");return 0;
#else
  puts("MBEMU1");return 0;
#endif
 }''');p.write_text(s)
