; Preconverted full-screen photograph player. Generated PUSH rows reside in
; Megabank chunk 5; resident code and real stack always remain in HOME.
org 0c000h
store_page:
    di
    ld hl,(load_page)
    ld a,h
    cp 2
    jr nc,store_failed
    call map_page
    ld hl,08000h
    ld de,0a000h
    ld bc,8192
    ldir
    ld hl,08000h
    ld de,0a000h
    ld bc,8192
store_verify:
    ld a,(de)
    cp (hl)
    jr nz,store_failed
    inc de
    inc hl
    dec bc
    ld a,b
    or c
    jr nz,store_verify
    call unmap
    ld hl,(load_page)
    inc hl
    ld (load_page),hl
    ld bc,0
    ei
    ret
store_failed:
    call unmap
    ld bc,8
    ei
    ret
play:
    di
    ld (caller_sp),sp
    ld sp,0fff0h
    ld hl,06000h
    ld de,08000h
    ld bc,8192
    ldir
    ld hl,saved_pv
    ld a,040h
    call save_reg
    ld a,041h
    call save_reg
    ld a,043h
    call save_reg
    ld a,050h
    call save_reg
    ld a,051h
    call save_reg
    ld a,052h
    call save_reg
    ld a,053h
    call save_reg
    ld hl,saved_palette
    xor a
save_palette:
    push af
    call save_reg
    pop af
    inc a
    cp 64
    jr nz,save_palette
    xor a
    out (0feh),a
if IMAGE_HDMI
    out (0ffh),a
else
    ld a,2
    out (0ffh),a
    xor a
endif
    ld e,a
    ld a,053h
    call pv_write
    ld a,052h
    call pv_write
    ld a,043h
    call pv_write
    ld e,IMAGE_MODE
    ld a,041h
    call pv_write
    ld e,IMAGE_ULA
    ld a,040h
    call pv_write
if IMAGE_HDMI
    ld a,050h
    call pv_read
    and 1
    xor 1
else
    ld a,1
endif
    ld (write_page),a
restart:
    ld hl,0
    ld (stream_page),hl
    ld (frame_index),hl
image_start:
    ld hl,(stream_page)
    call map_page
if IMAGE_HDMI
    ld a,(write_page)
    ld e,a
    ld a,051h
    call pv_write
else
if IMAGE_ULA
    ld hl,0a000h
    xor a
set_palette:
    push af
    call restore_reg
    pop af
    inc a
    cp 64
    jr nz,set_palette
endif
endif
    jp 0a040h
page_done:
    ld sp,0fff0h
    call advance_page
    jp 0a040h
advance_page:
    ld hl,(stream_page)
    inc hl
    ld (stream_page),hl
    call map_page
    ret
frame_ready:
    ld sp,0fff0h
if IMAGE_HDMI
    call wait_sync
    jp c,sync_error
    ld a,(write_page)
    ld e,a
    ld a,050h
    call pv_write
    ; Wait for the requested page to latch before reusing the old page.
    call wait_sync
    jp c,sync_error
    ld a,(write_page)
    xor 1
    ld (write_page),a
endif
    ld a,(control)
    cp 2
    jr z,wait_release
    cp 1
    jr z,next_image
    ld hl,480
hold_image:
    push hl
    call wait_sync
    pop hl
    jp c,sync_error
    call space
    jp z,play_done
    dec hl
    ld a,h
    or l
    jr nz,hold_image
    ld a,(control)
    cp 3
    jp z,play_done
    jr next_image
wait_release:
    xor a
    in a,(0feh)
    and 31
    cp 31
    jr nz,wait_release
wait_key:
    xor a
    in a,(0feh)
    and 31
    cp 31
    jr z,wait_key
    jp play_done
next_image:
    call space
    jp z,play_done
    ld hl,(frame_index)
    inc hl
    ld (frame_index),hl
    ld de,IMAGE_COUNT
    or a
    sbc hl,de
    jp z,restart
    call advance_page
    jp image_start
space:
    ld bc,07ffeh
    in a,(c)
    and 1
    ret
sync_error:
    ld a,9
    jr finish
play_done:
    xor a
finish:
    ld (result),a
    call unmap
    ld hl,08000h
    ld de,06000h
    ld bc,8192
    ldir
    ld hl,saved_palette
    xor a
restore_palette:
    push af
    call restore_reg
    pop af
    inc a
    cp 64
    jr nz,restore_palette
    ld hl,saved_pv
    ld a,040h
    call restore_reg
    ld a,041h
    call restore_reg
    ld a,043h
    call restore_reg
    ld a,050h
    call restore_reg
    ld a,051h
    call restore_reg
    ld a,052h
    call restore_reg
    ld a,053h
    call restore_reg
    xor a
    out (0ffh),a
    out (0feh),a
    ld a,(result)
    ld c,a
    ld b,0
    ld sp,(caller_sp)
    ei
    ret
caller_sp: dw 0
stream_page: dw 0
frame_index: dw 0
write_page: db 1
control: db 0 ; 0: repeat/8 seconds, 1: repeat/fast, 2: single/key, 3: single/8 seconds
result: db 0
saved_pv: defs 7
saved_palette: defs 64
