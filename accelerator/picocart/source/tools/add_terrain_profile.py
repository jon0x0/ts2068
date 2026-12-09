from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();s=s.replace('#include <string.h>','#include <string.h>\n#ifdef CP_PROFILE_HUD\n#ifdef CP_DESKTOP\n#include <time.h>\nstatic uint32_t profile_us(void){return (uint32_t)((double)clock()*1000000/CLOCKS_PER_SEC);}\n#else\n#include "pico/time.h"\n#define profile_us time_us_32\n#endif\n#endif',1)
s=s.replace(' unsigned stride=quality==2?4:2;','''#ifdef CP_PROFILE_HUD
 uint32_t profile_start=profile_us(),base_us,edge_us;
#endif
 unsigned stride=quality==2?4:2;''',1)
s=s.replace(' /* Full display-resolution geometry','''#ifdef CP_PROFILE_HUD
 base_us=profile_us()-profile_start;
#endif
 /* Full display-resolution geometry''',1)
s=s.replace(' /* Fit every 8x1 cell','''#ifdef CP_PROFILE_HUD
 edge_us=profile_us()-profile_start-base_us;
#endif
 /* Fit every 8x1 cell''',1)
# Append HUD inside terrain_render, after fitting. Screen columns R,B,E,F each eight bytes.
i=s.rfind('\n}');assert i>0
s=s[:i]+'''
#ifdef CP_PROFILE_HUD
 uint32_t total=profile_us()-profile_start;
 unsigned values[4]={total/1000,base_us/1000,edge_us/1000,(total-base_us-edge_us)/1000};
 static const uint8_t digits[10][7]={
  {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},
  {14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
  {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
  {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},
  {14,17,17,14,17,17,14},{14,17,17,15,1,1,14}
 };
 static const uint8_t labels[4][7]={
  {30,17,17,30,20,18,17}, /* R total */
  {30,17,17,30,17,17,30}, /* B base rays */
  {31,16,16,30,16,16,31}, /* E edge rays */
  {31,16,16,30,16,16,16}  /* F palette fit */
 };
 for(unsigned field=0;field<4;field++){
  unsigned v=values[field]>9999?9999:values[field],divisor=1000;
  for(unsigned column=0;column<8;column++){
   unsigned digit=0;if(column>=2&&column<6){digit=v/divisor;v%=divisor;divisor/=10;}
   for(unsigned row=0;row<8;row++){
    unsigned o=off((field*8+column)*8,row);
    unsigned glyph=row<7?(column==0?labels[field][row]:(column>=2&&column<6?digits[digit][row]:0)):0;
    frame[o]=glyph<<2;frame[6144+o]=0xb8;
   }
  }
 }
#endif
''' +s[i:];p.write_text(s)
p=Path('firmware/picocart/CMakeLists.txt');s=p.read_text();s+='\n# Explicit diagnostic build; normal firmware leaves the screen untouched.\noption(TERRAIN_PROFILE_HUD "Display terrain stage timings in milliseconds" OFF)\nif(TERRAIN_PROFILE_HUD)\n target_compile_definitions(romemu PRIVATE CP_PROFILE_HUD=1)\nendif()\n';p.write_text(s)
