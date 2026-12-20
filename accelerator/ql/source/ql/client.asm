; HOME-resident ABI-2 QL client. ROM bytes arrive from six DOCK pages.
VIDEO_MODE equ 2
WRITE_SPANS equ 0
org 0c000h
start:
    di
    ld sp,0dff0h
    call audio_save
    xor a
    out (0ffh),a
    ld a,1
    out (0feh),a
    ld hl,hello
    ld de,0b1f8h
    ld bc,8
    ldir
    ld bc,0
wait_hello:
    ld a,(0b100h)
    cp 0c7h
    jr z,hello_ok
    dec bc
    ld a,b
    or c
    jr nz,wait_hello
    jp failed
hello_ok:
    ld a,(0b111h)
    ld (request),a
    ld hl,64
    ld (0b114h),hl
    ld a,1
    call packet
    ld a,037h
    ; All four lower DOCK chunks hold the first 32 KiB.
    ld a,03fh
    out (0f4h),a
    ld hl,0
    ld (source),hl
    ld (offset),hl
    ld hl,32768
    ld (remaining),hl
rom_loop:
    ld hl,(remaining)
    ld a,h
    or a
    ld a,56
    jr nz,have_count
    cp l
    jr c,have_count
    ld a,l
have_count:
    ld (count),a
    ld (0b184h),a
    ld hl,(offset)
    ld (0b182h),hl
    ld hl,(source)
    ld de,0b188h
    ld c,a
    ld b,0
    ldir
    ld (source),hl
    ld a,2
    call packet
    ld a,(count)
    ld e,a
    ld d,0
    ld hl,(offset)
    add hl,de
    ld (offset),hl
    ld hl,(remaining)
    or a
    sbc hl,de
    ld (remaining),hl
    ld a,h
    or l
    jr nz,rom_loop
    ld hl,(offset)
    ld a,h
    cp 0c0h
    jr z,rom_done
    ; Bootstrap saved the last 16 KiB into HOME 4000-7FFF.
    ld a,030h
    out (0f4h),a
    ld hl,04000h
    ld (source),hl
    ld (remaining),hl
    jr rom_loop
rom_done:
    ld a,030h
    out (0f4h),a
    ld a,3
    call packet
    ; Native ECM is the default; the alternative build selects PicoVideo 7.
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
    ld a,VIDEO_MODE
    out (0ffh),a
    xor a
    out (0feh),a
    ld a,1
    ld (state),a
main_loop:
    call keyboard
    ld a,9
    call packet
    ld b,32
run_loop:
    push bc
    ld hl,4096
    ld (0b182h),hl
    ld a,4
    call packet
    pop bc
    djnz run_loop
    xor a
    ld (0b182h),a
    inc a
    ld (0b183h),a
if VIDEO_MODE = 7
    ld a,10
else
    ld a,13
endif
    ld (0b181h),a
    ld a,12
    call command
    ld a,3
    call command
    ld hl,08000h
    ld de,04000h
    ld bc,6144
    ldir
    ld hl,09800h
    ld de,06000h
    ld bc,6144
    ldir
if VIDEO_MODE = 7
    ld a,11
    ld (0b181h),a
    ld a,12
    call command
    ld a,3
    call command
    ld hl,08040h
    ld de,05800h
    ld bc,768
    ldir
    ld hl,08340h
    ld de,07800h
    ld bc,768
    ldir
endif
    jp main_loop
packet:
    ld (0b181h),a
    ld a,12
    call command
    ld a,13
    jp command
command:
    ld (0b110h),a
    ld a,(request)
    inc a
    ld (request),a
    ld (0b111h),a
    ld d,16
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
    jp failed
command_done:
    ld a,(0b103h)
    or a
    jp nz,failed
    ret
