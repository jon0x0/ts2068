from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();a=s.index('static float noise_cell');s=s[:a]+'''typedef struct {int x,z,valid;float h00,h10,h01,h11,bx,bz;} noise_cache_entry;
static noise_cache_entry noise_cache[128];
'''+s[a:];a=s.index(' float h00=',s.index('static float noise_cell'));b=s.index(' if(fabsf(rx)',a);s=s[:a]+''' noise_cache_entry *entry=&noise_cache[((unsigned)ix*31u+(unsigned)iz)&127];
 if(!entry->valid||entry->x!=ix||entry->z!=iz){
  entry->x=ix;entry->z=iz;entry->valid=1;
  entry->h00=(hash(ix,iz)&65535)/65535.f;entry->h10=(hash(ix+1,iz)&65535)/65535.f;
  entry->h01=(hash(ix,iz+1)&65535)/65535.f;entry->h11=(hash(ix+1,iz+1)&65535)/65535.f;
  entry->bx=1.5f*fmaxf(fabsf(entry->h10-entry->h00),fabsf(entry->h11-entry->h01));
  entry->bz=1.5f*fmaxf(fabsf(entry->h01-entry->h00),fabsf(entry->h11-entry->h10));
 }
 float h00=entry->h00,h10=entry->h10,h01=entry->h01,h11=entry->h11;
 *bx=entry->bx;*bz=entry->bz;
'''+s[b:];p.write_text(s)
