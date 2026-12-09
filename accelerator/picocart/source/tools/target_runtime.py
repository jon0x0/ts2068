from pathlib import Path
p=Path('firmware/coprocessor.c');s=p.read_text().replace('#include "module_abi.h"','#include "module_abi.h"\n#include "accelerator_format.h"\n#ifndef CP_DEVICE_TARGET\n#define CP_DEVICE_TARGET ACC_MEGABANK\n#endif');a=s.index('int cp_staged_valid(void){');b=s.index('\nvoid cp_poll',a);s=s[:a]+'''static unsigned module_offset(void){
 return uploaded>=ACC_HEADER && (upload[0]=='A'||upload[0]=='P')?ACC_HEADER:0;
}
int cp_staged_valid(void){
 unsigned offset=module_offset(),length=uploaded;
 if(offset){
  unsigned n;uint32_t checksum;
  uint32_t caps=CP_DEVICE_TARGET==ACC_PICOCART?ACC_PICOCART_CAPS:ACC_MEGABANK_CAPS;
  if(!acc_header(upload,CP_DEVICE_TARGET,caps,&n,&checksum)||n!=uploaded-ACC_HEADER||acc_fnv(upload+ACC_HEADER,n)!=checksum)return 0;
  length=n;
 }
 const uint8_t *data=upload+offset;
 if(length>=16 && !memcmp(data,"MBNA",4)){
  unsigned n=le16(data+6);
  uint32_t expected=acc_u32(data+8);
  if(data[4]!=1||data[5]!=1||n<2||n!=length-16||data[12]||data[13]||data[14]||data[15]||checksum(data+16,n)!=expected)return 0;
  return 2;
 }
 return length==9 && !memcmp(data,"MBP1",4) && data[4]==0x10 && data[5]==0x20 && (data[6]==1||data[6]==2) && data[7]==0x30 && data[8]==0xff;
}
''' +s[b:];s=s.replace('memcpy(program,upload,uploaded);program_len=uploaded;', 'unsigned offset=module_offset();program_len=uploaded-offset;memcpy(program,upload+offset,program_len);');p.write_text(s)
p=Path('firmware/accelerator_format.h');s=p.read_text().replace('*length<=16384;', '*length<=16384-ACC_HEADER;');p.write_text(s)
p=Path('firmware/picocart/algorithm_store.c');s=p.read_text().replace('n>ACC_HEADER+CP_PROGRAM_MAX','n>CP_PROGRAM_MAX');p.write_text(s)
p=Path('firmware/picocart/CMakeLists.txt');s=p.read_text().replace('PICO_STDIO_USB_ENABLE_RESET_VIA_VENDOR_INTERFACE=1','CP_DEVICE_TARGET=1\n    PICO_STDIO_USB_ENABLE_RESET_VIA_VENDOR_INTERFACE=1');p.write_text(s)
p=Path('tools/algorithm.py');s=p.read_text();s=s.replace('MAXIMUM=16384','''MAXIMUM=16384
TARGETS={'picocart':(b'APC1','.apc',7),'megabank':(b'AMB1','.amb',11),'picovideo':(b'APV1','.apv',17)}
def envelope(module,target,requires=1):
 validate(module)
 magic,extension,caps=TARGETS[target]
 if requires&~caps:raise ValueError('Unsupported capability requirements for '+target)
 data=magic+struct.pack('<HHIII',1,32,requires,len(module),fnv(module))+bytes(12)+module
 if len(data)>MAXIMUM:raise ValueError('Accelerator including its headers exceeds 16 KB')
 return data
''');s=s.replace('def validate(data):\n if data[:4]==b\'MBP1\':', '''def validate(data,target=None):
 if data[:4] in [v[0] for v in TARGETS.values()]:
  actual=next(k for k,v in TARGETS.items() if v[0]==data[:4])
  if target and target!=actual:raise ValueError('Accelerator target mismatch: '+actual+' vs '+target)
  if len(data)<41:raise ValueError('Truncated accelerator envelope')
  version,size,caps,n,checksum=struct.unpack_from('<HHIII',data,4)
  if version!=1 or size!=32 or caps&~TARGETS[actual][2] or data[20:32]!=bytes(12) or n!=len(data)-32 or checksum!=fnv(data[32:]):raise ValueError('Invalid accelerator header/capabilities/checksum')
  validate(data[32:])
 elif data[:4]==b'MBP1':''');s=s.replace(' validate(module)\n stem=', ' validate(module,target)\n stem=');s=s.replace("n=sub.add_parser('runner');", "n=sub.add_parser('wrap');n.add_argument('module');n.add_argument('--target',choices=list(TARGETS),required=True);n.add_argument('--requires',type=lambda s:int(s,0),default=1);n.add_argument('--output',required=True)\n n=sub.add_parser('bundle');n.add_argument('module');n.add_argument('--output',required=True)\n n=sub.add_parser('runner');");s=s.replace("elif a.command=='pack':out=", "elif a.command=='wrap':out=envelope(Path(a.module).read_bytes(),a.target,a.requires)\n  elif a.command=='bundle':\n   data=Path(a.module).read_bytes();validate(data,'picocart')\n   if data[:4]!=b'APC1':raise ValueError('Menu bundles require a targeted .apc')\n   prefix=Path(a.output);prefix.with_suffix('.apc').write_bytes(data);prefix.with_suffix('.dck').write_bytes((BUILD/'COPROC.DCK').read_bytes());print('Menu pair:',prefix.with_suffix('.dck'),prefix.with_suffix('.apc'));return\n  elif a.command=='pack':out=");p.write_text(s)
