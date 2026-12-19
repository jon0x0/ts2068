"""MP4 -> restricted H.264 -> TAP-controlled video for shared PicoCart services.

Requires FFmpeg, Pillow, WSL/Linux ARM GCC and Pasmo. No hardware is modified.
"""
import argparse
import hashlib
import importlib.util
import json
import math
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
from PIL import Image, ImageDraw, ImageFont
from tapio import tape, basic, num, symbols

ROOT=Path(__file__).resolve().parents[1]
WIDTH,HEIGHT=256,96
OUTPUT_MODE='ecm'
HDMI_GAMMA=1.3
CAPACITY=511*8192 # final page preserves BASIC without touching its stack
PAGES_PER_PART=7 # 57,519-byte TAP parts, including headers: below 64 KiB

def linux(p):
 s=str(Path(p).resolve()).replace('\\','/')
 return '/mnt/'+s[0].lower()+s[2:] if len(s)>1 and s[1]==':' else s

def unix(args):
 return ['wsl','--exec',*args] if sys.platform=='win32' else args

def access_units(data):
 """AUD explicitly marks access units; keep SPS/PPS with its IDR."""
 starts=[m.start() for m in re.finditer(b'\x00\x00(?:\x00)?\x01\x09',data)]
 if not starts or starts[0]!=0:raise ValueError('Encoder did not emit leading AUD')
 result=[];cached={}
 for a,b in zip(starts,starts[1:]+[len(data)]):
  unit=data[a:b];nals=list(re.finditer(b'\x00\x00(?:\x00)?\x01',unit));keep=[]
  for i,m in enumerate(nals):
   end=nals[i+1].start() if i+1<len(nals) else len(unit);payload=unit[m.end():end]
   if not payload:continue
   kind=payload[0]&31
   if kind==6:continue # encoder text/SEI is not used by the SDR decoder
   if kind in (7,8):
    if cached.get(kind)==payload:continue
    cached[kind]=payload
   keep.append(unit[m.start():end])
  result.append(b''.join(keep))
 return result

def stream(units,fps):
 if not units or len(units)>65535:raise ValueError('Need 1..65535 frames')
 if max(map(len,units))>16384:raise ValueError('Access unit exceeds decoder buffer; raise CRF or lower bitrate')
 body=b''.join(struct.pack('<H',len(u))+u for u in units)
 return struct.pack('<4sHHIIIIII',b'PCV1',1,32,WIDTH,HEIGHT,fps,len(units),len(body),0)+body

def font():
 # Source-independent, small built-in Pillow bitmap font.
 f=ImageFont.load_default(size=8);out=bytearray()
 for c in range(32,128):
  im=Image.new('1',(8,8));ImageDraw.Draw(im).text((0,-1),chr(c),font=f,fill=1)
  out.extend(sum((im.getpixel((x,y))!=0)<<(7-x) for x in range(8)) for y in range(8))
 return bytes(out)

