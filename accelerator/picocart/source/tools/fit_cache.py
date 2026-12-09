from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();point=s.index('void terrain_palette');s=s[:point]+'''typedef struct {uint32_t a,b,coverage;uint8_t valid,bits,attribute,pad;} fit_cache_entry;
static fit_cache_entry fit_cache[1024];
''' +s[point:];s=s.replace('void terrain_palette(uint8_t *out){','void terrain_palette(uint8_t *out){\n memset(fit_cache,0,sizeof fit_cache);');point=s.index('  unsigned count=0,partial=0;');s=s[:point]+'''  uint32_t colors0,colors1,cov_key=0;
  memcpy(&colors0,rgb+y*256+x,4);memcpy(&colors1,rgb+y*256+x+4,4);
  for(unsigned k=0;k<8;k++)cov_key|=(uint32_t)coverage[y*256+x+k]<<(k*3);
  unsigned cache_index=((colors0^(colors1<<7|colors1>>25)^cov_key)*2654435761u)>>22;
  fit_cache_entry *cached=fit_cache+cache_index;
  if(cached->valid&&cached->a==colors0&&cached->b==colors1&&cached->coverage==cov_key){
   unsigned o=off(x,y);frame[o]=cached->bits;frame[6144+o]=cached->attribute;continue;
  }
''' +s[point:];s=s.replace('unsigned o=off(x,y);frame[o]=bits;frame[6144+o]=(bestbank<<6)|(bestp<<3)|besti;', '''unsigned o=off(x,y);frame[o]=bits;frame[6144+o]=(bestbank<<6)|(bestp<<3)|besti;
  cached->a=colors0;cached->b=colors1;cached->coverage=cov_key;cached->bits=bits;cached->attribute=frame[6144+o];cached->valid=1;''');p.write_text(s)