keyboard:
    ld hl,0b182h
    ld de,0b183h
    ld bc,8
    ld (hl),0
    ldir
    ld bc,0fefeh
    in a,(c)
    cpl
    and 1
    ld (shift),a
    ld bc,07ffeh
    in a,(c)
    cpl
    and 2
    ld (symbol),a
    ; Caps Shift + Symbol Shift + Space returns to TS2068 BASIC.
    ld a,(shift)
    or a
    jr z,scan_start
    ld a,(symbol)
    or a
    jr z,scan_start
    in a,(c)
    bit 0,a
    jp z,exit
scan_start:
    ld a,(shift)
    add a,a
    add a,a
    ld (0b18ah),a
    ld ix,key_table
    ld bc,0fefeh
scan_row:
    in a,(c)
    cpl
    and 31
    ld (pressed),a
    ld a,5
    ld (bits_left),a
scan_bit:
    ld a,(pressed)
    rra
    ld (pressed),a
    jr nc,next_bit
    ld a,(ix+0)
    cp 0ffh
    jr z,next_bit
    ld e,a
    ld a,(symbol)
    or a
    jr z,check_function
    ld e,(ix+1)
    ld a,(ix+2)
    ld (0b18ah),a
    jr got_code
check_function:
    ld a,(shift)
    or a
    jr z,got_code
    ld a,(ix+3)
    cp 0ffh
    jr z,got_code
    ld e,a
    and 07fh
    ld e,a
    ld a,(ix+3)
    and 080h
    rlca
    rlca
    ld (0b18ah),a
got_code:
    ld a,e
    cp 0ffh
    jr z,next_bit
    push bc
    ld a,e
    and 7
    ld b,a
    ld a,1
    jr z,mask_ready
mask_loop:
    add a,a
    djnz mask_loop
mask_ready:
    ld d,a
    ld a,e
    rrca
    rrca
    rrca
    and 7
    ld e,a
    ld a,7
    sub e
    ld e,a
    ld hl,0b182h
    ld a,l
    add a,e
    ld l,a
    ld a,(hl)
    or d
    ld (hl),a
    pop bc
next_bit:
    ld de,4
    add ix,de
    ld a,(bits_left)
    dec a
    ld (bits_left),a
    jr nz,scan_bit
    rlc b
    jp c,scan_row
    jp joystick_read
exit:
    ld a,8
    call command
    call audio_restore
    xor a
    out (0f4h),a
    out (0ffh),a
    jp 0
failed:
    call audio_mute
    ld a,2
    ld (state),a
    out (0feh),a
    jr failed
hello: db 'MBSTART!'
request: db 0
state: db 0
source: dw 0
offset: dw 0
remaining: dw 0
count: db 0
shift: db 0
symbol: db 0
pressed: db 0
bits_left: db 0
include "ql/joystick.inc"
include "ql/audio.inc"
; Base code, Symbol Shift code/modifiers, Caps Shift special code.
key_table:
db 255,255,0,255, 029h,027h,4,255, 003h,02dh,0,255, 02bh,005h,4,255, 004h,005h,0,255
db 01ch,01ch,2,255, 023h,023h,2,255, 01eh,01eh,2,255, 024h,024h,2,255, 026h,026h,2,255
db 00bh,00bh,2,255, 011h,011h,2,255, 00ch,00ch,2,255, 014h,014h,2,255, 00eh,00eh,2,255
db 01bh,01bh,4,039h, 009h,009h,4,03bh, 019h,019h,4,03ch, 03eh,03eh,4,038h, 03ah,03ah,4,03dh
db 00dh,015h,4,0b1h, 010h,010h,4,033h, 008h,008h,4,034h, 03fh,03fh,4,032h, 00ah,00ah,4,037h
db 01dh,02fh,4,255, 017h,027h,0,255, 012h,009h,4,255, 00fh,00fh,2,255, 016h,016h,2,255
db 030h,030h,0,255, 018h,025h,0,255, 022h,025h,4,255, 01fh,015h,0,255, 01ah,00ah,4,255
db 036h,036h,0,255, 255,255,0,255, 02eh,02ah,0,255, 006h,007h,0,255, 02ch,008h,4,255