def assemble(out,pages,frames,fps,directory,pasmo):
 backend=(ROOT/'host/megavideo_ecm.asm').read_text()
 probe=backend[backend.index('probe:'):backend.index('; Input: 58 rows')]
 # ECM/ULA+ uses HOME display RAM, not HDMI framebuffer pages. VGA and
 # HDMI implementations may leave the 50h..53h extension unreadable.
 if OUTPUT_MODE!='hdmi256':
  start=probe.index('    ld a,052h\n')
  end=probe.index('    ; The bulk reader uses',start)
  probe=probe[:start]+probe[end:]
  start=probe.index('    ld a,050h\n')
  end=probe.index('    ld hl,0\n',start)
  probe=probe[:start]+probe[end:]
 mapping=backend[backend.index('map_page:'):backend.index('save_reg:')]
 mapping=mapping.replace('map_page:\n','map_page:\n    call park_cartridge\n    ld a,1\n    ld (owns5),a\n',1)
 before='''unmap:
    ld a,5
    out (0fdh),a
    xor a
    out (0fch),a
    out (0f4h),a
    ret'''
 after='''unmap:
    ld a,(owns4)
    or a
    call nz,source_unmap
    ld a,(owns5)
    or a
    jr z,unmap_home
    ld a,5
    out (0fdh),a
    xor a
    out (0fch),a
    ld (owns5),a
unmap_home:
    xor a
    out (0f4h),a
    call resume_cartridge
    ret'''
 if before not in mapping:raise ValueError('Unexpected Megabank unmap routine')
 mapping=mapping.replace(before,after,1)
 reader=(ROOT/'host/megavideo_ecm_tape.inc').read_text().replace('3712','8192')
 reader=reader.replace('    ld a,l\n    and 7\n    call z,mount_part', '''    ld de,7
part_remainder:
    or a
    sbc hl,de
    jr nc,part_remainder
    add hl,de
    ld a,l
    or a
    ld hl,(load_page)
    call z,mount_part''',1)
 division='''    ld de,7
    ld b,0
part_quotient:
    or a
    sbc hl,de
    jr c,part_divided
    inc b
    jr part_quotient
part_divided:
    ld a,b
'''
 shift='    srl h\n    rr l\n'*3+'    ld a,l\n'
 if shift not in reader:raise ValueError('Unexpected TAP mount division')
 reader=reader.replace(shift,division,1)
 # LOAD_TPI mounts a basename from the current directory, not an absolute
 # path. CD is a separate SAVE command with proper path resolution.
 reader=reader.replace('mount_part:\n','mount_part:\n    push hl\n    call video_cd\n    pop hl\n    ret c\n',1)
 reader=reader.replace("db 'tpi:MV'","db 'tpi:PV'")
 reader=reader.replace('    ld a,025h             ; current ROM identity, matching native commands','    ld a,(101)            ; report the installed ROM identity')
 reader=reader.replace("    ld (mount_number),a\n", "    ld (mount_number),a\n    ld a,3\n    ld (video_tpi_phase),a\n    ld a,255\n    ld (video_tpi_status),a\n",1)
 reader=reader.replace('tape_read_reply:\n    call tape_rx\n','tape_read_reply:\n    call tape_rx\n    ld (video_tpi_status),a\n',1)
 reader=reader.replace('    ld (tape_reply),a\n','    ld (tape_reply),a\n    ld (video_tpi_status),a\n',1)
 reader+=f"\nvideo_directory_command: db 'tpi:cd /{directory}'\nvideo_directory_length equ $-video_directory_command\n"
 reader=reader.replace("cp 'M'","cp 'P'")
 # The store uses PVnnnn block names; preserve sequence validation.
 display_height=192 if (WIDTH,HEIGHT)==(256,96) else HEIGHT
 constants=f'VIDEO_PAGES equ {pages}\nVIDEO_FRAMES equ {frames}\nVIDEO_TICKS equ {60//fps}\nVIDEO_PROGRESS_STEP equ {math.ceil(pages/32)}\nVIDEO_TOP equ {(192-display_height)//2}\nVIDEO_BOTTOM equ {(192+display_height)//2}\nVIDEO_WIDTH equ {WIDTH}\nVIDEO_HEIGHT equ {HEIGHT}\n'
 constants+=f'VIDEO_FRAME_MS equ {math.ceil(1000/fps)}\n'
 constants+=f'VIDEO_HDMI equ {int(OUTPUT_MODE=="hdmi256")}\n'
 constants+=f'VIDEO_STANDARD_ECM equ {int(OUTPUT_MODE=="ecm-standard")}\n'
 source=constants+(ROOT/'host/picocart_video.asm').read_text()+probe+mapping+reader+'\nbank_base: db 1\nversion: db 0\nload_page: dw 0\ncompile_y: dw 0\nend\n'
 asm=out/'player.asm';asm.write_text(source)
 args=[pasmo,str(asm),str(out/'player.bin'),str(out/'player.sym')]
 if sys.platform=='win32' and not pasmo.lower().endswith('.exe'):
  compiler=pasmo if pasmo.startswith('/') or not Path(pasmo).is_absolute() and not Path(pasmo).exists() else linux(pasmo)
  args=unix([compiler,*[linux(p) for p in args[1:]]])
 subprocess.run(args,cwd=ROOT,check=True)
 code=bytearray((out/'player.bin').read_bytes())
 if len(code)>0x1800:raise ValueError('Host overlaps private IRQ workspace')
 sy=symbols(out/'player.sym')
 if (out/'palette.bin').exists():
  palette=(out/'palette.bin').read_bytes();assert len(palette)==64
  at=sy['clip_palette']-0xc000;code[at:at+64]=palette
 caption={'PCVIDEO':'BTTF3 TRAIN VIDEO','STARWARS':'STAR WARS OPENING BATTLE'}.get(directory,directory+' VIDEO')
 if (out/'title.txt').exists():caption=(out/'title.txt').read_text(encoding='utf-8').strip()
 at=sy['clip_title']-0xc000;code[at:at+32]=caption.encode('ascii')[:32].ljust(32,b' ')
 (out/'player.bin').write_bytes(code)
 lines=[(10,b'\xfd '+num(32767)),(20,b'\xef ""\xaf'),(30,b'\xf1 r=\xc0 '+num(sy['run'])),(40,b'\xe2')]
 return tape(directory,basic(lines),0,10)+tape('PCVPLAYER',code)

