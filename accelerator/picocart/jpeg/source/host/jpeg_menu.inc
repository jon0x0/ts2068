; BASIC-facing directory menu. Twelve full filenames per page in HOME A000.
; Re-scan with menu_skip to page through directories without a fixed file limit.
menu_scan:
    di
    call disk_home
    call menu_reset
    xor a
    ld (dir_left),a
    ld (menu_count),a
    ld (menu_more),a
    ld hl,(menu_skip)
    ld (menu_left),hl
    ld hl,directory
    ld de,mode_r
    ld a,201
    call f_open
    jr c,menu_fail
    ld hl,0a000h
    ld (menu_dest),hl
    ld (menu_base),hl
menu_scan_loop:
    call menu_read_name
    jr c,menu_close_fail
    ld a,b
    or c
    jr z,menu_close
    ld hl,(menu_left)
    ld a,h
    or l
    jr z,menu_keep
    dec hl
    ld (menu_left),hl
    jr menu_scan_loop
menu_keep:
    ld a,(menu_count)
    cp 12
    jr z,menu_extra
    ld hl,filename
    ld de,(menu_dest)
    ld bc,192
    ldir
    ld (menu_dest),de
    ld hl,menu_count
    inc (hl)
    jr menu_scan_loop
menu_extra:
    ld a,1
    ld (menu_more),a
menu_close:
    ld a,201
    call f_close
    jr c,menu_fail
    call release_cart
    ld a,(menu_count)
    ld c,a
    ld b,0
    ei
    ret
menu_close_fail:
    ld a,201
    call f_close
menu_fail:
    call release_cart
    ld bc,65535
    ei
    ret
menu_read_name:
    ld hl,filename
    ld (name_ptr),hl
    xor a
    ld (name_length),a
menu_name_loop:
    call dir_byte
    ret c
    ld a,b
    or a
    jr z,menu_name_eof
    ld a,c
    cp 13
    jr z,menu_name_ready
    ld a,(name_length)
    cp 189
    jr nc,menu_name_long
    inc a
    ld (name_length),a
    ld hl,(name_ptr)
    ld (hl),c
    inc hl
    ld (name_ptr),hl
    jr menu_name_loop
menu_name_ready:
    ld a,(name_length)
    or a
    jr z,menu_read_name
    ld hl,(name_ptr)
    ld (hl),0
    dec hl
    ld a,(hl)
    cp '/'
    jr z,menu_read_name
    ld bc,1
    or a
    ret
menu_name_eof:
    ld a,(name_length)
    or a
    jr nz,menu_name_ready
    ld bc,0
    ret
menu_name_long:
    scf
    ret
menu_select:
    ld a,(menu_choice)
    or a
    jr z,menu_invalid
    ld b,a
    ld a,(menu_count)
    cp b
    jr c,menu_invalid
    ld a,b
    dec a
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld d,h
    ld e,l
    add hl,hl
    add hl,de
    ld de,(menu_base)
    add hl,de
    ld de,directory+2
    call str_copy
    ld bc,0
    ret
menu_invalid:
    ld bc,1
    ret
menu_reset:
    ld hl,menu_pattern
    ld de,directory
    call str_copy
    ld bc,0
    ret
menu_pattern: db 'd:*.jpg',0
menu_skip: dw 0
menu_left: dw 0
menu_dest: dw 0
menu_count: db 0
menu_more: db 0
menu_choice: db 0
menu_base: dw 0a000h
