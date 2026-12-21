include "build/doom/generated/loader-check.inc"
org 08000h
db 2,2
dw boot
db 0cfh,1,0,0
boot:
    di
    ld sp,0dff0h
    ld a,030h
    out (0f4h),a
    xor a
    out (0ffh),a
copy_loader:
    ld hl,loader
    ld de,0df00h
    ld bc,loader_end-loader
    ldir
    ; Verify the short HOME loader before executing it. It copies and checks
    ; the larger client using HOME instruction fetches, reducing dock traffic.
    ld hl,0df00h
    ld bc,loader_end-loader
    ld de,0
check_loader:
    ld a,(hl)
    add a,d
    ld d,a
    add a,e
    ld e,a
    inc hl
    dec bc
    ld a,b
    or c
    jr nz,check_loader
    ld a,d
    cp loader_check0
    jr nz,retry_loader
    ld a,e
    cp loader_check1
    jr nz,retry_loader
    xor a
    out (0feh),a
    jp 0df00h
retry_loader:
    ld a,2
    out (0feh),a
    jr copy_loader
loader:
    incbin "build/doom/doom-loader.bin"
loader_end:
    defs 08100h-$,0
client:
    incbin "build/doom/doom-client.bin"
client_end:
    defs 08800h-$,0
    defs 0b000h-$,0
    defs 0c000h-$,0
end
