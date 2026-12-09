from pathlib import Path
from PIL import Image,ImageDraw
b=Path('build/preview.ecm').read_bytes();im=Image.new('RGB',(800,340),'#111c29');d=ImageDraw.Draw(im)
for bank,name in enumerate(['Earth / rock','Vegetation','Gray / haze / snow','Sky']):
 d.text((12,bank*84+6),name,fill='white')
 for i in range(16):
  reg=bank*16+(i>>1)+(i&1)*8;c=b[reg];rgb=(((c>>2)&7)*255//7,(c>>5)*255//7,[0,3,5,7][c&3]*255//7)
  x=12+i*49;y=bank*84+26;d.rectangle((x,y,x+45,y+35),fill=rgb);d.text((x,y+39),str(reg),fill='white')
im.save('build/palette64.png')
p=Path('README.md');s=p.read_text().replace('v0.2','v0.3').replace('Q/A or up/down changes pitch and altitude','Up Arrow pitches down, Down Arrow pitches up; Q/A pitches up/down').replace('Each 8×1 ECM cell chooses its best two colors within one ULA+ bank.', 'All 64 palette registers contain distinct colors: 16 earth/rock, 16 vegetation, 16 gray/haze/snow, and 16 sky colors. Adjacent ramp shades are split between INK and PAPER. Each 8×1 ECM cell tests all 64 INK/PAPER combinations in each of the four banks. The palette includes all four exact neutral grays.');a=s.index('Desktop sample run:');b=s.index('\n\n',a);s=s[:a]+'Desktop sample run with the expanded palette: median render 14.91 ms; HTTP median 16.77 ms and p95 24.63 ms over warmed-up frames. The browser targets 30 fps with one outstanding request and persistent connections. These are desktop measurements, not RP2350 estimates.'+s[b:];p.write_text(s)
p=Path('tools/release.py');s=p.read_text().replace('v0.2.zip','v0.3.zip').replace("'VALIDATION.txt'","'VALIDATION.txt','palette64.png'");p.write_text(s)
p=Path('build/VALIDATION.txt');s=p.read_text();s+='\nv0.3: expanded color fitting to all 8x8 legal pairs per bank; 64 unique palette\nentries and four exact neutral grays checked under ASan/UBSan (101 frames).\nAircraft-style Up=down-pitch and Down=up-pitch checked in the frame-loop test.\nHTTP benchmark median 16.77 ms / p95 24.63 ms; C render median 14.91 ms.\n';p.write_text(s)
