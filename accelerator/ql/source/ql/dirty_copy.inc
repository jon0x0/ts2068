; Changed-row transport QD01. Pixel/attribute production is unchanged.
copy_dirty:
    ld hl,0b140h
    ld de,dirty_magic
    ld b,4
dirty_check:
    ld a,(de)
    cp (hl)
    jp nz,failed
    inc hl
    inc de
    djnz dirty_check
    ld de,dirty_mask
    ld bc,24
    ldir
    ld hl,dirty_mask
    ld b,24
    xor a
dirty_any_loop:
    or (hl)
    inc hl
    djnz dirty_any_loop
    ld (dirty_any),a
    ret z
    xor a
    ld (dirty_y),a
dirty_row_loop:
    ld a,(dirty_y)
    and 7
    ld b,a
    ld a,1
    jr z,dirty_bit_ready
dirty_bit_loop:
    add a,a
    djnz dirty_bit_loop
dirty_bit_ready:
    ld c,a
    ld a,(dirty_y)
    rrca
    rrca
    rrca
    and 31
    ld e,a
    ld d,0
    ld hl,dirty_mask
    add hl,de
    ld a,(hl)
    and c
    jp z,dirty_next_row
    ld a,(dirty_y)
    and 038h
    rlca
    rlca
    ld l,a
    ld a,(dirty_y)
    and 0c0h
    rrca
    rrca
    rrca
    ld h,a
    ld a,(dirty_y)
    and 7
    or h
    or 080h
    ld h,a
    ld d,a
    ld e,l
    ld a,d
    sub 040h
    ld d,a
    push hl
    push de
    ld bc,32
    ldir
    pop de
    pop hl
    ld a,h
    add a,018h
    ld h,a
    ld a,d
    add a,020h
    ld d,a
    ld bc,32
    ldir
dirty_next_row:
    ld a,(dirty_y)
    inc a
    ld (dirty_y),a
    cp 192
    jp nz,dirty_row_loop
    ld a,(dirty_any)
    or a
    ret
if VIDEO_MODE = 7
copy_dirty_attributes:
    ld hl,08040h
    ld (dirty_src),hl
    ld hl,05800h
    ld (dirty_dst),hl
    xor a
    ld (dirty_y),a
dirty_attr_loop:
    ld a,(dirty_y)
    ld e,a
    ld d,0
    ld hl,dirty_mask
    add hl,de
    ld a,(hl)
    or a
    jr z,dirty_attr_next
    ld hl,(dirty_src)
    ld de,(dirty_dst)
    push hl
    push de
    ld bc,32
    ldir
    pop de
    pop hl
    ld a,h
    add a,3
    ld h,a
    ld a,d
    add a,020h
    ld d,a
    ld bc,32
    ldir
dirty_attr_next:
    ld hl,(dirty_src)
    ld de,32
    add hl,de
    ld (dirty_src),hl
    ld hl,(dirty_dst)
    add hl,de
    ld (dirty_dst),hl
    ld a,(dirty_y)
    inc a
    ld (dirty_y),a
    cp 24
    jr nz,dirty_attr_loop
    ret
endif
dirty_magic: db 'QD01'
dirty_mask: defs 24,0
dirty_any: db 0
dirty_y: db 0
dirty_src: dw 0
dirty_dst: dw 0
