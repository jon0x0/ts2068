from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text().replace('step=gap<30?2:2+d*.025f;', 'step=2+d*.025f;\n   if(gap<30){float near_step=fmaxf(2,gap*.25f);if(near_step<step)step=near_step;}');s=s.replace('int boundary=count!=0&&count!=8;', '''int boundary=count!=0&&count!=8;
  unsigned fit_stride=boundary?1:stride;
  if(!boundary)for(unsigned k=0;k<8;k++)if(rgb[y*256+x+k]!=rgb[y*256+x+(k/stride)*stride]){fit_stride=1;break;}''');s=s.replace('for(unsigned k=0;k<8;k++){uint8_t c=rgb[y*256+x+k];unsigned di=', 'for(unsigned k=0;k<8;k+=fit_stride){uint8_t c=rgb[y*256+x+k];unsigned di=');s=s.replace('else{err+=di<dp?di:dp;mask=(mask<<1)|(di<dp);}', 'else{err+=di<dp?di:dp;mask=(mask<<fit_stride)|(di<dp?((1u<<fit_stride)-1):0);}');p.write_text(s)
