from pathlib import Path
p=Path('tools/generate_picocart_client.py');s=p.read_text().replace('compiled_sp: dw 0\ncopy_memory:', '''compiled_sp: dw 0
compiled_return:
    ld a,030h
    out (0f4h),a
    ei
    ret
copy_memory:''');p.write_text(s)
p=Path('firmware/picocart/compiled_frame.inc');s=p.read_text().replace(' uint8_t finish[]={0x3e,0x30,0xd3,0xf4,0xfb,0xc9};code_emit(finish,sizeof finish);',' code_word(0xc3,compiled_sp_addr+2); /* Return to HOME before unmapping DOCK. */');p.write_text(s)
