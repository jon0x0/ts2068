; HDMI mode 9: 18 bands (11/11/10 rows per segment), compiled into PUSH
; instructions in the existing raw framebuffer. Only HOME ROM receives writes.
hdmi_frame_start:
    ld e,0
    ld a,053h
    call pv_write
    ld a,(hdmi_page)
    ld e,a
    ld a,051h
    call pv_write
    xor a
    ld (hdmi_band_index),a
hdmi_band_next:
    ld a,(hdmi_band_index)
    ld (08004h),a
    ld hl,compiled_sp
    ld (08005h),hl
    ld hl,3
    ld (08002h),hl
    ld hl,7
    ld (0b114h),hl
    ld a,8
    ld (08001h),a
    ld a,29
    call command
    jp c,error
    ld a,(0b134h)
    or a
    jp nz,error
    xor a
    call packet_op
    jp c,error
    ld a,3
    call command
    jp c,error
    ld a,(hdmi_band_index)
    ld b,0
hdmi_segment_divide:
    inc b
    sub 3
    jr nc,hdmi_segment_divide
    ld e,b
    ld a,052h
    call pv_write
    ld (compiled_sp),sp
    di
    jp 08000h
hdmi_page: db 1
hdmi_band_index: db 0
saved_hdmi: defs 4,0
; $50 is latched by HDMI at a frame boundary. Wait for that boundary before
; reusing the old visible page, even when the next compressed frame is tiny.
hdmi_wait_flip:
    ld de,0
hdmi_sync_high:
    in a,(020h)
    and 080h
    jr nz,hdmi_sync_begin
    dec de
    ld a,d
    or e
    jr nz,hdmi_sync_high
    scf
    ret
hdmi_sync_begin:
    ld de,0
hdmi_sync_low:
    in a,(020h)
    and 080h
    ret z
    dec de
    ld a,d
    or e
    jr nz,hdmi_sync_low
    scf
    ret
