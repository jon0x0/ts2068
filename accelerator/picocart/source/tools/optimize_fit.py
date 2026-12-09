from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();needle='  for(unsigned b=0;b<4;b++)for(unsigned i=0;i<8;i++)for(unsigned p=0;p<8;p++){';assert needle in s
s=s.replace(needle,'''#ifndef CP_EXHAUSTIVE_FIT
  if(!boundary && fit_stride>=2){
   /* Exact partition search. At most four sampled colors: for every
    * assignment to INK/PAPER, choose the best entry independently.
    * This minimizes the same error as the 256-pair exhaustive search. */
   unsigned n=8/fit_stride,limit=1u<<n,bestkey=~0u;
   uint16_t ink[16][8],paper[16][8];
   for(unsigned bank=0;bank<4;bank++){
    memset(ink[0],0,sizeof ink[0]);memset(paper[0],0,sizeof paper[0]);
    for(unsigned subset=1;subset<limit;subset++){
     unsigned bit=__builtin_ctz(subset),previous=subset&(subset-1);
     const uint8_t *errors=color_error[rgb[y*256+x+bit*fit_stride]]+bank*16;
     for(unsigned j=0;j<8;j++){
      ink[subset][j]=ink[previous][j]+errors[j];
      paper[subset][j]=paper[previous][j]+errors[8+j];
     }
    }
    for(unsigned subset=0;subset<limit;subset++){
     unsigned complement=(limit-1)^subset,ii=0,pp=0;
     for(unsigned j=1;j<8;j++){
      if(ink[subset][j]<ink[subset][ii])ii=j;
      if(paper[complement][j]<paper[complement][pp])pp=j;
     }
     unsigned error=ink[subset][ii]+paper[complement][pp];
     unsigned key=(bank<<6)|(ii<<3)|pp;
     if(error<best || (error==best&&key<bestkey)){
      best=error;bestkey=key;bestbank=bank;besti=ii;bestp=pp;
     }
    }
   }
   for(unsigned k=0;k<8;k+=fit_stride){
    const uint8_t *errors=color_error[rgb[y*256+x+k]]+bestbank*16;
    bits=(bits<<fit_stride)|(errors[besti]<errors[8+bestp]?((1u<<fit_stride)-1):0);
   }
  }else
#endif
''' +needle)
p.write_text(s)
