from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();point=s.index('#ifdef CP_DIAGNOSTIC\nuint8_t terrain_debug_hit');s=s[:point]+'''static uint8_t average_grb(const uint8_t samples[4]){
 static const unsigned blue[4]={0,3,5,7};unsigned r=0,g=0,b=0;
 for(unsigned i=0;i<4;i++){r+=(samples[i]>>2)&7;g+=samples[i]>>5;b+=blue[samples[i]&3];}
 unsigned bi=0,best=~0u;
 for(unsigned i=0;i<4;i++){int e=(int)b-(int)(blue[i]*4);unsigned error=e*e;if(error<best){best=error;bi=i;}}
 return (((g+2)/4)<<5)|(((r+2)/4)<<2)|bi;
}
''' +s[point:];s=s.replace('uint8_t terrain_debug_hit[256*192];','uint8_t terrain_debug_hit[256*192],terrain_debug_coverage[256*192];');s=s.replace('rgb[256*192],hit[256*192],block_hit', 'rgb[256*192],hit[256*192],coverage[256*192],block_hit');s=s.replace('hit[(y+yy)*256+x+xx]=surface;', 'hit[(y+yy)*256+x+xx]=surface;coverage[(y+yy)*256+x+xx]=surface*4;');s=s.replace('hit[y*256+x]=surface;', 'hit[y*256+x]=surface;coverage[y*256+x]=surface*4;');point=s.index('#ifdef CP_DIAGNOSTIC\n memcpy');s=s[:point]+'''#ifndef CP_NO_AA
 /* Four fixed, unjittered subpixel samples at the actual silhouette only.
  * Keep the center hit map immutable while finding neighboring edges. */
 for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x++){
  unsigned index=y*256+x,v=hit[index];int edge=0;
  for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
   int nx=(int)x+dx,ny=(int)y+dy;
   if(nx>=0&&ny>=0&&nx<256&&ny<192&&hit[ny*256+nx]!=v)edge=1;
  }
  if(!edge)continue;
  uint8_t samples[4];unsigned land=0;
  for(unsigned sy=0;sy<2;sy++)for(unsigned sx=0;sx<2;sx++){
   float u=((float)x+.25f+.5f*sx-128)/140,w=((float)y+.25f+.5f*sy-96)/145;int surface;
   samples[sy*2+sx]=sample_ray(fx+rightx*u-upx*w,fy+righty*u-upy*w,fz+rightz*u-upz*w,x,y,0,&surface);land+=surface;
  }
  rgb[index]=average_grb(samples);coverage[index]=land;
 }
#endif
''' +s[point:];s=s.replace('memcpy(terrain_debug_hit,hit,sizeof hit);','memcpy(terrain_debug_hit,hit,sizeof hit);\n memcpy(terrain_debug_coverage,coverage,sizeof coverage);');s=s.replace('!memcmp(hit+y*256+x,hit+(y-1)*256+x,8)', '!memcmp(coverage+y*256+x,coverage+(y-1)*256+x,8)');s=s.replace('unsigned count=0;for(unsigned k=0;k<8;k++)count+=hit[y*256+x+k];\n  int boundary=count!=0&&count!=8;', '''unsigned count=0,partial=0;for(unsigned k=0;k<8;k++){unsigned c=coverage[y*256+x+k];count+=c;partial+=c>0&&c<4;}
  int boundary=(count!=0&&count!=32)||partial;''');s=s.replace('unsigned err=0,mask=0,reverse=0;', 'unsigned err=0,mask=0,reverse=0,reverse_mask=0;');s=s.replace('if(boundary){unsigned land=hit[y*256+x+k];err+=land?di:dp;reverse+=land?dp:di;mask=(mask<<1)|land;}', '''if(boundary){unsigned cov=coverage[y*256+x+k];
     if(cov==0||cov==4){unsigned land=cov==4;err+=land?di:dp;reverse+=land?dp:di;mask=(mask<<1)|land;reverse_mask=(reverse_mask<<1)|!land;}
     else{unsigned choose=di<dp;err+=choose?di:dp;reverse+=choose?di:dp;mask=(mask<<1)|choose;reverse_mask=(reverse_mask<<1)|choose;}
    }''');s=s.replace('if(boundary&&reverse<err){err=reverse;mask^=255;}', 'if(boundary&&reverse<err){err=reverse;mask=reverse_mask;}');p.write_text(s)
p=Path('tests/ridge_capture.c');s=p.read_text().replace('terrain_debug_hit[256*192];','terrain_debug_hit[256*192],terrain_debug_coverage[256*192];').replace('unsigned edges=0;', 'unsigned edges=0,partial=0;');s=s.replace('unsigned mask=0,count=0;', 'unsigned mask=0,count=0,care=0;');s=s.replace('unsigned land=terrain_debug_hit[y*256+x+k];mask=(mask<<1)|land;count+=land;', 'unsigned cov=terrain_debug_coverage[y*256+x+k];assert(cov<=4);unsigned land=cov==4;mask=(mask<<1)|land;care=(care<<1)|(cov==0||cov==4);count+=land;partial+=cov>0&&cov<4;');s=s.replace('assert(bits==mask||bits==(mask^255));', 'assert((bits&care)==(mask&care)||(bits&care)==((mask^255)&care));');s=s.replace('assert(edges>100);', 'assert(edges>100);assert(partial>20);printf("%u partially covered antialiased pixels: PASS\\n",partial);');p.write_text(s)
