from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();anchor='/* Cubic value-noise has partial derivatives';i=s.index(anchor)
s=s[:i]+'''#ifndef CP_LINEAR_TRACE
/* Along a ray, bound noise's second derivative throughout this cell. */
static float ray_noise_curvature(const ray_noise *n){
 float a=n->h10-n->h00,b=n->h01-n->h00,c=n->h11-n->h10-n->h01+n->h00;
 return 6*fmaxf(fabsf(a),fabsf(a+c))*n->rx*n->rx
       +6*fmaxf(fabsf(b),fabsf(b+c))*n->rz*n->rz+4.5f*fabsf(c*n->rx*n->rz);
}
static float ray_noise_slope(const ray_noise *n,float t){
 float a=n->a+n->rx*t,b=n->b+n->rz*t;
 float da=6*a*(1-a)*n->rx,db=6*b*(1-b)*n->rz;
 a=a*a*(3-2*a);b=b*b*(3-2*b);
 float c=n->h11-n->h10-n->h01+n->h00;
 return (n->h10-n->h00+c*b)*da+(n->h01-n->h00+c*a)*db;
}
#endif
''' +s[i:]
s=s.replace('  float t=0,reciprocal=.9f/fmaxf(local,.000001f);','''  float t=0,reciprocal=.9f/fmaxf(local,.000001f);
#ifndef CP_LINEAR_TRACE
  float curvature=0;
#ifdef CP_TRACE_TEST
  if(!trace_fixture)
#endif
  {
   float slope=n[1].bx*fabsf(n[1].rx)+n[1].bz*fabsf(n[1].rz);
   curvature=62*ray_noise_curvature(n)+38*(8*slope*slope+4*ray_noise_curvature(n+1))+5*ray_noise_curvature(n+2);
  }
#endif''')
s=s.replace('   float step=gap*reciprocal,cap=2+at*.025f;\n   if(step>cap)step=cap;', '''   float step=gap*reciprocal;
#ifndef CP_LINEAR_TRACE
#ifdef CP_TRACE_TEST
   if(!trace_fixture)
#endif
   {
    float value=ray_noise_value(n+1,t),ridge=1-fabsf(2*value-1);
    float slope=62*ray_noise_slope(n,t)+(value<.5f?152:-152)*ridge*ray_noise_slope(n+1,t)+5*ray_noise_slope(n+2,t)-ry;
    /* The ridge cusp makes the height derivative jump downward, so
     * this upper quadratic remains conservative across its apex. */
    if(curvature>.0000001f){
     float root=sqrtf(slope*slope+2*curvature*gap);
     float quadratic=slope>=0?2*gap/(root+slope):(root-slope)/curvature;
     if(quadratic*.9f>step)step=quadratic*.9f;
    }else if(slope<=0)step=exit-t;
   }
#endif
''')
p.write_text(s)
