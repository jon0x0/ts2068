from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();needle='  exit=fmaxf(exit,.0001f);\n  float t=0,reciprocal='
assert needle in s
s=s.replace(needle,'''  exit=fmaxf(exit,.0001f);
#ifndef CP_DISABLE_CELL_SKIP
#ifdef CP_TRACE_TEST
  if(!trace_fixture)
#endif
  {
   /* A smooth bilinear noise cell stays within its corner extrema.
    * Skip the whole interval only when even its highest possible
    * terrain lies below the lowest point of this ray segment. */
   float broad=fmaxf(fmaxf(n[0].h00,n[0].h10),fmaxf(n[0].h01,n[0].h11));
   float lo=fminf(fminf(n[1].h00,n[1].h10),fminf(n[1].h01,n[1].h11));
   float hi=fmaxf(fmaxf(n[1].h00,n[1].h10),fmaxf(n[1].h01,n[1].h11));
   float ridge=lo<=.5f&&hi>=.5f?1:1-2*fminf(fabsf(lo-.5f),fabsf(hi-.5f));
   float detail=fmaxf(fmaxf(n[2].h00,n[2].h10),fmaxf(n[2].h01,n[2].h11));
   float ceiling=8+62*broad+38*ridge*ridge+5*detail;
   if(altitude+ry*(d+(ry<0?exit:0))>ceiling+.01f){d+=exit;continue;}
  }
#endif
  float t=0,reciprocal=''' )
p.write_text(s)
