from pathlib import Path
p=Path('firmware/coprocessor.h');s=p.read_text().replace('void cp_poll(void);','void cp_poll(void);\nconst uint8_t *cp_frame_data(void);\nuint32_t cp_time_us(void);');p.write_text(s)
p=Path('firmware/coprocessor.c');s=p.read_text().replace('static uint32_t elapsed,sequence;','static uint32_t elapsed,sequence;\nconst uint8_t *cp_frame_data(void){return frame;}\nuint32_t cp_time_us(void){return micros();}');p.write_text(s)
p=Path('firmware/picocart/coprocessor_cart.c');s=p.read_text().replace('static bool frame_published;','''static bool frame_published,prepared,compiled_mode;
static uint16_t compiled_sp_addr;
static uint32_t previous_run_us;
#include "compiled_frame.inc"''')
s=s.replace('store_seen=false;frame_published=false;','store_seen=false;frame_published=false;prepared=false;compiled_mode=false;previous_run_us=0;',1)
s=s.replace('memory[M+7]=1;', 'memory[M+7]=15;')
a=s.index('   for(unsigned row=0;row<192;row++){memory[0xb200');b=s.index('\n  }\n  break;',a);body=s[a:b]
# body contains normal palette publish too, split it into helper outside pc_poll.
s=s[:a]+'''   prepared=true;
   if(command==3){present_frame();prepared=false;}''' +s[b:]
helper='''static void present_frame(void){
 if(compiled_mode){compile_frame(cp_frame_data());}
 else{
''' +body[:body.index('   cp_write(0x22,4);for(unsigned i=0;i<64;')]+'''
 }
 cp_write(0x22,4);for(unsigned i=0;i<64;i++)memory[M+0x40+i]=cp_read(0x25);
}
'''
i=s.index('void pc_poll(void)');s=s[:i]+helper+s[i:]
s=s.replace('frame_published=false;last_request=0;', 'frame_published=false;prepared=false;compiled_mode=false;previous_run_us=0;last_request=0;',1)
s=s.replace('case 1:frame_published=false;', 'case 1:prepared=false;frame_published=false;',1)
s=s.replace(' case 3:\n', ''' case 10:
  if(!prepared){error=6;break;}
  present_frame();prepared=false;break;
 case 11:
  compiled_sp_addr=memory[M+0x16]|(unsigned)memory[M+0x17]<<8;
  if(compiled_sp_addr<0xc000||compiled_sp_addr>0xdffe){error=6;break;}
  compiled_mode=true;frame_published=false;break;
 case 9:
  if(prepared){error=7;break;}
  /* Render into the internal frame; the live DOCK stream stays immutable. */
 case 3:
''',1)
s=s.replace('  cp_write(0x2d,keys);cp_write(0x2e,dt);', '''  if(compiled_mode){
   uint32_t now=cp_time_us();
   if(previous_run_us){unsigned ms=(now-previous_run_us)/1000;dt=ms<10?10:ms>240?240:ms;}
   previous_run_us=now;
  }
  cp_write(0x2d,keys);cp_write(0x2e,dt);''',1)
s=s.replace('started=false;frame_published=false;break;', 'started=false;prepared=false;compiled_mode=false;frame_published=false;break;',1)
p.write_text(s)
