from pathlib import Path
import ast,re
p=Path('firmware/terrain.c');s=p.read_text();a=s.index('static const uint8_t ramp');a=s.index('=',a)+1;b=s.index(';',a);ramps=ast.literal_eval(s[a:b].replace('{','[').replace('}',']'))
used={tuple(v) for bank in ramps[:3] for v in bank};blue=[0,3,5,7];sky=[]
for i in range(16):
 t=i/15;target=(1.5+4*t,2.5+4.5*t,5+2*t)
 choices=[(r,g,b) for r in range(8) for g in range(8) for b in range(4) if (r,g,b) not in used and blue[b]>=r and blue[b]>=g-1]
 color=min(choices,key=lambda c:(c[0]-target[0])**2+(c[1]-target[1])**2+(blue[c[2]]-target[2])**2)
 used.add(color);sky.append(color)
ramps[3]=sky
body='\n'+',\n'.join('  {'+','.join('{'+','.join(map(str,v))+'}' for v in bank)+'}' for bank in ramps)+'\n '
s=s[:a]+'{'+body+'}'+s[b:];p.write_text(s)
print('Sky ramp:',sky)