def package_tapes(out,data,fps,directory,pasmo):
 pages=math.ceil(len(data)/8192)
 launcher=assemble(out,pages,struct.unpack_from('<I',data,20)[0],fps,directory,pasmo)
 tapdir=out/'sdcard'/'TAP'/directory;tapdir.mkdir(parents=True,exist_ok=True)
 for old in tapdir.glob('PV[0-9][0-9].TAP'):old.unlink()
 (tapdir/'START.TAP').write_bytes(launcher)
 padded=data.ljust(pages*8192,b'\0')
 for part in range(math.ceil(pages/PAGES_PER_PART)):
  blocks=b''.join(tape(f'PV{page:04d}',padded[page*8192:(page+1)*8192],start=32768) for page in range(part*PAGES_PER_PART,min(pages,(part+1)*PAGES_PER_PART)))
  (tapdir/f'PV{part:02d}.TAP').write_bytes(blocks)
 return pages,math.ceil(pages/PAGES_PER_PART)

def verify(out,fps):
 # Execute the same TinyH264 integration, not FFmpeg, before releasing TAPs.
 native=ROOT/'build/picocart-video/verify-native'
 subprocess.run(unix(['g++','-std=c++17','-O2','-w','-Ifirmware','-Ithird_party/TinyH264/src','tests/test_video_service.cpp','-o',linux(native)]),cwd=ROOT,check=True)
 result=subprocess.check_output(unix([linux(native),linux(out/'movie.pcv'),linux(out/'palette.bin'),linux(out/'preview.ecm')]),cwd=ROOT,text=True)
 print(result.strip())
 import numpy as np
 yy=np.arange(192);offset=((yy&192)<<5)|((yy&7)<<8)|((yy&56)<<2)
 rows=offset[:,None]+np.arange(32)
 proc=subprocess.Popen(['ffmpeg','-v','error','-f','rawvideo','-pix_fmt','rgb24','-s','256x192','-r',str(fps),'-i','-','-vf','scale=768:576:flags=neighbor','-an','-c:v','libx264','-pix_fmt','yuv420p','-y',str(out/'preview.mp4')],stdin=subprocess.PIPE)
 try:
  with (out/'preview.ecm').open('rb') as f:
   pal=np.frombuffer(f.read(64),dtype=np.uint8).astype(np.int32)
   colors=np.stack((((pal>>2)&7)*255//7,(pal>>5)*255//7,(pal&3)*85),axis=1).astype(np.uint8)
   first=True
   while True:
    raw=f.read(12288)
    if not raw:break
    planes=np.frombuffer(raw,dtype=np.uint8)
    planes=planes.copy() # native verifier uses the real publication boundary
    bits=np.unpackbits(planes[rows],axis=1)
    attr=np.repeat(planes[6144+rows],8,axis=1)
    index=(attr>>6)*16+np.where(bits,attr&7,8+((attr>>3)&7))
    rgb=colors[index]
    if first:Image.fromarray(rgb).resize((768,576),Image.Resampling.NEAREST).save(out/'preview.png');first=False
    proc.stdin.write(rgb.tobytes())
 finally:
  proc.stdin.close()
 if proc.wait():raise RuntimeError('Preview encoding failed')
 return result.strip()

def select_palette(h264,duration):
 rgb=subprocess.check_output(['ffmpeg','-v','error','-i',str(h264),'-vf',f'fps={min(1,64/duration)}:start_time=0','-frames:v','64','-pix_fmt','rgb24','-f','rawvideo','-'])
 bundled=Path.home()/'.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe'
 node=os.environ.get('VIDEO_NODE') or (str(bundled) if bundled.exists() else shutil.which('node'))
 if not node:raise RuntimeError('Node 18+ is required for the shared browser/CLI palette optimizer')
 return list(subprocess.check_output([node,str(ROOT/'tools/select_video_palette.mjs')],input=rgb))

def standard_ecm_palette():
 # Native colour order: black, blue, red, magenta, green, cyan, yellow, white.
 # GRB332 approximations feed the existing fitter. Duplicate banks 2/3 so
 # strict-first tie selection always leaves FLASH (attribute bit 7) clear.
 return ([((6 if c&4 else 0)<<5)|((6 if c&2 else 0)<<2)|(2 if c&1 else 0) for c in range(8)]*2 + [((7 if c&4 else 0)<<5)|((7 if c&2 else 0)<<2)|(3 if c&1 else 0) for c in range(8)]*2)*2

def palette_source(palette):
 colors=[(((c>>2)&7)*255//7,(c>>5)*255//7,(c&3)*85) for c in palette]
 table=[]
 for group in range(8):
  for q in range(512):
   rgb=[((q>>6)&7)*32+16,((q>>3)&7)*32+16,(q&7)*32+16]
   table.append(min(range(8),key=lambda k:sum((rgb[t]-colors[group*8+k][t])**2 for t in range(3))))
 return ('static const unsigned char selected_palette[64]={'+','.join(map(str,palette))+'};\n'
  +'static const unsigned char selected_rgb[64][3]={'+','.join('{'+','.join(map(str,c))+'}' for c in colors)+'};\n'
  +'static const unsigned char selected_nearest[4096]={'+','.join(map(str,table))+'};\n')

def hdmi_quantizer(gamma):
 # Thresholds match the HDMI card's fixed GRB332 DAC at its current gamma.
 result=[]
 for maximum in [7,3]:
  levels=[round(255*(n/maximum)**gamma) for n in range(maximum+1)]
  result.extend((levels[n]+levels[n+1]+1)//2 for n in range(maximum))
 return bytes(result).ljust(64,b'\0')

def verify_hdmi(out,limit=2):
 native=ROOT/'build/video-v03-bench/test-hdmi'
 subprocess.run(unix(['g++','-std=c++17','-O2','-w','-Ifirmware','-Ithird_party/TinyH264/src','tests/test_video_hdmi.cpp','-o',linux(native)]),cwd=ROOT,check=True)
 sp=symbols(out/'player.sym')['compiled_sp']
 result=subprocess.check_output(unix([linux(native),linux(out/'movie.pcv'),linux(out/'palette.bin'),linux(out/'preview.rgb'),linux(out/'bands.bin'),str(sp),str(limit)]),cwd=ROOT,text=True).strip()
 raw=(out/'preview.rgb').read_bytes()[:98304]
 colors=bytes(c for value in range(256) for c in (round(255*(((value>>2)&7)/7)**HDMI_GAMMA),round(255*((value>>5)/7)**HDMI_GAMMA),round(255*((value&3)/3)**HDMI_GAMMA)))
 im=Image.frombytes('P',(512,192),raw);im.putpalette(colors);im.convert('RGB').resize((768,576),Image.Resampling.NEAREST).save(out/'preview.png')
 print(result,flush=True);return result

def main():
 global WIDTH,HEIGHT,OUTPUT_MODE,HDMI_GAMMA
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('source',nargs='?',type=Path);p.add_argument('--test-pattern',action='store_true')
 p.add_argument('--output',type=Path,default=ROOT/'build/picocart-video-output')
 p.add_argument('--directory',default='PCVIDEO',help='TSPico TAP subdirectory, 1..8 uppercase letters/digits')
 p.add_argument('--title',help='Optional on-screen title, up to 32 ASCII characters')
 p.add_argument('--mode',choices=['ecm','ecm-standard','hdmi256'],default='ecm',help='ecm = ULA+; ecm-standard = native Timex colours')
 p.add_argument('--hdmi-gamma',type=float,default=1.3,help='Match HDMI register 54 / 10; does not change the card setting')
 p.add_argument('--start',type=float,default=0);p.add_argument('--duration',type=float)
 p.add_argument('--size',choices=['128x96','176x144','256x96','256x192'],default='256x96')
 p.add_argument('--fps',type=int,choices=[5,6,10,12,15,20,30],default=6)
 p.add_argument('--bitrate',type=int,default=192,help='Target kbps; automatically reduced to fit 4 MiB')
 p.add_argument('--decode-tune',choices=['auto','original','fastdecode','fullpel'],default='auto')
 p.add_argument('--fit',choices=['contain','crop'],default='contain')
 local_pasmo=ROOT.parent/'PasmoAssembler/pasmo-0.5.5/pasmo'
 p.add_argument('--pasmo',default=str(local_pasmo) if local_pasmo.exists() else shutil.which('pasmo') or 'pasmo')
 a=p.parse_args()
 WIDTH,HEIGHT=map(int,a.size.split('x'))
 OUTPUT_MODE=a.mode;HDMI_GAMMA=a.hdmi_gamma
 if not .5<=HDMI_GAMMA<=3:p.error('HDMI gamma must be 0.5..3.0')
 if OUTPUT_MODE=='hdmi256' and WIDTH!=256:p.error('HDMI mode requires 256x96 or 256x192')
 if a.decode_tune=='auto':a.decode_tune='fullpel' if (WIDTH,HEIGHT)==(256,96) else 'fastdecode'
 if not re.fullmatch('[A-Z0-9]{1,8}',a.directory):p.error('directory must be 1..8 uppercase letters/digits')
 if a.start<0 or a.duration is not None and a.duration<=0 or a.bitrate<16:p.error('invalid start/duration/bitrate')
 if bool(a.source)==a.test_pattern:p.error('provide a source file or --test-pattern')
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 if a.title:(out/'title.txt').write_text(a.title.upper().encode('ascii','replace').decode(),encoding='utf-8')
 if a.test_pattern:
  duration=a.duration or 60;inputs=['-f','lavfi','-i',f'testsrc2=size=320x180:rate=30:duration={duration}']
 else:
  probe=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_format','-of','json',str(a.source)]))
  available=float(probe['format']['duration'])-a.start
  duration=min(a.duration,available) if a.duration else available
  if duration<=0:p.error('start is past end of source')
  inputs=['-ss',str(a.start),'-i',str(a.source)]
 bitrate=min(a.bitrate,int((CAPACITY-65536)*8/duration/1000))
 if bitrate<16:p.error('Clip is too long for 4 MiB at 16 kbps; select a shorter --duration')
 display_height=192 if (WIDTH,HEIGHT)==(256,96) else HEIGHT
 filt=f'fps={a.fps},scale=trunc(iw*sar/2)*2:ih:flags=lanczos,setsar=1,scale={WIDTH}:{display_height}:force_original_aspect_ratio=decrease:force_divisible_by=2:flags=lanczos,pad={WIDTH}:{display_height}:(ow-iw)/2:(oh-ih)/2,setsar=1'
 if a.fit=='crop':filt=f'fps={a.fps},scale=trunc(iw*sar/2)*2:ih:flags=lanczos,setsar=1,scale={WIDTH}:{display_height}:force_original_aspect_ratio=increase:force_divisible_by=2:flags=lanczos,crop={WIDTH}:{display_height},setsar=1'
 if display_height!=HEIGHT:filt+=f',scale={WIDTH}:{HEIGHT}:flags=area'
 # The Pico's integer RGB conversion uses limited-range BT.601. Normalize
 # HD/full-range sources as well, rather than merely changing their tags.
 filt+=',scale=iw:ih:out_color_matrix=bt601:out_range=tv'
 h264=out/'movie.h264'
 cmd=['ffmpeg','-v','error',*inputs,'-t',str(duration),'-an','-vf',filt,'-pix_fmt','yuv420p','-c:v','libx264','-profile:v','baseline','-level','3.0','-preset','medium','-b:v',f'{bitrate}k','-maxrate',f'{bitrate}k','-bufsize',f'{bitrate*2}k','-g',str(a.fps*2),'-x264-params','ref=1:bframes=0:cabac=0:weightp=0:8x8dct=0:aud=1:repeat-headers=1:slices=1','-f','h264','-y',str(h264)]
 if a.decode_tune!='original':cmd[cmd.index('-b:v'):cmd.index('-b:v')]=['-tune','fastdecode']
 cmd[cmd.index('-pix_fmt'):cmd.index('-pix_fmt')]=['-colorspace','smpte170m','-color_range','tv']
 if a.decode_tune=='fullpel':cmd[cmd.index('-x264-params')+1]+=':subme=0:partitions=none'
 if (WIDTH,HEIGHT)==(256,192):cmd[cmd.index('-g')+1]='1'
 for attempt in range(3):
  subprocess.run(cmd,check=True)
  units=access_units(h264.read_bytes());size=32+sum(len(u)+2 for u in units)
  if size<=CAPACITY and max(map(len,units))<=16384:break
  if attempt==2:raise ValueError('Encoded video exceeds SRAM/frame budget; choose a shorter clip')
  bitrate=max(16,int(bitrate*min(.8,CAPACITY/size*.9)))
  for key in ['-b:v','-maxrate']:cmd[cmd.index(key)+1]=f'{bitrate}k'
  cmd[cmd.index('-bufsize')+1]=f'{min(bitrate*2,96)}k'
 data=stream(units,a.fps)
 (out/'movie.pcv').write_bytes(data)
 work=ROOT/'build/picocart-video';work.mkdir(parents=True,exist_ok=True);(work/'font.bin').write_bytes(font())
 palette=hdmi_quantizer(HDMI_GAMMA) if OUTPUT_MODE=='hdmi256' else standard_ecm_palette() if OUTPUT_MODE=='ecm-standard' else select_palette(h264,len(units)/a.fps)
 (work/'video_config.h').write_text(f'#define VIDEO_WIDTH {WIDTH}\n#define VIDEO_HEIGHT {HEIGHT}\n')
 (work/'video_palette.inc').write_text(palette_source(palette))
 (out/'palette.bin').write_bytes(bytes(palette))
 pages,parts=package_tapes(out,data,a.fps,a.directory,a.pasmo)
 validation=verify_hdmi(out) if OUTPUT_MODE=='hdmi256' else verify(out,a.fps)
 report=dict(format='PCV1 H264 Baseline/CAVLC / TAP-controlled v0.4',services='PicoCart Video Services',width=WIDTH,height=HEIGHT,display_width=256 if WIDTH==256 else WIDTH,display_height=display_height,intra_only=(WIDTH,HEIGHT)==(256,192),loop=True,decode_tune=a.decode_tune,target_fps=a.fps,frames=len(units),duration_seconds=len(units)/a.fps,stream_bytes=len(data),sram_pages=pages,tap_parts=parts,pages_per_part=PAGES_PER_PART,directory=a.directory,bitrate_kbps=bitrate,max_access_unit=max(map(len,units)),audio='silent',hardware_status='not tested',ffmpeg_command=cmd)
 report['native_validation']=validation
 report['output_mode']=OUTPUT_MODE
 if OUTPUT_MODE=='hdmi256':report.update(display_width=512,display_height=192,pixel_aspect_ratio='1:2',hdmi_gamma=HDMI_GAMMA,colors=256)
 report['framing']=a.fit
 report['palette_unique_colors']=len(set(palette))
 if OUTPUT_MODE=='hdmi256':report.pop('palette_unique_colors',None)
 report['sha256']={str(f.relative_to(out)):hashlib.sha256(f.read_bytes()).hexdigest() for f in out.rglob('*') if f.is_file() and f.suffix.lower() in ('.tap','.dck','.apc','.pcv')}
 (out/'manifest.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))

if __name__=='__main__':main()
