; TS2068 AY port A: selectors 1=left, 2=right; active-low U/D/L/R/fire.
; QL CTL1 shares cursor keys + Space; CTL2 shares F4/F2/F1/F3/F5.
joystick_save:
    ld a,7
    out (0f5h),a
    in a,(0f6h)
    ld (joystick_mixer),a
    and 191
    out (0f6h),a
    ret
joystick_restore:
    ld a,7
    out (0f5h),a
    ld a,(joystick_mixer)
    out (0f6h),a
    ret
joystick_toggle:
    ld a,(joystick_swap)
    xor 1
    ld (joystick_swap),a
    ret
joystick_read:
    ld a,14
    out (0f5h),a
    ld bc,01f6h
    in d,(c)
    inc b
    in e,(c)
    ld a,(joystick_swap)
    or a
    jr z,joystick_map
    ld a,d
    ld d,e
    ld e,a
joystick_map:
    push de
    ld a,d
    cpl
    ld d,a
    ld hl,joystick_ctl1
    call joystick_bits
    ld a,(0b183h)
    or e
    ld (0b183h),a
    pop de
    ld a,e
    cpl
    ld d,a
    ld hl,joystick_ctl2
    call joystick_bits
    ld a,(0b182h)
    or e
    ld (0b182h),a
    ret
joystick_bits:
    ld b,8
    ld e,0
joystick_bit:
    srl d
    jr nc,joystick_next
    ld a,e
    or (hl)
    ld e,a
joystick_next:
    inc hl
    djnz joystick_bit
    ret
joystick_ctl1: db 4,128,2,16,0,0,0,64
joystick_ctl2: db 1,8,2,16,0,0,0,32
joystick_swap: db 0
joystick_mixer: db 0
