from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();i=s.index('void terrain_reset(');s=s[:i]+'''/* Analytic derivatives share the three noise evaluations with height. */
static float noise_gradient(float x,float z,float *gx,float *gz){
 int ix=(int)floorf(x),iz=(int)floorf(z);float a=x-ix,b=z-iz;
 float da=6*a*(1-a),db=6*b*(1-b);a=a*a*(3-2*a);b=b*b*(3-2*b);
 float h00=(hash(ix,iz)&65535)/65535.f,h10=(hash(ix+1,iz)&65535)/65535.f;
 float h01=(hash(ix,iz+1)&65535)/65535.f,h11=(hash(ix+1,iz+1)&65535)/65535.f;
 *gx=((h10-h00)*(1-b)+(h11-h01)*b)*da;
 *gz=((h01-h00)*(1-a)+(h11-h10)*a)*db;
 return (h00+(h10-h00)*a)*(1-b)+(h01+(h11-h01)*a)*b;
}
static float height_gradient(float x,float z,float *gx,float *gz){
 float ax,az,bx,bz,cx,cz;
 float broad=noise_gradient(x*.007f,z*.007f,&ax,&az);
 float n=noise_gradient(x*.016f+31,z*.016f-17,&bx,&bz);
 float detail=noise_gradient(x*.045f,z*.045f,&cx,&cz),ridge=1-fabsf(2*n-1);
 float factor=(n<.5f?152:-152)*ridge*.016f;
 *gx=62*.007f*ax+factor*bx+5*.045f*cx;
 *gz=62*.007f*az+factor*bz+5*.045f*cz;
 return 8+broad*62+ridge*ridge*38+detail*5;
}
''' +s[i:]
s=s.replace('   unsigned n=8/fit_stride,limit=1u<<n,bestkey=~0u;','''   unsigned n=0,bestkey=~0u;uint8_t unique[4],weight[4]={0};
   for(unsigned k=0;k<8;k+=fit_stride){
    uint8_t color=rgb[y*256+x+k];unsigned j=0;while(j<n&&unique[j]!=color)j++;
    if(j==n)unique[n++]=color;weight[j]++;
   }
   unsigned limit=1u<<n;''')
s=s.replace('color_error[rgb[y*256+x+bit*fit_stride]]+bank*16','color_error[unique[bit]]+bank*16').replace('ink[previous][j]+errors[j]','ink[previous][j]+errors[j]*weight[bit]').replace('paper[previous][j]+errors[8+j]','paper[previous][j]+errors[8+j]*weight[bit]');p.write_text(s)
p=Path('firmware/terrain_mesh.inc');s=p.read_text();s=s.replace(' unsigned row=0;float forward=-80;', ''' unsigned row=0;
 /* Entire rows below this bound are behind the near plane for every
  * possible terrain height (8..113), including banked views. */
 float max_dy=sp>=0?113-altitude:8-altitude;
 float forward=fmaxf(-80,(1-max_dy*sp)/cp-4);''')
s=s.replace('float wx=px+dx,wz=pz+dz,h=height(wx,wz),dy=h-altitude;\n   float hx=(height(wx+2,wz)-height(wx-2,wz))*.25f,hz=(height(wx,wz+2)-height(wx,wz-2))*.25f;', 'float wx=px+dx,wz=pz+dz,hx,hz,h=height_gradient(wx,wz,&hx,&hz),dy=h-altitude;')
p.write_text(s)
