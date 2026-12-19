"""Make optional small baseline JPEG copies for faster live TSPico loading.

Originals are untouched. EXIF orientation is applied before metadata is removed.
512x384 retains the horizontal detail useful to HDMI's half-width pixels.
"""
import argparse,hashlib,io,json
from pathlib import Path
from PIL import Image,ImageOps
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('source',type=Path);p.add_argument('output',type=Path)
 p.add_argument('--also-source',type=Path,action='append',default=[],help='Additional directory or JPEG; repeat as needed. Directories are never searched recursively.')
 p.add_argument('--size',default='512x384',help='Maximum width x height, preserving aspect ratio (default: 512x384)')
 p.add_argument('--rename-collisions',action='store_true',help='Suffix duplicate basenames instead of rejecting them')
 p.add_argument('--max-bytes',type=int,default=0,help='Optionally reduce JPEG quality to fit this byte limit; 60000 keeps TSPico native transfers below 64 KiB')
 p.add_argument('--quality',type=int,default=85);a=p.parse_args()
 if not 1<=a.quality<=95:p.error('quality must be 1..95')
 if a.max_bytes and a.max_bytes<1024:p.error('max-bytes must be zero or at least 1024')
 try:
  bounds=tuple(map(int,a.size.lower().split('x')))
  if len(bounds)!=2 or not all(1<=v<=8192 for v in bounds):raise ValueError()
 except ValueError:p.error('size must be WIDTHxHEIGHT with dimensions 1..8192')
 files=[];seen=set()
 for source in [a.source,*a.also_source]:
  if not source.exists():p.error('Source does not exist: '+str(source))
  candidates=sorted((f for f in source.iterdir() if f.is_file() and f.suffix.lower() in ('.jpg','.jpeg')),key=lambda f:f.name.casefold()) if source.is_dir() else [source]
  for f in candidates:
   identity=str(f.resolve()).casefold()
   if identity not in seen:seen.add(identity);files.append(f)
 if not files:p.error('No JPEG images in the supplied sources')
 report=[];names=set();jobs=[]
 for f in files:
  name=f.stem+'.jpg';suffix=2
  while name.casefold() in names and a.rename_collisions:
   name=f'{f.stem}-{suffix}.jpg';suffix+=1
  target=a.output/name
  if name.casefold() in names or target.exists():p.error('Destination exists or duplicate basename: '+str(target))
  if target.resolve()==f.resolve():p.error('Output must differ from source')
  names.add(name.casefold());jobs.append((f,target))
 a.output.mkdir(parents=True,exist_ok=True)
 for f,target in jobs:
  before=hashlib.sha256(f.read_bytes()).hexdigest()
  with Image.open(f) as source:
   image=ImageOps.exif_transpose(source).convert('RGB');original=image.size
   image.thumbnail(bounds,Image.Resampling.LANCZOS)
   quality=a.quality
   while True:
    encoded=io.BytesIO();image.save(encoded,format='JPEG',quality=quality,progressive=False,optimize=True,subsampling=0)
    if not a.max_bytes or encoded.tell()<=a.max_bytes:break
    if quality==1:p.error('Image cannot fit max-bytes at the requested dimensions: '+str(f))
    quality=max(1,quality-5)
   target.write_bytes(encoded.getvalue())
  assert hashlib.sha256(f.read_bytes()).hexdigest()==before,'Source changed during conversion'
  with Image.open(target) as check:
   check.load();assert check.format=='JPEG' and not check.info.get('progressive') and check.mode=='RGB'
   assert check.width<=bounds[0] and check.height<=bounds[1]
  report.append(dict(source=str(f.resolve()),output=str(target.resolve()),source_size=original,size=image.size,quality=quality,bytes=target.stat().st_size,source_sha256=before,sha256=hashlib.sha256(target.read_bytes()).hexdigest()))
 (a.output/'preparation.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
if __name__=='__main__':main()
