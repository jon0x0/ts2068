"""Compare legal ECM palette fitting against FFmpeg-decoded pixels."""
import json,math,subprocess,sys
from pathlib import Path
import numpy as np
from PIL import Image
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from build_picocart_video import linux,unix
def render(data):
 pal=np.frombuffer(data[:64],np.uint8).astype(np.int32)
 colors=np.stack((((pal>>2)&7)*255//7,(pal>>5)*255//7,(pal&3)*85),axis=1).astype(np.uint8)
 raw=np.frombuffer(data[64:],np.uint8).reshape(-1,12288).copy()
 y=np.arange(192);rows=(((y&192)<<5)|((y&7)<<8)|((y&56)<<2))[:,None]+np.arange(32)
 bits=np.unpackbits(raw[:,rows],axis=2);attrs=np.repeat(raw[:,6144+rows],8,axis=2)
 index=(attrs>>6)*16+np.where(bits,attrs&7,8+((attrs>>3)&7))
 return colors[index]
def main():
 result=[]
 for name in sys.argv[1:]:
  d=Path(name).resolve();m=json.loads((d/'manifest.json').read_text());w,h=m['width'],m['height']
  decoded=subprocess.check_output(['ffmpeg','-v','error','-i',str(d/'movie.h264'),'-pix_fmt','rgb24','-f','rawvideo','-'])
  target=np.frombuffer(decoded,np.uint8).reshape(-1,h,w,3)
  if (w,h)==(256,96):target=np.repeat(target,2,axis=1)
  samples=subprocess.check_output(['ffmpeg','-v','error','-i',str(d/'movie.h264'),'-vf','fps=1:start_time=0','-frames:v','64','-pix_fmt','rgb24','-f','rawvideo','-'])
  im=Image.frombytes('RGB',(w,len(samples)//(w*3)),samples);values=im.quantize(colors=16,method=Image.Quantize.MEDIANCUT).getpalette()[:48]
  p=[(round(g*7/255)<<5)|(round(r*7/255)<<2)|round(b*3/255) for r,g,b in zip(values[::3],values[1::3],values[2::3])]
  p.sort(key=lambda c:(c>>5)*2+((c>>2)&7)+(c&3)*7/3)
  old=bytes(p[i] for bit in range(4) for side in range(2) for i in range(16) if bool(i&(1<<bit))==bool(side))
  (d/'palette-v02.bin').write_bytes(old)
  subprocess.run(unix([linux(ROOT/'build/video-v03-bench/test-native'),linux(d/'movie.pcv'),linux(d/'palette-v02.bin'),linux(d/'preview-v02-palette.ecm')]),check=True)
  new=render((d/'preview.ecm').read_bytes());prior=render((d/'preview-v02-palette.ecm').read_bytes())
  # Only active image pixels: otherwise the black letterbox inflates PSNR.
  mask=np.max(target,axis=3)>16;mask[:,0,:]=False
  def quality(picture):
   diff=picture.astype(np.float32)-target.astype(np.float32);mse=float(np.mean((diff*diff)[mask]));return {'mse':mse,'psnr_db':10*math.log10(255*255/mse)}
  row={'profile':d.name,'old_palette_unique':len(set(old)),'new_palette_unique':len(set((d/'palette.bin').read_bytes())),'old_palette':quality(prior),'new_palette':quality(new)}
  Image.fromarray(new[len(new)//2]).resize((768,576),Image.Resampling.NEAREST).save(d/'preview-optimized.png')
  result.append(row)
 print(json.dumps(result,indent=2));(ROOT/'build/video-v03-bench/palette-quality.json').write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
