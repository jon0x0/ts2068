"""Render native QL PPMs and TS2068 mode-6 screen captures for review."""
from pathlib import Path
import json,sys
from PIL import Image
r=Path(__file__).resolve().parents[1]
if '--module9' in sys.argv:output=r/'build/ajtaji/module-modern';mode=7
elif '--module7' in sys.argv:output=r/'build/ajtaji/module-legacy';mode=7
elif '--module' in sys.argv:output=r/'build/ajtaji/module-none';mode=2
elif '--unified9' in sys.argv:output=r/'build/ajtaji/unified-modern';mode=7
elif '--unified7' in sys.argv:output=r/'build/ajtaji/unified-legacy';mode=7
elif '--unified' in sys.argv:output=r/'build/ajtaji/unified-none';mode=2
elif '--views7' in sys.argv:output=r/'build/ajtaji/views7';mode=7
elif '--views' in sys.argv:output=r/'build/ajtaji/views';mode=2
elif '--general7' in sys.argv:output=r/'build/ajtaji/general7';mode=7
elif '--general' in sys.argv:output=r/'build/ajtaji/general';mode=2
elif '--push7' in sys.argv:output=r/'build/ajtaji/push7';mode=7
elif '--push' in sys.argv:output=r/'build/ajtaji/push';mode=2
elif '--dirty7' in sys.argv:output=r/'build/ajtaji/dirty7';mode=7
elif '--dirty' in sys.argv:output=r/'build/ajtaji/dirty';mode=2
elif '--resident7' in sys.argv:output=r/'build/ajtaji/resident7';mode=7
elif '--resident' in sys.argv:output=r/'build/ajtaji/resident';mode=2
else:output=r/'build/ql-boot';mode=json.loads((output/'manifest.json').read_text()).get('video_mode',7)
for p in (r/'build').glob('ql-*.ppm'):
    Image.open(p).save(p.with_suffix('.png'))
for p in output.glob('ARM-*.bin'):
    b=p.read_bytes()
    if len(b)!=0x3b00:continue
    width=256 if mode==2 else 512
    im=Image.new('RGB',(width,192));pixels=im.load()
    for y in range(192):
        row=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)
        for x in range(width):
            at=row+x//8 if mode==2 else row+((x>>3)&1)*8192+(x>>4)
            attr=b[8192+row+x//8] if mode==2 else b[((x>>3)&1)*8192+6144+(y//8)*32+(x>>4)]
            colour=(attr&7) if b[at]&(128>>(x&7)) else (attr>>3)&7
            level=255 if attr&64 else 205
            pixels[x,y]=((level if colour&2 else 0),(level if colour&4 else 0),(level if colour&1 else 0))
    im.save(p.with_suffix('.png'))
