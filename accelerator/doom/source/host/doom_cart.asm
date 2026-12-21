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
    ld hl,client
    ld de,0c000h
    ld bc,client_end-client
    ldir
    jp 0c000h
client:
    incbin "build/doom/doom-client.bin"
client_end:
    defs 0b000h-$,0
    defs 0c000h-$,0
end
