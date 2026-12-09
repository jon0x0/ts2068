from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text().replace('return 8+noise(x*.025f,z*.025f)*65+noise(x*.08f,z*.08f)*12;', '''float broad=noise(x*.007f,z*.007f);
 float ridge=1-fabsf(2*noise(x*.016f+31,z*.016f-17)-1);
 return 8+broad*62+ridge*ridge*38+noise(x*.045f,z*.045f)*5;''').replace('altitude=100','altitude=125');s=s.replace('if(b==0){r=i;g=(i*5)/7;bl=i/3;}', 'if(b==0){r=2+i*5/7;g=1+i*5/7;bl=i*2/7;}').replace('else if(b==1){r=i/2;g=i;bl=i/4;}', 'else if(b==1){r=1+i*4/7;g=1+i*5/7;bl=i*2/7;}').replace('else if(b==2){r=i/2;g=i*5/7;bl=i*3/7;}', 'else if(b==2){r=2+i*5/7;g=2+i*5/7;bl=1+i*2/7;}');s=s.replace('static unsigned off(', '''static const uint8_t bayer[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
static int shade_level(float value,unsigned x,unsigned y,unsigned stride){
 float threshold=(bayer[((y/stride)&3)*4+((x/stride)&3)]+.5f)/16;
 int i=(int)floorf(value+threshold);return i<0?0:(i>7?7:i);
}
static unsigned off(''');s=s.replace('int sky=(int)(4-ry*3);if(sky<0)sky=0;if(sky>7)sky=7;', 'int sky=shade_level(5-ry*3,x,y,stride);');s=s.replace('for(float d=3;d<420;d+=2+d*.035f){','float previous=0;\n  for(float d=3;d<650;previous=d,d+=2+d*.025f){');s=s.replace('float dx=height(wx+1,wz)-h,dz=height(wx,wz+1)-h;','''/* Refine the first intersection to prevent distant surfaces popping
     * between coarse ray steps. Broad central normals soften highlights. */
    float lo=previous,hi=d;
    for(int refine=0;refine<4;refine++){float mid=(lo+hi)*.5f;
     if(altitude+ry*mid<=height(px+rx*mid,pz+rz*mid))hi=mid;else lo=mid;}
    d=hi;wx=px+rx*d;wz=pz+rz*d;h=height(wx,wz);
    float dx=(height(wx+2,wz)-height(wx-2,wz))*.25f,dz=(height(wx,wz+2)-height(wx,wz-2))*.25f;''');s=s.replace('float light=(.7f-.4f*dx-.3f*dz)/sqrtf(1+dx*dx+dz*dz);\n    int shade=(int)(2+light*5);if(shade<0)shade=0;if(shade>7)shade=7;\n    int bank=d>220?2:(h>53?0:1);', '''float light=(.8f-.5f*dx-.35f*dz)/sqrtf(1+dx*dx+dz*dz);
    float level=1.5f+light*4.5f;
    int bank=h>88?2:((h>68||dx*dx+dz*dz>.65f)?0:1);
    if(d>330){bank=2;level=3+(level-3)*(650-d)/320;}
    int shade=shade_level(level,x,y,stride);''');p.write_text(s)
