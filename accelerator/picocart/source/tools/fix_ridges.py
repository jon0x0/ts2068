from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();a=s.index('  int sky=shade_level');b=s.index('  for(unsigned yy=0;yy<stride;yy++)for(unsigned xx=0;',a);sample=s[a:b];sample=sample.replace('  uint8_t color=', '  *hit=0;\n  uint8_t color=',1).replace('if(altitude+ry*d<=h){','if(altitude+ry*d<=h){\n    *hit=1;',1).replace('refine<4','refine<8');# Limit coarse marching near terrain to avoid hopping across narrow crests.
sample=sample.replace('for(float d=first;d<650;previous=d,d+=2+d*.025f){','float step=2;\n  for(float d=first;d<650;previous=d,d+=step){').replace('float wx=px+rx*d,wz=pz+rz*d,h=height(wx,wz);','float wx=px+rx*d,wz=pz+rz*d,h=height(wx,wz);\n   float gap=altitude+ry*d-h;\n   step=gap<30?2:2+d*.025f;');sample += '  return color;\n';helper='static uint8_t sample_ray(float rx,float ry,float rz,unsigned x,unsigned y,unsigned stride,int *hit){\n'+sample+'}\n';s=s[:a]+'''  int surface;uint8_t color=sample_ray(rx,ry,rz,x,y,stride,&surface);
  block_hit[(y/stride)*(256/stride)+x/stride]=surface;
'''+s[b:];s=s.replace('rgb[(y+yy)*256+x+xx]=color;', '{rgb[(y+yy)*256+x+xx]=color;hit[(y+yy)*256+x+xx]=surface;}');s=s.replace('#ifdef CP_DIAGNOSTIC\nuint8_t terrain_debug_rgb', helper+'#ifdef CP_DIAGNOSTIC\nuint8_t terrain_debug_hit[256*192];\nuint8_t terrain_debug_rgb',1);s=s.replace('static uint8_t rgb[256*192];','static uint8_t rgb[256*192],hit[256*192],block_hit[128*96];');point=s.index('#ifdef CP_DIAGNOSTIC\n memcpy');s=s[:point]+''' /* Full display-resolution geometry only along silhouette blocks. Keep
  * classification separate so refinement cannot spread while scanning. */
 unsigned columns=256/stride,rows=192/stride;
 for(unsigned by=0;by<rows;by++)for(unsigned bx=0;bx<columns;bx++){
  unsigned v=block_hit[by*columns+bx];int edge=0;
  for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
   int nx=(int)bx+dx,ny=(int)by+dy;
   if(nx>=0&&ny>=0&&nx<(int)columns&&ny<(int)rows&&block_hit[ny*columns+nx]!=v)edge=1;
  }
  if(!edge)continue;
  for(unsigned yy=0;yy<stride;yy++)for(unsigned xx=0;xx<stride;xx++){
   unsigned x=bx*stride+xx,y=by*stride+yy;float u=((float)x+.5f-128)/140,w=((float)y+.5f-96)/145;
   int surface;rgb[y*256+x]=sample_ray(fx+rightx*u-upx*w,fy+righty*u-upy*w,fz+rightz*u-upz*w,x,y,1,&surface);
   hit[y*256+x]=surface;
  }
 }
''' +s[point:];s=s.replace('memcpy(terrain_debug_rgb,rgb,sizeof rgb);','memcpy(terrain_debug_rgb,rgb,sizeof rgb);\n memcpy(terrain_debug_hit,hit,sizeof hit);');s=s.replace('for(unsigned y=0;y<192;y+=stride)for(unsigned x=0;x<256;x+=8){','''for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x+=8){
  if(y && !memcmp(rgb+y*256+x,rgb+(y-1)*256+x,8) && !memcmp(hit+y*256+x,hit+(y-1)*256+x,8)){
   unsigned o=off(x,y),previous=off(x,y-1);frame[o]=frame[previous];frame[6144+o]=frame[6144+previous];continue;
  }
  unsigned count=0;for(unsigned k=0;k<8;k++)count+=hit[y*256+x+k];
  int boundary=count!=0&&count!=8;''');a=s.index('   unsigned err=0,mask=0;');b=s.index('  }\n  for(unsigned yy=',a);s=s[:a]+'''   unsigned err=0,mask=0,reverse=0;
   for(unsigned k=0;k<8;k++){uint8_t c=rgb[y*256+x+k];unsigned di=color_error[c][b*16+i],dp=color_error[c][b*16+8+p];
    if(boundary){unsigned land=hit[y*256+x+k];err+=land?di:dp;reverse+=land?dp:di;mask=(mask<<1)|land;}
    else{err+=di<dp?di:dp;mask=(mask<<1)|(di<dp);}
   }
   if(boundary&&reverse<err){err=reverse;mask^=255;}
   if(err<best){best=err;bestbank=b;besti=i;bestp=p;bits=mask;}
''' +s[b:];s=s.replace('for(unsigned yy=0;yy<stride;yy++){unsigned o=off(x,y+yy);frame[o]=bits;frame[6144+o]=(bestbank<<6)|(bestp<<3)|besti;}', 'unsigned o=off(x,y);frame[o]=bits;frame[6144+o]=(bestbank<<6)|(bestp<<3)|besti;');p.write_text(s)
