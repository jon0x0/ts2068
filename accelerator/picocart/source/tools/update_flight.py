from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text().replace('pitch,speed;','pitch,speed,roll;').replace('static uint8_t pal[64];','static uint8_t pal[64],color_error[256][32];').replace('pitch=0;speed=24;','pitch=0;speed=24;roll=0;');s=s.replace(' heading+=((!!(k&2))-(!!(k&1)))*t*.7f;', ''' float target=((!!(k&2))-(!!(k&1)))*.85f;
 roll+=(target-roll)*(1-expf(-3*t));
 heading+=10*t*tanf(roll)/speed;''').replace('px+=sinf(heading)*speed*t;pz+=cosf(heading)*speed*t;altitude+=pitch*speed*t;', 'px+=sinf(heading)*cosf(pitch)*speed*t;pz+=cosf(heading)*cosf(pitch)*speed*t;altitude+=sinf(pitch)*speed*t;');s=s.replace(' }memcpy(out,pal,64);',''' }
 for(unsigned c=0;c<256;c++)for(unsigned b=0;b<4;b++)for(unsigned i=0;i<8;i++){
  int v=pal[b*16+i],r=((c>>2)&7)-((v>>2)&7),g=(c>>5)-(v>>5),bl=(c&3)-(v&3);
  color_error[c][b*8+i]=r*r+g*g+bl*bl*4;
 }
 memcpy(out,pal,64);''');start=s.index('static int distance_color');end=s.index('void terrain_render',start);s=s[:start]+s[end:];s=s.replace('float cs=cosf(heading),sn=sinf(heading);','''float cs=cosf(heading),sn=sinf(heading),cp=cosf(pitch),sp=sinf(pitch),cr=cosf(roll),sr=sinf(roll);
 float fx=sn*cp,fy=sp,fz=cs*cp;
 float rightx=cs*cr+sn*sp*sr,righty=-cp*sr,rightz=-sn*cr+cs*sp*sr;
 float upx=cs*sr-sn*sp*cr,upy=cp*cr,upz=-sn*sr-cs*sp*cr;''');s=s.replace('float lateral=((float)x-128)/140,vertical=((float)y-86)/145+pitch;\n  float rx=sn+cs*lateral,rz=cs-sn*lateral;\n  uint8_t color=pal[48+(y*7/192)];','''float lateral=((float)x+stride*.5f-128)/140,vertical=((float)y+stride*.5f-96)/145;
  float rx=fx+rightx*lateral-upx*vertical,ry=fy+righty*lateral-upy*vertical,rz=fz+rightz*lateral-upz*vertical;
  int sky=(int)(4-ry*3);if(sky<0)sky=0;if(sky>7)sky=7;
  uint8_t color=pal[48+sky];''').replace('altitude-vertical*d<=h','altitude+ry*d<=h');s=s.replace('for(unsigned y=0;y<192;y++)for(unsigned x=0;x<256;x+=8)', 'for(unsigned y=0;y<192;y+=stride)for(unsigned x=0;x<256;x+=8)');s=s.replace('for(unsigned k=0;k<8;k++){uint8_t c=rgb[y*256+x+k];int di=distance_color(c,pal[b*16+i]),dp=distance_color(c,pal[b*16+p]);\n    err+=di<dp?di:dp;mask=(mask<<1)|(di<dp);}', '''for(unsigned k=0;k<8;k+=stride){uint8_t c=rgb[y*256+x+k];int di=color_error[c][b*8+i],dp=color_error[c][b*8+p];
    err+=di<dp?di:dp;mask=(mask<<stride)|(di<dp?((1u<<stride)-1):0);}''');s=s.replace('unsigned o=off(x,y);frame[o]=bits;frame[6144+o]=(bestbank<<6)|(bestp<<3)|besti;', 'for(unsigned yy=0;yy<stride;yy++){unsigned o=off(x,y+yy);frame[o]=bits;frame[6144+o]=(bestbank<<6)|(bestp<<3)|besti;}');p.write_text(s)
p=Path('emulator/serve.py');s=p.read_text().replace('class Handler(BaseHTTPRequestHandler):','class Handler(BaseHTTPRequestHandler):\n    protocol_version="HTTP/1.1"').replace("self.send_header('Content-Type','text/html');", "self.send_header('Cache-Control','no-store');self.send_header('Content-Type','text/html');");p.write_text(s)
