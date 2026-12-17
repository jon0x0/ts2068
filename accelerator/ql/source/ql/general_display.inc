; Generic descriptor-driven presenter. Commands 22..24 are guest-independent.
configure_push:
    or a
    ld hl,bitmap_descriptor
    jr z,descriptor_ready
    ld hl,attribute_descriptor
descriptor_ready:
    ld de,0b200h
    ld bc,80
    ldir
    ld a,22
    jp command
    include "video/presenter_client.inc"
bitmap_descriptor:
    db "PPD1",1,2,2,0
    dw push_sp,8192,2048,0
    dw 0,192,32,32,04000h,32
    db 0,0
    dw 0
    dw 6144,192,32,32,06000h,32
    db 0,0
    dw 0
    defs 32,0
attribute_descriptor:
    db "PPD1",1,2,0,0
    dw push_sp,8192,2048,0
    dw 0,24,32,32,05800h,32
    db 0,0
    dw 0
    dw 768,24,32,32,07800h,32
    db 0,0
    dw 0
    defs 32,0
