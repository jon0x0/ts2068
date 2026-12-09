from pathlib import Path
p=Path('tests/test_frame_loop.js');s=p.read_text();s += '''\nlet pads=[];context.navigator={getGamepads:()=>pads};\nassert.equal(context.gamepadKeys(),0);\npads=[{connected:true,axes:[-1,-1],buttons:[{pressed:true}]}];assert.equal(context.gamepadKeys(),25);\npads=[{connected:true,axes:[0,1],buttons:[]}];assert.equal(context.gamepadKeys(),4);\npads=[{connected:true,axes:[.1,-.1],buttons:[]}];assert.equal(context.gamepadKeys(),0);\nconsole.log('USB gamepad roll, aircraft pitch, throttle and deadzone: PASS');\n''';p.write_text(s)
p=Path('tests/test_runtime.c');s=p.read_text().replace('#include "coprocessor.h"','#include "coprocessor.h"\n#include "accelerator_format.h"');point=s.index(' puts("native checksum');s=s[:point]+''' unsigned char envelope[41]={0};memcpy(envelope,"AMB1",4);envelope[4]=1;envelope[6]=32;envelope[8]=ACC_ECM|ACC_BANK_RAM;envelope[12]=9;memcpy(envelope+32,module,9);
 uint32_t h=acc_fnv(module,9);for(unsigned i=0;i<4;i++)envelope[16+i]=h>>(i*8);
 cp_write(0x22,1);cp_poll();for(unsigned i=0;i<41;i++)cp_write(0x24,envelope[i]);cp_write(0x22,2);cp_poll();assert(cp_read(0x22)==0);
 memcpy(envelope,"APC1",4);cp_write(0x22,1);cp_poll();for(unsigned i=0;i<41;i++)cp_write(0x24,envelope[i]);cp_write(0x22,2);cp_poll();assert(cp_read(0x23)==1);
 cp_write(0x22,3);cp_poll();assert(cp_read(0x22)==2); // last good AMB still runs
 memcpy(envelope,"APV1",4);cp_write(0x22,1);cp_poll();for(unsigned i=0;i<41;i++)cp_write(0x24,envelope[i]);cp_write(0x22,2);cp_poll();assert(cp_read(0x23)==1);
 puts("Megabank target envelopes, wrong-device rejection and active-module retention: PASS");
''' +s[point:];p.write_text(s)
