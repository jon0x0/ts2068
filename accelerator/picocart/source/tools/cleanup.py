from pathlib import Path
p=Path('firmware/terrain.c');s=p.read_text().replace('if(pitch<','\n if(pitch<').replace('if(speed>','\n if(speed>');p.write_text(s)
