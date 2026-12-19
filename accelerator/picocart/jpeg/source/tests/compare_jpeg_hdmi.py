"""Compare fast HDMI quantization with the retained exhaustive reference."""
import hashlib,json,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
 out=ROOT/'build/image-viewer/hdmi-optimization';out.mkdir(exist_ok=True)
 for name,extra in [('fast',[]),('reference',['-DJI_REFERENCE_HDMI'])]:
  subprocess.run(['gcc','-std=c99','-O2','-w',*extra,'-Imodules','-Ithird_party/tjpgd','tools/jpeg_image_bench.c','modules/jpeg_image.c','third_party/tjpgd/tjpgd.c','-lm','-o',str(out/name)],cwd=ROOT,check=True)
 records=[]
 for index,file in enumerate(sorted((ROOT/'build/jpgview-ready/TAP/jpgview').glob('*.jpg'))):
  data=[];times=[]
  for name in ['fast','reference']:
   prefix=out/f'{index:02d}-{name}'
   timing=json.loads(subprocess.check_output([str(out/name),str(file),'2',str(prefix)],text=True));times.append(timing['convert_ms'])
   data.append(prefix.with_suffix('.bin').read_bytes())
  differences=sum(a!=b for a,b in zip(*data));assert differences==0,(file.name,differences)
  records.append(dict(file=file.name,different_bytes=differences,fast_ms=times[0],reference_ms=times[1]))
 report=dict(images=len(records),all_byte_identical=True,hardware_tested=False,results=records)
 (out/'comparison.json').write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps(dict(images=len(records),all_byte_identical=True,desktop_speedup=sum(r['reference_ms'] for r in records)/sum(r['fast_ms'] for r in records))))
if __name__=='__main__':main()
