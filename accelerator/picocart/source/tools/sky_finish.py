from pathlib import Path
import ast
p=Path('firmware/terrain.c');s=p.read_text();a=s.index('static const uint8_t ramp');a=s.index('=',a)+1;b=s.index(';',a);ramps=ast.literal_eval(s[a:b].replace('{','[').replace('}',']'))
ramps[1][-1]=[6,7,0]
ramps[3]=[[0,1,1],[0,2,1],[1,2,2],[1,3,2],[2,2,2],[1,4,2],[2,3,3],[2,4,3],[3,4,3],[3,5,3],[4,4,3],[4,5,3],[4,6,3],[4,7,3],[5,6,2],[5,7,3]]
blue=[0,3,5,7];ramps[3].sort(key=lambda c:.2126*c[0]+.7152*c[1]+.0722*blue[c[2]])
assert len({tuple(v) for bank in ramps for v in bank})==64
s=s[:a]+'{\n'+',\n'.join('  {'+','.join('{'+','.join(map(str,v))+'}' for v in bank)+'}' for bank in ramps)+'\n }'+s[b:];p.write_text(s)
