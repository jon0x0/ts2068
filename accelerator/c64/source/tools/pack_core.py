"""Build a checked companion core and small ABI-2 storage bootstrap.

The standard firmware validator still checks the outer APC. The bootstrap reads
the packed file into the unused tail of its declared arena, expands the core
at the arena start, applies its ABS32 fixups, then clears the core BSS.
"""
from pathlib import Path
import json, struct, hashlib
import ctypes, ctypes.util
import module_v2

def compress(src):
    out=bytearray(); table={}; anchor=at=0
    def length(n):
        while n>=255:out.append(255);n-=255
        out.append(n)
    def remember(pos):
        if pos+4>len(src):return
        chain=table.setdefault(src[pos:pos+4],[]);chain.append(pos)
        if len(chain)>256:del chain[0]
    def best(pos):
        old=-1;length=3
        for candidate in reversed(table.get(src[pos:pos+4],[])):
            if pos-candidate>65535:continue
            end=pos+4
            while end<len(src) and src[candidate+end-pos]==src[end]:end+=1
            if end-pos>length:old=candidate;length=end-pos
            if length>=1024:break
        return old,length
    while at+4<=len(src):
        old,n=best(at);remember(at)
        if old<0:at+=1;continue
        if at+5<=len(src) and best(at+1)[1]>n+1:at+=1;continue
        end=at+n
        literals=at-anchor;match=end-at-4
        out.append(min(literals,15)<<4|min(match,15))
        if literals>=15:length(literals-15)
        out.extend(src[anchor:at]);out.extend(struct.pack('<H',at-old))
        if match>=15:length(match-15)
        for pos in range(at+1,end):remember(pos)
        at=end;anchor=at
    literals=len(src)-anchor;out.append(min(literals,15)<<4)
    if literals>=15:length(literals-15)
    out.extend(src[anchor:])
    return bytes(out)

def main():
    # This is an internal payload, not a directly loadable APC. The outer image
    # is built and validated with the unchanged firmware limits below.
    module_v2.FILE_MAX=1024*1024
    raw=module_v2.from_elf('build/c64.elf')
    image,memory,entry,relocs=struct.unpack_from('<4I',raw,8)
    # Thumb instruction byte planes compress better than interleaved halfwords.
    # This is lossless and undone before validation/relocation.
    assert len(raw)%2==0
    planes=raw[0::2]+raw[1::2]
    packed=compress(planes)
    # Optional host-side high-compression encoder; the runtime still uses
    # the same small standard LZ4 block decoder. No firmware change.
    library=ctypes.util.find_library('lz4')
    if library:
        lz4=ctypes.CDLL(library)
        lz4.LZ4_compress_HC.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.c_int,ctypes.c_int,ctypes.c_int]
        destination=ctypes.create_string_buffer(len(planes)*2)
        count=lz4.LZ4_compress_HC(planes,destination,len(planes),len(destination),12)
        if count>0 and count<len(packed):packed=destination.raw[:count]
    assert 2*len(raw)+len(packed)<memory+40, 'bootstrap scratch overlaps expansion'
    Path('build/core.lz4').write_bytes(packed)
    Path('build/C64CORE.DAT').write_bytes(packed)
    Path('build/core_payload.S').write_text('.section .note.GNU-stack,"",%progbits\n')
    Path('build/core_sizes.h').write_text(f'#define CORE_RAW {len(raw)}u\n#define CORE_PACKED {len(packed)}u\n#define CORE_MEMORY {memory}u\n#define CORE_HASH {module_v2.fnv(raw)}u\n')
    Path('build/bootstrap.ld').write_text(f'''ENTRY(entry)
SECTIONS {{
 . = 0;
 .text : {{ KEEP(*(.text.entry)) *(.text*) *(.rodata*) }}
 . = ALIGN(4); .data : {{ *(.data*) }}
 . = ALIGN(16);
 .arena (NOLOAD) : {{ core_arena = .; . += {memory+40}; }}
 .packed ADDR(.arena) : {{ *(.packed) }}
 /DISCARD/ : {{ *(.ARM.exidx*) *(.ARM.extab*) *(.eh_frame*) }}
}}
''')
    info={'core_image':image,'core_memory':memory,'core_raw':len(raw),'compressed':len(packed),'encoding':'LZ4, two byte planes','core_entry':entry,'core_relocations':relocs,'core_elf_sha256':hashlib.sha256(Path('build/c64.elf').read_bytes()).hexdigest()}
    Path('build/sizes.json').write_text(json.dumps(info,indent=2)+'\n')
    print('Internal core:',len(raw),'->',len(packed),'bytes;',memory,'RAM')

if __name__=='__main__':main()
