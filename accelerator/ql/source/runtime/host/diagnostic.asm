; Cold-boot TS2068 diagnostics for the paired ACX resource/memory probes.
; All executing code/stack live in HOME C000+ while DOCK 8000-BFFF is mapped.
org 0c000h
start:
    di
    ld sp,0dff0h
    ; Restore stock bitmap output even after an earlier PicoVideo application.
    ld bc,0bf3bh
    ld a,64
    out (c),a
    ld b,0ffh
    xor a
    out (c),a
    ld bc,0bf3bh
    ld a,67
    out (c),a
    ld b,0ffh
    xor a
    out (c),a
    xor a
    out (0ffh),a
    out (0feh),a
    ld (status),a
    ld (row),a
    ld (column),a
    ld hl,04000h
    ld de,04001h
    ld bc,6143
    ld (hl),a
    ldir
    ld hl,05800h
    ld de,05801h
    ld bc,767
    ld (hl),7
    ldir
    ld a,030h
    out (0f4h),a
    ld hl,title
    call puts
    call newline
    ld hl,hello
    ld de,0b1f8h
    ld bc,8
    ldir
    ld bc,0
hello_wait:
    ld a,(0b100h)
    cp 0c7h
    jr z,hello_ok
    dec bc
    ld a,b
    or c
    jr nz,hello_wait
    jp failed
hello_ok:
    ld a,(0b111h)
    ld (request),a
    ld a,(0b107h)
    and 0c0h
    cp 0c0h
    jp nz,failed
    ld a,19
    call command
    jp c,failed
    ld hl,08000h
    ld de,acl_magic
    call check4
    jp nz,failed
    ld a,3
    call command
    jp c,failed
    call copy_reply
    ; A second native call must preserve and verify the allocated data.
    ld a,3
    call command
    jp c,failed
    call copy_reply
    ld hl,reply
    ld de,memory_magic
    call check4
    jr nz,check_resource
    ld hl,reply+4
    call zero4
    jp nz,failed
    ld hl,reply+24
    ld de,phase_two
    call check4
    jp nz,failed
    ld hl,reply+40
    ld de,allocation_bytes
    call check4
    jp nz,failed
    ld hl,memory_title
    jr show_type
check_resource:
    ld hl,reply
    ld de,resource_magic
    call check4
    jp nz,failed
    ld hl,reply+4
    ld de,file_limit
    call check4
    jp nz,failed
    ld hl,reply+8
    ld de,arena_limit
    call check4
    jp nz,failed
    ld hl,resource_title
show_type:
    call puts
    call newline
    ld a,20
    call command
    jp c,failed
    ld hl,08000h
    ld de,pool_magic
    call check4
    jp nz,failed
    ld hl,08000h
    ld de,pool_reply
    ld bc,64
    ldir
    ld hl,pass_text
    call puts
    call newline
    ld hl,module_text
    call puts
    ld hl,pool_reply+36
    call hex32
    call newline
    ld hl,total_text
    call puts
    ld hl,pool_reply+20
    call hex32
    call newline
    ld hl,free_text
    call puts
    ld hl,pool_reply+24
    call hex32
    call newline
    ld hl,largest_text
    call puts
    ld hl,pool_reply+28
    call hex32
    call newline
    ld hl,count_text
    call puts
    ld hl,pool_reply+40
    call hex32
    call newline
    ld hl,hex_text
    call puts
    call newline
    ld a,4
    out (0feh),a
    ld a,1
    ld (status),a
    jr wait_exit
failed:
    ld hl,fail_text
    call puts
    call newline
    ld a,2
    out (0feh),a
    ld (status),a
wait_exit:
    ld hl,exit_text
    call puts
exit_loop:
    ld bc,0bffeh
    in a,(c)
    bit 4,a
    jr nz,exit_loop
    ld a,8
    call command
    xor a
    out (0f4h),a
    out (0ffh),a
    jp 0
command:
    ld (0b110h),a
    ld a,(request)
    inc a
    ld (request),a
    ld (0b111h),a
    ld d,4
    ld bc,0
command_wait:
    ld a,(request)
    ld hl,0b104h
    cp (hl)
    jr z,command_done
    dec bc
    ld a,b
    or c
    jr nz,command_wait
    dec d
    jr nz,command_wait
    scf
    ret
command_done:
    ld a,(0b103h)
    or a
    ret z
    scf
    ret
copy_reply:
    ld hl,08000h
    ld de,reply
    ld bc,64
    ldir
    ret
check4:
    ld b,4
check4_loop:
    ld a,(de)
    cp (hl)
    ret nz
    inc hl
    inc de
    djnz check4_loop
    ret
zero4:
    ld b,4
    xor a
zero4_loop:
    or (hl)
    inc hl
    djnz zero4_loop
    ret
puts:
    ld a,(hl)
    inc hl
    or a
    ret z
    call putc
    jr puts
newline:
    xor a
    ld (column),a
    ld a,(row)
    inc a
    ld (row),a
    ret
hex32:
    ld de,3
    add hl,de
    ld b,4
hex32_loop:
    ld a,(hl)
    push hl
    call hexbyte
    pop hl
    dec hl
    djnz hex32_loop
    ret
hexbyte:
    push af
    rrca
    rrca
    rrca
    rrca
    call hex_digit
    pop af
hex_digit:
    and 15
    add a,48
    cp 58
    jr c,putc
    add a,7
putc:
    push hl
    push de
    push bc
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    ld bc,font
    add hl,bc
    ld a,(row)
    and 018h
    or 040h
    ld d,a
    ld a,(row)
    and 7
    rrca
    rrca
    rrca
    ld e,a
    ld a,(column)
    or e
    ld e,a
    ld b,8
putc_loop:
    ld a,(hl)
    ld (de),a
    inc hl
    inc d
    djnz putc_loop
    ld hl,column
    inc (hl)
    pop bc
    pop de
    pop hl
    ret
title: db 'PICOCART ACX 2.3 DIAGNOSTIC',0
memory_title: db 'TYPE: MEMORY SELF TEST',0
resource_title: db 'TYPE: RESOURCE CHECK',0
pass_text: db 'RESULT: PASS',0
fail_text: db 'RESULT: FAIL OR OLD FIRMWARE',0
module_text: db 'MODULE RAM: ',0
total_text: db 'POOL TOTAL: ',0
free_text: db 'POOL FREE:  ',0
largest_text: db 'LARGEST:    ',0
count_text: db 'ALLOCATIONS: ',0
hex_text: db 'COUNTS ABOVE ARE HEX',0
exit_text: db 'H: RESTART TO BASIC',0
hello: db 'MBSTART!'
acl_magic: db 'ACL1'
pool_magic: db 'MEM1'
memory_magic: db 'MP01'
resource_magic: db 'RSC1'
phase_two: db 2,0,0,0
allocation_bytes: db 0,030h,2,0
file_limit: db 0,080h,0,0
arena_limit: db 0,040h,3,0
request: db 0
row: db 0
column: db 0
status: db 0
reply: defs 64,0
pool_reply: defs 64,0
font: incbin 'build/diagnostic-font.bin'
end
