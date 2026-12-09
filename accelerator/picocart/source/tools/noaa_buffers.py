from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text().replace('static uint8_t rgb[256*192],hit[256*192],coverage[256*192],block_hit[128*96];', '''static uint8_t rgb[256*192],coverage[256*192],block_hit[128*96];
#if defined(CP_ENABLE_AA) || defined(CP_DIAGNOSTIC)
 static uint8_t hit[256*192];
#define SET_HIT(index,value) (hit[index]=(value))
#else
#define SET_HIT(index,value) ((void)0)
#endif''').replace('hit[(y+yy)*256+x+xx]=surface;', 'SET_HIT((y+yy)*256+x+xx,surface);').replace('hit[y*256+x]=surface;', 'SET_HIT(y*256+x,surface);');p.write_text(s)
