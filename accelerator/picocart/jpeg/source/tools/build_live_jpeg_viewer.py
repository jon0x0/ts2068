"""Build live TSPico directory viewers and the shared JPEG service cartridge."""
import re,subprocess,sys
from pathlib import Path
from tapio import basic,num,symbols,tape
from build_picocart_video import linux,unix
ROOT=Path(__file__).resolve().parents[1]

def scope_locals(text):
 scope='start';out=[]
 for line in text.splitlines():
  match=re.match(r'^(\w+):',line)
  if match:scope=match[1]
  out.append(re.sub(r'(?<!\w)\.([A-Za-z_]\w*)',lambda m:scope+'_'+m[1],line))
 return '\n'.join(out)+'\n'

def runtime_modes(text):
 # Keep both assembly branches, selecting at runtime without changing AF.
 out=[]; stack=[]; serial=0
 for line in text.splitlines():
  token=line.strip()
  if token in ('if IMAGE_HDMI','if IMAGE_ULA'):
   serial+=1; tag=f'runtime_mode_{serial}';stack.append(tag)
   out += ['    push af','    ld a,(settings)', '    cp 2' if token.endswith('HDMI') else '    or a',f'    jp {"nz" if token.endswith("HDMI") else "z"},{tag}_else','    pop af']
  elif token=='else' and stack:
   tag=stack[-1];out += [f'    jp {tag}_end',f'{tag}_else:','    pop af'];stack[-1]=tag+'!'
  elif token=='endif' and stack:
   tag=stack.pop()
   if tag.endswith('!'):out += [tag[:-1]+'_end:']
   else:out += [f'    jp {tag}_end',f'{tag}_else:','    pop af',f'{tag}_end:']
  else:
   if token=='ld a,IMAGE_FORMAT':line='    ld a,(view_format)'
   elif token=='ld e,IMAGE_MODE':line='    push af\n    ld a,(view_hwmode)\n    ld e,a\n    pop af'
   elif token=='ld e,IMAGE_ULA':line='    push af\n    ld a,(settings)\n    or a\n    ld e,0\n    jr z,$+3\n    inc e\n    pop af'
   out.append(line)
 return '\n'.join(out)+'\n'

