"""Build checked TAP-player templates for the shared video service."""
import json,re,subprocess,sys,shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import build_picocart_video as video
from tapio import symbols
ASSETS=ROOT/'web/picocart-video/dist/assets'
WORK=ROOT/'build/browser-video-templates'
PASMO=ROOT.parent/'PasmoAssembler/pasmo-0.5.5/pasmo'

def main():
 ASSETS.mkdir(parents=True,exist_ok=True);WORK.mkdir(parents=True,exist_ok=True)
 meta={'format':2,'profiles':{},'services':'PicoCart Video Services'}
 for width,height,mode in [(w,h,m) for m in ['ecm','ecm-standard'] for w,h in [(128,96),(176,144),(256,96),(256,192)]]+[(256,96,'hdmi256'),(256,192,'hdmi256')]:
  video.OUTPUT_MODE=mode
  profile=f'{width}x{height}'+('-'+mode if mode!='ecm' else '');video.WIDTH,video.HEIGHT=width,height
  pm={'width':width,'height':height,'players':{}};jobs=[]
  for length in range(1,9):
   out=WORK/f'{profile}-{length}';out.mkdir(exist_ok=True)
   video.assemble(out,257,0x3344,10,'Z'*length,str(PASMO))
   source=(out/'player.asm').read_text()
   originals={'VIDEO_PAGES':257,'VIDEO_FRAMES':0x3344,'VIDEO_TICKS':6,'VIDEO_PROGRESS_STEP':9,'VIDEO_FRAME_MS':100}
   alternatives={'VIDEO_PAGES':0x2233,'VIDEO_FRAMES':0x5566,'VIDEO_TICKS':7,'VIDEO_PROGRESS_STEP':0x2233,'VIDEO_FRAME_MS':0x2233}
   for name,value in alternatives.items():
    text=re.sub(rf'(?m)^{name} equ \d+$',f'{name} equ {value}',source)
    asm=out/f'{name}.asm';asm.write_bytes(text.encode())
    jobs.append((asm,out/f'{name}.bin',name,originals[name],value,out))
  script=WORK/f'assemble-{profile}.sh'
  script.write_bytes(('set -eu\n'+'\n'.join(' '.join("'"+str(x).replace("'","'\\''")+"'" for x in [video.linux(PASMO),video.linux(src),video.linux(dest)]) for src,dest,*_ in jobs)+'\n').encode())
  subprocess.run(video.unix(['bash',video.linux(script)]),cwd=ROOT,check=True,stdout=subprocess.DEVNULL)
  for length in range(1,9):
   out=WORK/f'{profile}-{length}';base=(out/'player.bin').read_bytes();sy=symbols(out/'player.sym');patches={}
   title=sy['clip_title']-0xc000
   for src,dest,name,original,alternative,parent in jobs:
    if parent!=out:continue
    changed=bytearray(dest.read_bytes());changed[title:title+32]=base[title:title+32];assert len(changed)==len(base)
    locations=[]
    for i,(a,b) in enumerate(zip(base,changed)):
     if a==b:continue
     shifts=[s for s in (0,8) if a==(original>>s)&255 and b==(alternative>>s)&255]
     assert len(shifts)==1,(name,i,a,b)
     locations.append([i,shifts[0]])
    assert locations,name;patches[name]=locations
   needle=('tpi:cd /'+'Z'*length).encode();assert base.count(needle)==1
   filename=f'player-{profile}-{length}.bin';(ASSETS/filename).write_bytes(base)
   pm['players'][str(length)]={'file':filename,'patches':patches,'directory_offset':base.index(needle)+8,'run':sy['run'],'palette_offset':sy['clip_palette']-0xc000,'title_offset':title}
  meta['profiles'][profile]=pm
 (ASSETS/'templates.json').write_bytes((json.dumps(meta,indent=2)+'\n').encode())
 shutil.copyfile(ROOT/'build/PicoCart-Video-Services-v0.4.zip',ASSETS/'PicoCart-Video-Services-v0.4.zip')
 shutil.copyfile(ROOT/'build/picocart-video-runtime-experimental.uf2',ASSETS/'picocart-video-runtime-experimental.uf2')
 print('Shared-service browser templates:',ASSETS)

if __name__=='__main__':main()
