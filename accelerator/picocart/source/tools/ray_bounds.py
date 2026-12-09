from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text().replace('float previous=0;\n  for(float d=3;d<650;previous=d,d+=2+d*.025f){','''/* No terrain exceeds 113 units. Skip empty sky and the portion of
   * downward rays above that bound before evaluating procedural noise. */
  float first=3;
  if(altitude>113){
   if(ry>=0)first=651;
   else {float bound=(altitude-113)/(-ry);if(bound>first)first=bound;}
  }
  float previous=first>3?first-2:0;
  for(float d=first;d<650;previous=d,d+=2+d*.025f){''');p.write_text(s)