def main():
 out=ROOT/'build/image-viewer/live';out.mkdir(parents=True,exist_ok=True)
 assets=ROOT/'build/aiskill-accelerator-publish/skills/ts2068-tspico-development/assets/z80'
 # Vendor the proven read-only subset, retaining provenance in the include.
 target=ROOT/'host/tspico_jpeg_read.inc'
 if not target.exists() or '\nf_open:' not in target.read_text():
  files=(assets/'files.asm').read_text();files=files[:files.index('\nf_write:')]
  layout=(assets/'layout.inc').read_text();layout=layout[layout.index('PMR1 equ'):layout.index('FILE_STREAM equ')]
  text='; TSPico read-only transport from AISkill_TS2068 ts2068-tspico-development assets/z80 (MIT).\nWORK_BASE equ 0e800h\n'+layout
  text+='E_TIMEOUT equ 0e0h\nE_SYNC equ 0e1h\nE_CHECKSUM equ 0e2h\nE_FUNCTION equ 0e3h\nE_CAPACITY equ 0e4h\nE_PATH equ 0e6h\n'
  text+=scope_locals((assets/'tpi.asm').read_text())+scope_locals(files)
  text+="cmd_open: db 'tpi:chopen ',0\ncmd_close: db 'tpi:chclose',0\ncmd_read: db 'tpi:chrd',0\nmode_rb: db 'rb',0\nmode_r: db 'r',0\n"
  target.write_text(text)
 shared=(ROOT/'host/image_viewer.asm').read_text()
 start=shared[shared.index('    ld hl,06000h',shared.index('play:')):shared.index('restart:')]
 split=start.index('    xor a\n    out (0feh),a')
 save='live_save:\n'+start[:split]+'    ret\nlive_activate:\n'+start[split:]+'    ret\n'
 restore='live_restore:\n'+shared[shared.index('    call unmap',shared.index('finish:')):]
 restore=restore.replace('call unmap','call disk_home',1)
 restore=restore.replace('    ld sp,(caller_sp)','    call release_cart\n    ld sp,(caller_sp)')
 backend=(ROOT/'host/megavideo_ecm.asm').read_text()
 common=backend[backend.index('pv_read:'):backend.index('bank_base:')]
 common+='space:\n    ld bc,07ffeh\n    in a,(c)\n    and 1\n    ret\n'
 video=(ROOT/'host/picocart_video.asm').read_text()
 command=video[video.index('packet_op:'):video.index('get_byte:')]
 upload=video[video.index('upload_palette:'):video.index('set_display:')]
 for mode,name,directory in [(0,'ECM','JPECM'),(1,'ULA','JPULA'),(2,'HDMI','JPHDMI'),(2,'AUTO','JPHDMI')]:
  prefix=out/name;prefix.mkdir(exist_ok=True)
  constants=f'IMAGE_HDMI equ {int(mode==2)}\nIMAGE_COLOUR equ {mode}\nIMAGE_MODE equ {9 if mode==2 else 2 if mode==1 else 0}\nIMAGE_ULA equ {int(mode!=0)}\nIMAGE_FORMAT equ {3 if mode==2 else 0}\nVIDEO_STANDARD_ECM equ {int(mode==0)}\n'
  client=(ROOT/'host/jpeg_viewer.asm').read_text().replace('    jr ','    jp ')
  includes=''.join((ROOT/path).read_text().replace('    jr ','    jp ') for path in ['host/jpeg_menu.inc','host/jpeg_bulk.inc','host/jpeg_browser.inc'])
  if name=='AUTO':
   # Browser title contains data conditionals; use a runtime title selector.
   begin=includes.index('browser_title:');end=includes.index('browser_subtitle:')
   includes=includes[:begin]+"browser_title: db 'JPEG VIEWER',0\n"+includes[end:]
   includes=includes.replace('    ld hl,browser_title','    call view_title')
   upload=upload.replace('if VIDEO_STANDARD_ECM\n    ret\nendif','')
   includes=includes.replace("    cp 'R'","    cp 'B'\n    jp z,cache_browser\n    cp 'M'\n    jp z,view_cycle\n    cp 'R'",1)
   includes=includes.replace("SPACE: EXIT   R: REFRESH","M: MODE  SPACE: EXIT  R: REFRESH")
   save=save.replace('    ld e,IMAGE_MODE\n    ld a,041h','if IMAGE_HDMI\n    ld e,0 ; keep BASIC/menu visible until the hidden image is complete\nelse\n    ld e,IMAGE_MODE\nendif\n    ld a,041h',1)
   client=client.replace('    ld a,(write_page)\n    xor 1','    ld e,9\n    ld a,041h\n    call pv_write\n    ld a,(write_page)\n    xor 1',1)
   body=runtime_modes(client+save+restore+common+command+upload+target.read_text()+includes)
   # Constants retained for initial data only. Detect once at session entry.
   body=body.replace('menu_browser:\n','menu_browser:\n    call view_detect\n',1)
   body=body.replace('    ld sp,0fff0h','    ld sp,0fff0h\n    call view_initialize',1)
   body=body.replace('    ld a,(view_format)','    call cache_format',1)
   body=body.replace('    call live_save','    call cache_preflight\n    jp c,live_error\n    call live_save',1)
   body=body.replace('open_directory:\n','    call cache_start\n    jp c,live_error\nopen_directory:\n',1)
   body=body.replace('open_jpeg_name:\n','open_jpeg_name:\n    ld a,(control)\n    cp 4\n    jp nz,cache_room_ok\n    call cache_room\n    jp c,cache_room_ok\n    ld a,1\n    ld (cache_full),a\n    jp directory_end\ncache_room_ok:\n',1)
   body=body.replace('wait_deadline:\n','    ld a,(control)\n    cp 4\n    jp z,cache_frame\nwait_deadline:\n',1)
   body=body.replace('    ld a,(seen_image)\n    or a\n    jp z,disk_error','    ld a,(control)\n    cp 4\n    jp z,cache_directory_end\n    ld a,(seen_image)\n    or a\n    jp z,disk_error',1)
   body=body.replace('    call bulk_abort\n    ld a,(opened_file)','    call bulk_abort\n    call cache_cleanup\n    ld a,(opened_file)',1)
   body=body.replace('browser_run_ok:\n    call browser_release\n    jp browser_redraw','browser_run_ok:\n    call browser_release\n    ld a,(control)\n    cp 4\n    jp z,browser_reload\n    jp browser_redraw',1)
   body=body.replace('browser_draw_footer:\n','browser_draw_footer:\n    call cache_hint\n',1)
   body+=(ROOT/'host/jpeg_modes.inc').read_text()
   body+=(ROOT/'host/jpeg_megabank.inc').read_text().replace('    jr ','    jp ')
   source=constants+body+'\nend\n'
  else:
   source=constants+client+save+restore+common+command+upload+target.read_text()+includes+'\nend\n'
  (prefix/'viewer.asm').write_text(source)
  pasmo=ROOT.parent/'PasmoAssembler/pasmo-0.5.5/pasmo'
  subprocess.run(unix([linux(pasmo),linux(prefix/'viewer.asm'),linux(prefix/'viewer.bin'),linux(prefix/'viewer.sym')]),cwd=ROOT,check=True)
  code=(prefix/'viewer.bin').read_bytes();sy=symbols(prefix/'viewer.sym')
  if len(code)>8192:raise ValueError('Live client overlaps TSPico workspace')
  for title,control in [('SHOW',0),('FAST',1),('WAIT',2),('SINGLE',3),('SLOW',2)]:
   # Launched from the directory containing the JPEG files; no CD is performed.
   lines=[(10,b'\xfd '+num(32767)),(20,b'\xef ""\xaf')]
   if control in (2,3):
    lines += [(21,b'\xee "JPEG NAME (ENTER = FIRST) ";f$'),
     (22,b'\xfa \xb1 f$>'+num(189)+b'\xcb \xe2'),
     (23,b'\xfa \xb1 f$='+num(0)+b'\xcb \xec '+num(30)),
     (24,b'\xeb i='+num(1)+b'\xcc \xb1 f$'),
     (25,b'\xf4 '+num(sy['directory']+1)+b'+i,\xaf f$(i)'),(26,b'\xf3 i'),
     (27,b'\xf4 '+num(sy['directory']+2)+b'+\xb1 f$,'+num(0))]
   lines += [
    (28,b'\xf4 '+num(sy['channel_only'])+b','+num(int(title=='SLOW'))),
    (30,b'\xf4 '+num(sy['control'])+b','+num(control)),
    (40,b'\xf1 r=\xc0 '+num(sy['run'])),(50,b'\xfb:\xf5 "JPEG VIEWER RESULT ";r')]
   def u32(address):
    peek=lambda offset:b'\xbe '+num(address+offset)
    return b'('+peek(0)+b'+'+num(256)+b'*('+peek(1)+b'+'+num(256)+b'*('+peek(2)+b'+'+num(256)+b'*'+peek(3)+b')))'
   lines += [(60,b'\xf5 "LAST DECODE MS ";'+u32(sy['decode_time'])+b'/'+num(1000)),
    (70,b'\xf5 "LAST CONVERT MS ";'+u32(sy['convert_time'])+b'/'+num(1000)),
    (80,b'\xf5 "READ + CONVERT MS ";'+u32(sy['prepare_time']))]
   (prefix/f'{title}.TAP').write_bytes(tape('JPEG '+name,basic(lines),0,10)+tape('JPGCLIENT',code))
  print(name,len(code),'bytes')
  lines=[(10,b'\xfd '+num(32767)),(20,b'\xef ""\xaf'),
   (30,b'\xf1 r=\xc0 '+num(sy['menu_browser'])),
   (40,b'\xfa r\xc9'+num(0)+b'\xcb \xf5 "JPEG MENU ERROR ";r'),(50,b'\xe2')]
  (prefix/'MENU.TAP').write_bytes(tape('JPEG MENU',basic(lines),0,10)+tape('JPGCLIENT',code))
  if name=='AUTO':
   # ECMVIEW convention: seconds=0 waits for a key. GO SUB 100 can be
   # reused from BASIC with f$ and t after the resident client is loaded.
   n=num
   lines=[(10,b'\xfd '+n(32767)),(20,b'\xef ""\xaf'),
    (30,b'\xf5 "JPEG SINGLE IMAGE VIEWER"'),
    (40,b'\xee "JPEG FILENAME ";f$'),
    (50,b'\xee "SECONDS (0 = KEY) ";t'),
    (60,b'\xfa t<'+n(0)+b'\xc5 t>'+n(65535)+b'\xc5 t\xc9\xba t\xcb \xec '+n(50)),
    (70,b'\xed '+n(100)),(80,b'\xe2'),
    (100,b'\xea DISPLAY f$ FOR t SECONDS; ZERO WAITS FOR KEY'),
    (110,b'\xfa \xb1 f$='+n(0)+b'\xc5 \xb1 f$>'+n(189)+b'\xcb \xf5 "INVALID FILENAME":\xfe'),
    (120,b'\xfa t<'+n(0)+b'\xc5 t>'+n(65535)+b'\xc5 t\xc9\xba t\xcb \xf5 "INVALID DISPLAY TIME":\xfe'),
    (130,b'\xeb i='+n(1)+b'\xcc \xb1 f$'),
    (140,b'\xf4 '+n(sy['directory']+1)+b'+i,\xaf f$(i)'),(150,b'\xf3 i'),
    (160,b'\xf4 '+n(sy['directory']+2)+b'+\xb1 f$,'+n(0)),
    (170,b'\xf4 '+n(sy['control'])+b','+n(2)),
    (180,b'\xfa t>'+n(0)+b'\xcb \xf4 '+n(sy['control'])+b','+n(3)),
    (190,b'\xf1 d=t*'+n(1000)),
    (200,b'\xeb i='+n(0)+b'\xcc '+n(3)),
    (210,b'\xf4 '+n(sy['single_delay_ms'])+b'+i,d-'+n(256)+b'*\xba (d/'+n(256)+b')'),
    (220,b'\xf1 d=\xba (d/'+n(256)+b')'),(230,b'\xf3 i'),
    (240,b'\xf1 r=\xc0 '+n(sy['run'])),
    (250,b'\xfa r\xc9'+n(0)+b'\xcb \xf5 "JPEG ERROR ";r'),(260,b'\xfe')]
   (prefix/'JPGVIEW.TAP').write_bytes(tape('JPGVIEW',basic(lines),0,10)+tape('JPGCLIENT',code))
 image=bytearray(16384);image[0x31f0:0x31f4]=b'MBPC'
 (out/'PicoCart JPEG.dck').write_bytes(bytes([0,0,0,0,0,2,3,0,0])+image)
 (out/'PicoCart JPEG.apc').write_bytes((ROOT/'build/image-viewer/PicoCart JPEG.apc').read_bytes())
if __name__=='__main__':main()
