from pathlib import Path
p=Path('tools/generate_picocart_client.py');s=p.read_text();s=s.replace("s=s.replace('    in a,(0ffh)","s=s.replace('start:\\n','start:\\n    di\\n',1)\ns=s.replace('    in a,(0ffh)",1)
point=s.index("Path('host/picocart_client.asm').write_text(s)")
s=s[:point]+'''s=s.replace('module_loaded:\\n    call joystick_init','module_loaded:\\n    call private_irq_init\\n    call joystick_init')
s=s.replace('ld hl,(23672)','ld hl,(private_ticks)')
s=s.replace('    ld b,a\\n    xor a\\n    inc b\\ncalc_dt:', '    or a\\n    jr nz,dt_nonzero\\n    inc a\\ndt_nonzero:\\n    ld b,a\\n    xor a\\ncalc_dt:')
s=s.replace('return:\\n    ld a,(saved_hsr)', 'return:\\n    di\\n    ld a,(saved_hsr)')
s=s.replace('    ld sp,(saved_sp)\\n    ret', '    ld sp,(saved_sp)\\n    call private_irq_restore\\n    ret',1)
s=s.replace('saved_hsr: db 0', """private_irq_init:
    ld a,i
    ld (saved_i),a
    ld hl,0
    ld (private_ticks),hl
    ld (last_tick),hl
    ld a,0c3h
    ld (0d1d1h),a
    ld hl,private_isr
    ld (0d1d2h),hl
    ld hl,0d800h
    ld de,0d801h
    ld bc,256
    ld (hl),0d1h
    ldir
    ld a,0d8h
    ld i,a
    im 2
    ld a,1
    ld (private_irq_active),a
    ei
    ret
private_isr:
    push af
    push hl
    ld hl,(private_ticks)
    inc hl
    ld (private_ticks),hl
    pop hl
    pop af
    ei
    reti
private_irq_restore:
    ld a,(private_irq_active)
    or a
    jr z,restore_iff
    ld a,(saved_i)
    ld i,a
    im 1
    xor a
    ld (private_irq_active),a
restore_iff:
    ld a,(cart_mode)
    or a
    ret nz
    ei
    ret
saved_i: db 0
private_irq_active: db 0
private_ticks: dw 0
cart_mode: db 0
saved_hsr: db 0""")
''' +s[point:];p.write_text(s)
p=Path('tools/cart_entry.py');s=p.read_text().replace('    ei\n    call prepare\n    call start', '    ld a,1\n    ld (cart_mode),a\n    ld a,2\n    out (0ffh),a\n    call start').replace('    push bc\n    call cleanup\n    pop bc\n','');p.write_text(s)
