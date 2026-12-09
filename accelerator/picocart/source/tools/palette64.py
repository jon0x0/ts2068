from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text().replace('color_error[256][32]','color_error[256][64]');a=s.index(' /* Four banks:');b=s.index(' memcpy(out,pal,64);',a);s=s[:a]+''' /* Sixteen different entries per bank, interleaved along each ramp:
  * even shades in INK, odd shades in PAPER. Neighboring shades can pair
  * without duplicating all eight entries. Cross-bank pairs remain illegal. */
 static const uint8_t ramp[4][16][3]={
  {{1,1,0},{2,1,0},{2,2,0},{3,2,0},{3,3,0},{4,3,0},{4,3,1},{4,4,1},
   {5,4,1},{5,4,2},{5,5,2},{6,5,2},{6,6,2},{7,6,2},{7,6,3},{7,7,2}},
  {{0,1,0},{0,2,0},{1,2,0},{1,3,0},{1,3,1},{2,3,1},{2,4,1},{2,4,2},
   {2,5,1},{3,5,1},{3,5,2},{3,6,2},{4,6,2},{4,7,2},{5,7,2},{5,7,3}},
  {{0,0,0},{0,0,1},{1,1,1},{1,2,1},{2,2,1},{2,3,1},{2,3,2},{3,3,2},
   {3,4,2},{4,4,2},{4,5,2},{5,5,3},{5,6,3},{6,6,3},{6,7,3},{7,7,3}},
  {{0,1,1},{0,1,2},{0,2,2},{1,2,2},{1,3,2},{1,3,3},{1,4,3},{2,4,3},
   {2,5,3},{3,5,3},{3,6,3},{4,6,3},{4,7,3},{5,6,2},{5,7,1},{6,7,1}}
 };
 for(unsigned b=0;b<4;b++)for(unsigned i=0;i<16;i++){
  const uint8_t *v=ramp[b][i];pal[b*16+(i>>1)+(i&1)*8]=(v[1]<<5)|(v[0]<<2)|v[2];
 }
 for(unsigned c=0;c<256;c++)for(unsigned i=0;i<64;i++){
  int v=pal[i],r=(int)((c>>2)&7)-((v>>2)&7),g=(int)(c>>5)-(v>>5),bl=(int)(c&3)-(v&3);
  color_error[c][i]=r*r+g*g+bl*bl*4;
 }
''' +s[b:];s=s.replace('(i>7?7:i)','(i>15?15:i)');s=s.replace('int sky=shade_level(5-ry*3,x,y,stride);\n  uint8_t color=pal[48+sky];','int sky=shade_level(10-ry*6,x,y,stride);\n  uint8_t color=pal[48+(sky>>1)+(sky&1)*8];');s=s.replace('float level=1.5f+light*4.5f;', 'float level=3+light*9;').replace('level=3+(level-3)*(650-d)/320;', 'level=7+(level-7)*(650-d)/320;').replace('color=pal[bank*16+shade]','color=pal[bank*16+(shade>>1)+(shade&1)*8]');s=s.replace('for(unsigned p=i;p<8;p++)','for(unsigned p=0;p<8;p++)').replace('color_error[c][b*8+i],dp=color_error[c][b*8+p]', 'color_error[c][b*16+i],dp=color_error[c][b*16+8+p]');p.write_text(s)
p=Path('emulator/index.html');s=p.read_text().replace('Q/A or up/down: pitch up/down and climb/dive','Up Arrow: pitch down · Down Arrow: pitch up · Q/A: pitch up/down').replace('q:4,ArrowUp:4,a:8,ArrowDown:8','q:4,ArrowUp:8,a:8,ArrowDown:4');p.write_text(s)
