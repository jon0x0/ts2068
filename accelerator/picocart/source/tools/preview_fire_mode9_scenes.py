"""Decode native fixture pixels at the display aspect ratio, without repainting."""
from pathlib import Path
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[1]
NAMES=['Standard','Original photograph','Generated castle','Stone and snow','Festive']
sheet=Image.new('RGB',(1152,650),(18,18,20));draw=ImageDraw.Draw(sheet)
for scene,name in enumerate(NAMES):
    data=(ROOT/f'build/fire9-1-{scene}-1.bin').read_bytes()
    count=int.from_bytes(data[4:6],'little');raw=data[8+count*12288:]
    assert len(raw)==98304
    colours=bytes(c for v in raw for c in ((v>>2&7)*255//7,(v>>5)*255//7,(v&3)*255//3))
    image=Image.frombytes('RGB',(512,192),colours)
    full=image.resize((768,576),Image.Resampling.NEAREST)
    full.save(ROOT/f'build/fireplace-mode9-scene-{scene}.png')
    x=(scene%3)*384;y=(scene//3)*325
    sheet.paste(image.resize((384,288),Image.Resampling.NEAREST),(x,y+25))
    draw.text((x+12,y+8),name,fill=(235,235,240))
draw.text((780,365),'256-colour scene redesign\nNative renderer output\nStatic surrounds; moving fire/snow',fill=(215,215,220),spacing=9)
sheet.save(ROOT/'build/fireplace-mode9-scenes.png')
