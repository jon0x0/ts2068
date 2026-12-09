from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();s=s.replace('if(gap<=.002f)','if(gap<=fmaxf(.002f,at*.00035f))');s=s.replace('float step=gap*reciprocal,cap=2+at*.025f;\n   if(step>cap)step=cap;','float step=gap*reciprocal;');p.write_text(s)
