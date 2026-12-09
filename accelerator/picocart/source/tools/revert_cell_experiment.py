from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text();a=s.index('#ifndef CP_DISABLE_CELL_SKIP');b=s.index('  float t=0,reciprocal=',a);s=s[:a]+s[b:];p.write_text(s)
