"""Verify menu TAP framing and archive checksums without hardware."""
import hashlib,json,struct,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
with zipfile.ZipFile(ROOT/'build/PicoCart-JPEG-Viewer-v0.6.zip') as archive:
 assert archive.testzip() is None
 rows=archive.read('SHA256SUMS.txt').decode().splitlines()
 for row in rows:assert hashlib.sha256(archive.read(row[66:])).hexdigest()==row[:64]
 menus=[name for name in archive.namelist() if name.endswith('/MENU.TAP')]
 assert len(menus)==1
 singles=[name for name in archive.namelist() if name.endswith('/JPGVIEW.TAP')]
 assert len(singles)==1
 blocks=0
 for name in menus+singles:
  data=archive.read(name);offset=0
  while offset<len(data):
   size=struct.unpack_from('<H',data,offset)[0];offset+=2
   block=data[offset:offset+size];offset+=size;checksum=0
   for byte in block:checksum^=byte
   assert len(block)==size and checksum==0
   blocks+=1
  assert offset==len(data)
 previous=ROOT/'build/PicoCart-JPEG-Viewer-v0.1.zip'
 if previous.exists():
  with zipfile.ZipFile(previous) as old:assert old.read('PICOCART/PicoCart JPEG.dck')==archive.read('PICOCART/PicoCart JPEG.dck')
 print(json.dumps(dict(files_verified=len(rows),menu_launchers=len(menus),tap_blocks=blocks)))
