; Full native-resolution original photo. DCK stores it in two fixed ROM spans;
; HOME 8000-AFFF retains it while DOCK supplies the accelerator instruction stream.
fire_photo_load:
    ld a,030h
    out (0f4h),a
    ld hl,08c00h
    ld de,04000h
    ld bc,02500h
    ldir
    ld hl,0b400h
    ld de,06500h
    ld bc,00b00h
    ldir
    xor a
    out (0f4h),a
    ld hl,04000h
    ld de,08000h
    ld bc,03000h
    ldir
    ret

fire_photo_sync:
    ld a,(palette+13)
    cp 3
    ret nz
    ld a,(palette+14)
    cp 0a5h
    ret nz
    ; Drain the queued placeholder, releasing ownership of the input packet.
    ld a,(0b107h)
    and 2
    jr z,fire_photo_drained
    call wait_ready
    jp c,failed
    ld a,10
    call command
    call wait_ready
    jp c,failed
fire_photo_drained:
    ld a,(0b112h)
    ld (photo_saved_keys),a
    xor a
    ld (0b112h),a
    ld hl,0
    ld (photo_offset),hl
fire_photo_chunk:
    ld hl,(photo_offset)
    ld (photo_packet+2),hl
    ld de,08000h
    add hl,de
    xor a
    out (0f4h),a
    ld de,photo_packet+8
    ld bc,48
    ldir
    ld a,030h
    out (0f4h),a
    ld hl,photo_packet
    call fire_photo_packet
    ld a,13
    call command
    call wait_ready
    jp c,failed
    ld hl,(photo_offset)
    ld de,48
    add hl,de
    ld (photo_offset),hl
    ld a,h
    cp 030h
    jr nz,fire_photo_chunk
    ; Clear the transfer command before invoking normal simulation again.
    ld hl,photo_clear
    call fire_photo_packet
    ld a,(photo_saved_keys)
    ld (0b112h),a
    ld a,3
    call command
    call wait_ready
    jp c,failed
    call upload_palette
    ; Restore the normal prepare/draw/publish pipeline for the caller.
    ld a,(0b107h)
    and 2
    ret z
    call prepare_inputs
    ld a,9
    call command
    ret
fire_photo_packet:
    ld de,0b180h
    ld bc,64
    ldir
    ld hl,64
    ld (0b114h),hl
    ld a,12
    call command
    call wait_ready
    jp c,failed
    ret
photo_offset: dw 0
photo_saved_keys: db 0
photo_packet: db 0,0f2h,0,0,48,0,0,0
    defs 56,0
photo_clear: defs 64,0
