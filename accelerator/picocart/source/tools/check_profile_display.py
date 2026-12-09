from pathlib import Path
p=Path('tests/test_profile_hud.py');s=p.read_text();s+='''
digits=[(14,17,19,21,25,17,14),(4,12,4,4,4,4,14),(14,17,1,2,4,8,31),(30,1,1,14,1,1,30),(2,6,10,18,31,2,2),(31,16,16,30,1,1,30),(14,16,16,30,17,17,14),(31,1,2,4,8,8,8),(14,17,17,14,17,17,14),(14,17,17,15,1,1,14)]
values=[]
for field in range(4):
 value=0
 for column in range(2,6):
  glyph=tuple(b[row*256+field*8+column]>>2 for row in range(7))
  value=value*10+digits.index(glyph)
 values.append(value)
assert abs(values[0]-sum(values[1:]))<=2
print('Readable HUD R/B/E/F milliseconds:',values)
''';p.write_text(s)
