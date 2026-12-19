"""Build preconverted JPEG slideshow TAPs and measure the native conversion core.

This is the MegaBank prestaging demo, not the live TSPico JPEG directory client.
No attached hardware or SD card is modified.
"""
import argparse,json,math,struct,subprocess,sys,time
from pathlib import Path
from PIL import Image,ImageDraw
from tapio import basic,num,symbols,tape
from build_picocart_video import linux,unix
ROOT=Path(__file__).resolve().parents[1]
MODES={'ecm':0,'ulaplus':1,'hdmi':2}

def compile_pages(images,hdmi,sy):
 rows=7 if hdmi else 56;result=bytearray()
 for raw,palette in images:
  for top in range(0,192,rows):
   page=bytearray(palette)
   for y in range(top,min(192,top+rows)):
    if hdmi:
     # Set the HDMI memory window without touching the fake stack.
     page+=bytes([0x01,0x3b,0xbf,0x3e,0x52,0xed,0x79,0x06,0xff,0x3e,y//32+1,0xed,0x79])
     page+=b'\x31'+struct.pack('<H',(y%32+1)*512)
     row=raw[y*512:(y+1)*512]
     for x in range(510,-1,-2):page+=bytes([0x21,row[x],row[x+1],0xe5])
    else:
     at=0x4000+((y&192)<<5)+((y&7)<<8)+((y&56)<<2)
     for plane in range(2):
      page+=b'\x31'+struct.pack('<H',at+plane*8192+32)
      row=raw[y*64+plane*32:y*64+plane*32+32]
      for x in range(30,-1,-2):page+=bytes([0x21,row[x],row[x+1],0xe5])
    target=sy['frame_ready'] if y==191 else sy['page_done'] if y==min(191,top+rows-1) else 0xa000+len(page)+3
    page+=b'\xc3'+struct.pack('<H',target)
   if len(page)>8192:raise ValueError('Compiled page overflow')
   result+=page.ljust(8192,b'\0')
 return bytes(result)

def assemble(out,mode,count,pages):
 backend=(ROOT/'host/megavideo_ecm.asm').read_text()
 probe=backend[backend.index('probe:'):backend.index('; Input: 58 rows')]
 if mode!=2:
  start=probe.index('    ld a,052h\n');end=probe.index('    ; The bulk reader',start);probe=probe[:start]+probe[end:]
  start=probe.index('    ld a,050h\n');end=probe.index('    ld hl,0\n',start);probe=probe[:start]+probe[end:]
 mapping=backend[backend.index('map_page:'):backend.index('bank_base:')]
 mapping=mapping.replace('map_page:\n','map_page:\n    call park_cartridge\n',1)
 start=mapping.index('unmap:');end=mapping.index('mb_read:',start)
 mapping=mapping[:start]+mapping[start:end].replace('    ret\n','    jp resume_cartridge\n',1)+mapping[end:]
 video=(ROOT/'host/picocart_video.asm').read_text()
 mapping+=video[video.index('park_cartridge:'):video.index('; LOAD_TPI only accepts')]
 mapping+='cart_parked: db 0\n'
 reader=(ROOT/'host/megavideo_ecm_tape.inc').read_text().replace('3712','8192')
 reader=reader.replace('    ld a,l\n    and 7\n    call z,mount_part','''    ld de,7
part_remainder:
    or a
    sbc hl,de
    jr nc,part_remainder
    add hl,de
    ld a,l
    or a
    ld hl,(load_page)
    call z,mount_part''',1)
 reader=reader.replace('    srl h\n    rr l\n'*3+'    ld a,l\n','''    ld de,7
    ld b,0
part_quotient:
    or a
    sbc hl,de
    jr c,part_divided
    inc b
    jr part_quotient
part_divided:
    ld a,b
''',1)
 reader=reader.replace('ld a,025h             ; current ROM identity, matching native commands','ld a,(101)            ; installed ROM identity')
 constants=f'IMAGE_COUNT equ {count}\nIMAGE_HDMI equ {int(mode==2)}\nIMAGE_MODE equ {9 if mode==2 else 2 if mode==1 else 0}\nIMAGE_ULA equ {int(mode!=0)}\n'
 text=constants+(ROOT/'host/image_viewer.asm').read_text()+probe+mapping+reader+'\nbank_base: db 1\nversion: db 0\nload_page: dw 0\ncompile_y: dw 0\nend\n'
 (out/'player.asm').write_text(text)
 pasmo=ROOT.parent/'PasmoAssembler/pasmo-0.5.5/pasmo'
 subprocess.run(unix([linux(pasmo),linux(out/'player.asm'),linux(out/'player.bin'),linux(out/'player.sym')]),cwd=ROOT,check=True)
 code=(out/'player.bin').read_bytes()
 if len(code)>8192:raise ValueError('Player overlaps data mapping')
 return symbols(out/'player.sym'),code

def launcher(code,sy,pages,directory,control):
 n=num;usr=lambda label:b'\xc0 '+n(sy[label])
 lines=[(10,b'\xfd '+n(32767)),(20,b'\xef ""\xaf'),(30,b'\xf1 r='+usr('probe')),
 (40,b'\xfa r\xc9'+n(0)+b'\xcb \xf5 "CHECK FAILED: ";r:\xe2'),
 (50,b'\xfb:\xf5 "PICOCART JPEG / MEGABANK DEMO"'),
 (60,b'\xf5 "REPLACES ";'+n(pages*8)+b';" KB OF MEGABANK SRAM"'),
 (70,b'\xf5 "TYPE Y TO LOAD, N TO STOP"'),(80,b'\xee a$'),
 (90,b'\xfa a$\xc9"Y"\xcb \xfa a$\xc9"y"\xcb \xe2'),
 (100,b'\xf8 "tpi:cd /'+directory.encode()+b'"'),
 (110,b'\xeb p='+n(1)+b'\xcc '+n(pages)),(120,b'\xf1 r='+usr('load_next')),
 (130,b'\xfa r\xc9'+n(0)+b'\xcb \xf5 "READ ERROR ";r:\xe2'),
 (140,b'\xf1 r='+usr('store_page')),
 (150,b'\xfa r\xc9'+n(0)+b'\xcb \xf5 "SRAM ERROR ";r:\xe2'),
 (160,b'\xf5 p;" / ";'+n(pages)),(170,b'\xf3 p'),
 (180,b'\xf4 '+n(sy['control'])+b','+n(control)),(190,b'\xf1 r='+usr('play')),
 (200,b'\xfb:\xf5 "VIEWER RESULT ";r'),(210,b'\xf5 "RUN 180 REPLAYS WITHOUT LOADING"')]
 return tape('JPGVIEW',basic(lines),0,10)+tape('JPGPLAYER',code)

def preview(raw,pal,mode):
 if mode==2:
  colors=[(((v>>2)&7)*255//7,(v>>5)*255//7,(v&3)*85) for v in range(256)]
  im=Image.frombytes('P',(512,192),raw);im.putpalette([v for c in colors for v in c]);return im.convert('RGB').resize((768,576),Image.Resampling.NEAREST)
 normal=[(0,0,0),(1,0,206),(207,1,0),(207,1,206),(0,207,21),(1,207,207),(207,207,21),(207,207,207)]
 bright=[(96,96,96),(2,0,253),(255,2,1),(255,2,253),(0,255,28),(2,255,255),(255,255,29),(255,255,255)]
 colors=[(round(((v>>2)&7)*255/7),round((v>>5)*255/7),round((((v&3)*2)|int(bool(v&3)))*255/7)) for v in range(256)]
 pixels=[]
 for y in range(192):
  for cell in range(32):
   bits,a=raw[y*64+cell],raw[y*64+32+cell];base=(a>>6)*16
   for x in range(8):
    on=bits&(128>>x);index=(a&7) if on else ((a>>3)&7)
    pixels.append(colors[pal[base+index+(0 if on else 8)]] if mode else (bright if a&64 else normal)[index])
 im=Image.new('RGB',(256,192));im.putdata(pixels);return im.resize((768,576),Image.Resampling.NEAREST)

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('source',type=Path)
 p.add_argument('--mode',choices=MODES,default='ulaplus');p.add_argument('--output',type=Path,default=ROOT/'build/jpeg-gallery')
 p.add_argument('--directory',default='JPGVIEW');a=p.parse_args();mode=MODES[a.mode]
 if not a.directory.isalnum() or not 1<=len(a.directory)<=8: p.error('directory must be 1..8 letters/digits')
 files=sorted((f for f in a.source.iterdir() if f.is_file() and f.suffix.lower() in ('.jpg','.jpeg')),key=lambda f:f.name.casefold()) if a.source.is_dir() else [a.source]
 if not files:p.error('No JPEG files')
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 pages=len(files)*math.ceil(192/(7 if mode==2 else 56))
 if pages>511:p.error('Images exceed the 511-page staging budget')
 bench=ROOT/'build/image-viewer/bench'
 subprocess.run(unix(['gcc','-std=c99','-O2','-Wall','-Wextra','-Imodules','-Ithird_party/tjpgd','tools/jpeg_image_bench.c','modules/jpeg_image.c','third_party/tjpgd/tjpgd.c','-lm','-o',linux(bench)]),cwd=ROOT,check=True)
 images=[];reports=[];previews=[]
 for i,f in enumerate(files):
  prefix=out/f'image{i:03d}'
  report=json.loads(subprocess.check_output(unix([linux(bench),linux(f),str(mode),linux(prefix)]),text=True,cwd=ROOT))
  raw=prefix.with_suffix('.bin').read_bytes();pal=prefix.with_suffix('.pal').read_bytes();images.append((raw,pal));report['file']=f.name;reports.append(report)
  im=preview(raw,pal,mode);im.save(prefix.with_suffix('.png'));previews.append(im)
  print(f'{f.name}: {report["total_ms"]:.1f} ms desktop CPU',flush=True)
 sy,code=assemble(out,mode,len(files),pages);compiled=compile_pages(images,mode==2,sy)
 assert len(compiled)==pages*8192;(out/'sram.bin').write_bytes(compiled)
 sd=out/'sdcard'/'TAP'/a.directory.upper();sd.mkdir(parents=True,exist_ok=True)
 for part in range(math.ceil(pages/7)):
  data=b''.join(tape(f'MV{page:04d}',compiled[page*8192:(page+1)*8192],start=32768) for page in range(part*7,min(pages,(part+1)*7)))
  (sd/f'MV{part:02d}.TAP').write_bytes(data)
 for name,control in [('START',0),('FAST',1),('WAIT',2),('SINGLE',3)]:
  (sd/f'{name}.TAP').write_bytes(launcher(code,sy,pages,a.directory.upper(),control))
 sheet=Image.new('RGB',(384*min(3,len(files)),288*math.ceil(len(files)/3)))
 for i,im in enumerate(previews):sheet.paste(im.resize((384,288)),((i%3)*384,(i//3)*288))
 sheet.save(out/'preview.png')
 manifest=dict(mode=a.mode,images=reports,hold_seconds=8,repeat=True,border=0,pages=pages,sram_bytes=len(compiled),hardware_tested=False,
  intermediate='packed RGB444',dither='serpentine Sierra Lite, linear RGB',adjustments=dict(brightness=60,contrast=70,saturation=60),
  timing_scope='Desktop native C CPU only; excludes TSPico I/O and display transfers',live_directory_client=False)
 (out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');print(out)
if __name__=='__main__':main()
