from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();point=s.index('/* Cubic value-noise');helper='''/* Bounds valid within the current noise cell; stop at the next cell
 * boundary before recomputing them. This keeps conservative marching fast. */
static float noise_cell(float x,float z,float rx,float rz,float *bx,float *bz,float *exit){
 int ix=(int)floorf(x),iz=(int)floorf(z);float a=x-ix,b=z-iz;
 if(rx<0 && a<.00001f){ix--;a+=1;}
 if(rz<0 && b<.00001f){iz--;b+=1;}
 float h00=(hash(ix,iz)&65535)/65535.f,h10=(hash(ix+1,iz)&65535)/65535.f;
 float h01=(hash(ix,iz+1)&65535)/65535.f,h11=(hash(ix+1,iz+1)&65535)/65535.f;
 *bx=1.5f*fmaxf(fabsf(h10-h00),fabsf(h11-h01));
 *bz=1.5f*fmaxf(fabsf(h01-h00),fabsf(h11-h10));
 if(fabsf(rx)>.0000001f){float t=(rx>0?1-a:-a)/rx;if(t<*exit)*exit=t;}
 if(fabsf(rz)>.0000001f){float t=(rz>0?1-b:-b)/rz;if(t<*exit)*exit=t;}
 a=a*a*(3-2*a);b=b*b*(3-2*b);
 return (h00+(h10-h00)*a)*(1-b)+(h01+(h11-h01)*a)*b;
}
static float bounded_height(float x,float z,float rx,float rz,float *bound,float *exit){
 float ax,az,bx,bz,cx,cz;
 *exit=650;
 float broad=noise_cell(x*.007f,z*.007f,rx*.007f,rz*.007f,&ax,&az,exit);
 float n=noise_cell(x*.016f+31,z*.016f-17,rx*.016f,rz*.016f,&bx,&bz,exit);
 float detail=noise_cell(x*.045f,z*.045f,rx*.045f,rz*.045f,&cx,&cz,exit);
 float ridge=1-fabsf(2*n-1);
 float hx=62*.007f*ax+152*.016f*bx+5*.045f*cx;
 float hz=62*.007f*az+152*.016f*bz+5*.045f*cz;
 *bound=hx*fabsf(rx)+hz*fabsf(rz);
 return 8+broad*62+ridge*ridge*38+detail*5;
}
''';s=s[:point]+helper+s[point:];s=s.replace('static float trace_height(float x,float z){\n#ifdef CP_TRACE_TEST\n if(trace_fixture)return trace_fixture(x,z);\n#endif\n return height(x,z);\n}\n','');s=s.replace('float gap=ray_height-trace_height(px+rx*d,pz+rz*d);','''float local,cell_exit,h;
#ifdef CP_TRACE_TEST
  if(trace_fixture){h=trace_fixture(px+rx*d,pz+rz*d);local=bound;cell_exit=650;}
  else
#endif
  {
   h=bounded_height(px+rx*d,pz+rz*d,rx,rz,&local,&cell_exit);
   local+=fabsf(ry);
  }
  float gap=ray_height-h;''');s=s.replace('float step=gap*.9f/bound,cap=2+d*.025f;\n  if(step>cap)step=cap;\n  d+=step;', '''float step=gap*.9f/fmaxf(local,.000001f),cap=2+d*.025f;
  if(step>cap)step=cap;
  /* A tiny boundary crossing avoids getting stuck on rounded cell edges;
   * its maximum possible height change is below the 0.002 hit tolerance. */
  cell_exit=fmaxf(cell_exit,.0001f);
  if(step>cell_exit)step=cell_exit;
  d+=step;''');p.write_text(s)
