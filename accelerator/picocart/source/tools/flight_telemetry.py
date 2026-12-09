from pathlib import Path
p=Path('firmware/coprocessor.h');s=p.read_text().replace('void terrain_palette', 'void terrain_telemetry(float out[6]);\nvoid terrain_palette');p.write_text(s)
p=Path('firmware/terrain.c');s=p.read_text().replace('void terrain_palette', 'void terrain_telemetry(float out[6]){out[0]=roll;out[1]=pitch;out[2]=heading;out[3]=altitude;out[4]=speed;out[5]=height(px,pz);}\nvoid terrain_palette');p.write_text(s)
