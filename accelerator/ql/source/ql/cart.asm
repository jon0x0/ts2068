org 08000h
db 2,2
dw boot
db 0cfh,1,0,0
boot:
    di
    ld a,0f0h
    out (0f4h),a
    ld hl,0c000h
    ld de,04000h
    ld bc,16384
    ldir
    ld a,030h
    out (0f4h),a
    ld sp,0dff0h
    ld hl,client
    ld de,0c000h
    ld bc,client_end-client
    ldir
    jp 0c000h
client: incbin 'build/ql-client.bin'
client_end:
defs 0b1f0h-$,0
db 'MBPC'
defs 0c000h-$,0
end
