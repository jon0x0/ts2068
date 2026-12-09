from pathlib import Path
p=Path('tests/test_trace.c');s=p.read_text().replace(' trace_fixture=0;terrain_reset();', ''' trace_fixture=0;
 for(int i=0;i<500;i++){
  float x=i*.137f-30,z=i*.291f-70,bound,exit;
  float h=bounded_height(x,z,.7f,.9f,&bound,&exit);
  assert(fabsf(h-height(x,z))<.0001f);
  float t=fminf(exit*.9f,.3f);
  assert(fabsf(height(x+.7f*t,z+.9f*t)-h)<=bound*t+.0002f);
 }
 unsigned comparisons=0;
 for(int pose=0;pose<4;pose++){
  px=pose*17;pz=pose*23;altitude=height(px,pz)+2;
  for(int ray=-4;ray<4;ray++){
   float ry=ray*.035f,hit_at;int found=trace_surface(.2f,ry,1,&hit_at);
   float reference=650;
   for(float t=0;t<650;t+=.01f)if(altitude+ry*t<=height(px+.2f*t,pz+t)){reference=t;break;}
   if(reference<650){assert(found);assert(hit_at<=reference+.02f);}
   if(found)assert(fabsf(altitude+ry*hit_at-height(px+.2f*hit_at,pz+hit_at))<.003f);
   comparisons++;
  }
 }
 printf("500 cell-bound checks and %u close-ground dense-reference rays: PASS\\n",comparisons);
 terrain_reset();''');p.write_text(s)
