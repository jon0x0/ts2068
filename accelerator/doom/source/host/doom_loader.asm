; Runs in HOME after the ROM bootstrap verifies this small loader.
; All repeated payload copying/checking uses HOME instruction fetches.
include "build/doom/generated/client-check.inc"
org 0df00h
copy_client:
    ld hl,08100h
    ld de,0c000h
    ld bc,client_size
    ldir
    ld hl,0c000h
    ld bc,client_size
    ld de,0
check_client:
    ld a,(hl)
    add a,d
    ld d,a
    add a,e
    ld e,a
    inc hl
    dec bc
    ld a,b
    or c
    jr nz,check_client
    ld a,d
    cp client_check0
    jr nz,retry_client
    ld a,e
    cp client_check1
    jr nz,retry_client
    xor a
    out (0feh),a
    jp 0c000h
retry_client:
    ld a,2
    out (0feh),a
    jr copy_client
end
