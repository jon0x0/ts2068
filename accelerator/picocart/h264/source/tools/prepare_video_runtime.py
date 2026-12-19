"""Apply the additive experimental video transport to a fresh runtime checkout."""
from pathlib import Path
import argparse

def prepare(root):
 def edit(name,before,after):
  p=root/name;s=p.read_text()
  if after in s:return
  if before.startswith('memory[M+3]=error?') and '"VID1"' in s:return
  if 'static uint8_t bulk_input[4096]' in after and 'static uint8_t bulk_input[4096]' in s:
   start=s.index('static uint8_t bulk_input[4096]')
   end=s.index('static unsigned uploaded,cursor,entry_offset,module_memory;',start)+len('static unsigned uploaded,cursor,entry_offset,module_memory;')
   p.write_text(s[:start]+after+s[end:]);return
  if 'CP_VIDEO_STREAM' in after and before=='dt,period_ms,input,sizeof input,keys,1,0};' and 'dt,period_ms,bulk_bytes?bulk_input:input' in s:
   old='dt,period_ms,bulk_bytes?bulk_input:input,bulk_bytes?bulk_bytes:sizeof input,keys,1,0};\n bulk_bytes=0;'
   p.write_text(s.replace(old,after,1));return
  if 'case 29:' in after and 'case 29:' in s:
   start=s.index('#ifdef CP_VIDEO_STREAM\n case 29:')
   end=s.index(' case 13:',start)+len(' case 13:')
   p.write_text(s[:start]+after+s[end:]);return
  if before not in s:raise ValueError(f'Unexpected runtime source: {name}')
  p.write_text(s.replace(before,after,1))
 edit('firmware/runtime_limits.h','#define AC_MODULE_FILE_MAX 32768u','#ifdef CP_VIDEO_STREAM\n#define AC_MODULE_FILE_MAX 69632u\n#else\n#define AC_MODULE_FILE_MAX 32768u\n#endif')
 edit('firmware/coprocessor.c','static uint8_t upload[CP_PROGRAM_MAX];',
      '#ifdef CP_SHARED_UPLOAD\nextern uint8_t *pc_upload_workspace(void);\nstatic uint8_t *upload;\n#else\nstatic uint8_t upload[CP_PROGRAM_MAX];\n#endif')
 edit('firmware/coprocessor.c','if(command==1){uploaded=0;',
      'if(command==1){\n#ifdef CP_SHARED_UPLOAD\n upload=pc_upload_workspace();\n#endif\n uploaded=0;')
 edit('firmware/coprocessor.c','if(upload_failed)return 0;','if(upload_failed||!uploaded)return 0;')
 edit('firmware/romemu/main.c','static union {cart_image_t staged_image;cart_image_t menu_image;} workspace;',
      '#include "runtime_limits.h"\nstatic union {cart_image_t staged_image;cart_image_t menu_image;uint8_t module_upload[AC_MODULE_FILE_MAX];} workspace;')
 edit('firmware/romemu/main.c','static bool staged_pending;',
      '''static bool staged_pending;
/* Preserve the pending next-boot cartridge before module staging reuses the
 * transient workspace. The live bus image is a separate immutable snapshot. */
uint8_t *pc_upload_workspace(void){
 if(staged_pending){memcpy(&cart,&staged,sizeof cart);staged_pending=false;}
 return workspace.module_upload;
}''')
 # Same 208 KiB arena; legacy allocation limits and API remain intact.
 edit('firmware/coprocessor.c','static unsigned uploaded,cursor,entry_offset,module_memory;',
      '#ifdef CP_VIDEO_STREAM\nstatic uint8_t bulk_input[4096];\nstatic unsigned bulk_bytes;\nvoid cp_set_video_input(const uint8_t *p,unsigned n){\n if(n<=sizeof bulk_input){memcpy(bulk_input,p,n);bulk_bytes=n;}\n}\n#endif\nstatic unsigned uploaded,cursor,entry_offset,module_memory;')
 edit('firmware/coprocessor.c','dt,period_ms,input,sizeof input,keys,1,0};',
      '''dt,period_ms,
#ifdef CP_VIDEO_STREAM
 bulk_bytes?bulk_input:input,bulk_bytes?bulk_bytes:sizeof input,
#else
 input,sizeof input,
#endif
 keys,1,0};
#ifdef CP_VIDEO_STREAM
 bulk_bytes=0;
#endif''')
 edit('firmware/coprocessor.h','#define COPROCESSOR_H','#define COPROCESSOR_H\nvoid cp_set_video_input(const unsigned char *,unsigned);')
 # Command 29 is separate: old packet command 12 remains limited to 64.
 edit('firmware/romemu/coprocessor_cart.c',' case 13:',
      '''#ifdef CP_VIDEO_STREAM
 case 29:
  if(host_upload||prepared||length<4||length>4096){error=6;break;}
  if(pending){cp_write(0x22,2);cp_poll();pending=false;if(cp_read(0x22)==3)break;generation++;needs_module=false;}
  if(needs_module){error=7;break;}
  cp_set_video_input((const uint8_t *)memory+0x8000,length);
  cp_write(0x22,3);cp_poll();
  memcpy((void *)(memory+M+0x30),cp_frame_data(),16);break;
#endif
 case 13:''')
 # Private extension signature at B12C..B12F, untouched by legacy hosts.
 edit('firmware/romemu/coprocessor_cart.c','memory[M+3]=error?error:override==254?0:cp_read(0x23);',
      'memory[M+3]=error?error:override==254?0:cp_read(0x23);\n#ifdef CP_VIDEO_STREAM\n memcpy((void *)(memory+M+0x2c),"VID1",4);\n#endif')
 edit('firmware/romemu/CMakeLists.txt','add_executable(romemu ', 'option(EXPERIMENTAL_VIDEO_STREAM "Bulk H264 video input; legacy API unchanged" OFF)\nadd_executable(romemu ')
 edit('firmware/romemu/CMakeLists.txt','option(EXPERIMENTAL_68008_BUS', 'if(EXPERIMENTAL_VIDEO_STREAM)\n target_compile_definitions(romemu PRIVATE CP_VIDEO_STREAM=1 CP_SHARED_UPLOAD=1 PICO_STACK_SIZE=0x1000)\nendif()\noption(EXPERIMENTAL_68008_BUS')
 from prepare_video_bus_yield import prepare as bus_yield
 bus_yield(root)

if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('runtime',type=Path);a=p.parse_args();prepare(a.runtime)
