from pathlib import Path
p=Path('firmware/accelerator_format.h');s=p.read_text().replace('for(unsigned i=20;i<ACC_HEADER;i++)if(h[i])return 0;', 'if(target!=ACC_PICOCART&&acc_u32(h+20))return 0;\n for(unsigned i=24;i<ACC_HEADER;i++)if(h[i])return 0;');p.write_text(s)
p=Path('firmware/coprocessor.h');s=p.read_text().replace('int cp_staged_valid(void);','int cp_staged_valid(void);\nuint32_t cp_staged_binding(void);');p.write_text(s)
p=Path('firmware/coprocessor.c');s=p.read_text().replace('int cp_staged_valid(void){','uint32_t cp_staged_binding(void){return uploaded>=ACC_HEADER&&!memcmp(upload,"APC1",4)?acc_u32(upload+20):0;}\nint cp_staged_valid(void){');p.write_text(s)
p=Path('firmware/picocart/coproc'+'essor_cart.h');s=p.read_text().replace('const char *name,uint32_t *hash,unsigned *length','const char *name,uint32_t cart_hash,uint32_t *hash,unsigned *length');p.write_text(s)
p=Path('firmware/picocart/algorithm_store.c');s=p.read_text().replace('const char *name,uint32_t *hash,unsigned *length','const char *name,uint32_t cart_hash,uint32_t *hash,unsigned *length').replace(' cp_write(0x22,1);', ' if(acc_u32(header+20)&&acc_u32(header+20)!=cart_hash){result=-5;goto done;}\n cp_write(0x22,1);');p.write_text(s)
p=Path('firmware/picocart/coproc'+'essor_cart.c');s=p.read_text().replace('#include "coprocessor.h"', '#include "coprocessor.h"\n#include "accelerator_format.h"').replace('static uint32_t pending_hash,applied_hash;', 'static uint32_t pending_hash,applied_hash,cart_hash;');s=s.replace('applied_hash=0;applied_length=0;', '''applied_hash=0;applied_length=0;
 cart_hash=acc_fnv(image,65536);
 /* v1 cart layout is ROM chunk 4, RAM chunk 5. */
 cart_hash=(cart_hash^0x30)*16777619u;cart_hash=(cart_hash^0x20)*16777619u;''');# Need actual chunks/ram hash passed for custom cart: v1 restricted to this layout in packer.
s=s.replace('pc_store_stage(support_name,&hash,&length)', 'pc_store_stage(support_name,cart_hash,&hash,&length)');s=s.replace('  host_upload=false;cp_write(0x22,2);', '  host_upload=false;\n  if(cp_staged_valid()&&cp_staged_binding()&&cp_staged_binding()!=cart_hash){error=9;break;}\n  cp_write(0x22,2);');p.write_text(s)
p=Path('firmware/picocart/CMakeLists.txt');s=p.read_text().replace('add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/rom_image.h', 'if(EXISTS "${ROM_IMAGE}")\n    set(ROM_IMAGE_DEP "${ROM_IMAGE}")\nendif()\nadd_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/rom_image.h',1).replace('DEPENDS ${CMAKE_CURRENT_LIST_DIR}/mkimage.py VERBATIM)', 'DEPENDS ${CMAKE_CURRENT_LIST_DIR}/mkimage.py ${ROM_IMAGE_DEP} VERBATIM)',1);p.write_text(s)
p=Path('tools/algorithm.py');s=p.read_text().replace('validate(module)\n magic,extension', 'validate(module)\n if module[:4] not in (b\'MBP1\',b\'MBNA\'):raise ValueError(\'Expected an unwrapped module\')\n magic,extension');s=s.replace('data[20:32]!=bytes(12)', '(actual!=\'picocart\' and data[20:24]!=bytes(4)) or data[24:32]!=bytes(8)');# parentheses precedence must be repaired below
s=s.replace("if version!=1 or size!=32 or caps&~TARGETS[actual][2] or (actual!='picocart' and data[20:24]!=bytes(4)) or data[24:32]!=bytes(8) or n!=len(data)-32 or checksum!=fnv(data[32:]):", "if version!=1 or size!=32 or caps&~TARGETS[actual][2] or (actual!='picocart' and data[20:24]!=bytes(4)) or data[24:32]!=bytes(8) or n!=len(data)-32 or checksum!=fnv(data[32:]):")
s=s.replace("n=sub.add_parser('bundle');n.add_argument('module');n.add_argument('--output',required=True)", "n=sub.add_parser('bundle');n.add_argument('module');n.add_argument('--output',required=True);n.add_argument('--dck')")
s=s.replace("prefix=Path(a.output);prefix.with_suffix('.apc').write_bytes(data);prefix.with_suffix('.dck').write_bytes((BUILD/'COPROC.DCK').read_bytes());", "dck=Path(a.dck).read_bytes() if a.dck else (BUILD/'COPROC.DCK').read_bytes();binding=dck_hash(dck)\n   data=bytearray(data);struct.pack_into('<I',data,20,binding)\n   prefix=Path(a.output);prefix.with_suffix('.apc').write_bytes(data);prefix.with_suffix('.dck').write_bytes(dck);")
point=s.index('\ndef main():');s=s[:point]+'''
def dck_hash(data):
 if len(data)<9 or data[:9]!=bytes([0,0,0,0,0,2,3,0,0]) or len(data)!=16393:raise ValueError('v1 accelerator cartridge requires ROM chunk 4 and RAM chunk 5 only')
 image=bytearray(b'\\xff'*65536);image[32768:49152]=data[9:]
 if image[0xb1f0:0xb1f4]!=b'MBPC':raise ValueError('Cartridge does not declare the v1 coprocessor mailbox layout')
 return fnv(image+bytes([0x30,0x20]))
''' +s[point:];p.write_text(s)
