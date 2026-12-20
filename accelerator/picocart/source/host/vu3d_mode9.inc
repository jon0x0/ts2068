; Optional PicoVideo Mode 9. Generic runtime command 11/format 3 selects raw
; publication; no VU-3D code is installed in the PicoCart firmware.
refresh_stream:
    ld a,(force_refresh)
    or a
    ret z
    xor a
    ld (force_refresh),a
    ld a,(0b107h)
    and 040h
    ret z
    ; CPU Fast retains bitmap history across configuration. Explicitly end
    ; that stream before externally cleared DF2 can be mistaken for a cache hit.
m9_raw:
    ld a,3
    ld (0b118h),a
    ld a,11
    jp command

cycle_video:
    pop hl
    ld a,(hires)
    cp 3
    jr z,cycle_from_plain
    cp 2
    ld a,3
    jr z,video_cycle_set
    ld a,(hires)
    inc a
    cp 2
    jr nz,video_cycle_set
    ld a,(m9_cap)
    or a
    ld a,2
    jr nz,video_cycle_set
    ld a,3
    jr video_cycle_set
cycle_from_plain:
    ld a,(ula_ecm_cap)
    or a
    ld a,0
    jr nz,video_cycle_set
    inc a
video_cycle_set:
    ld (hires),a
    cp 2
    jr nz,video_cycle_native
    ld a,1
    ld (text_wide),a
    ld (chrome_dirty),a
    ld (m9_chrome_dirty),a
    ld (m9_reset),a
    call gray_render
    jp c,gray_exit
    call all_released
    jp gray_controls
video_cycle_native:
    ld e,2
    cp 1
    jp nz,set_video
    ld e,6
    jp set_video
plain_ink:
    ld a,(ramp)
    or a
    ld a,7
    ret z
    ld a,(ramp)
    cp 1
    ld a,4
    ret z
    ld a,(ramp)
    cp 2
    ld a,2
    ret z
    ld a,(tint)
    ret

m9_probe:
    xor a
    ld (m9_cap),a
    ld (m9_pages),a
    ld (m9_fast),a
    ld (m9_window),a
    ld (m9_mirror),a
    ld a,043h
    call read_reg
    cp 2
    jr nc,m9_probe_window
    ld (m9_saved43),a
    ld a,1
    ld (m9_mirror),a
    ld e,0
    ld a,043h
    call write_reg
m9_probe_window:
    ld a,052h
    call read_reg
    cp 7
    jr nc,m9_probe_pages
    ld (m9_saved52),a
    ld a,053h
    call read_reg
    or a
    jr z,m9_window_ok
    cp 080h
    jr z,m9_window_ok
    cp 0c0h
    jr nz,m9_probe_pages
m9_window_ok:
    ld (m9_saved53),a
    ld a,1
    ld (m9_window),a
    ld e,1
    ld a,052h
    call write_reg
    ld a,052h
    call read_reg
    ld d,a
    ld e,0
    ld a,052h
    call write_reg
    ld a,d
    cp 1
    jr nz,m9_probe_pages
    ld a,1
    ld (m9_fast),a
m9_probe_pages:
    ld a,050h
    call read_reg
    cp 2
    ret nc
    ld (m9_saved50),a
    xor 1
    ld (m9_page),a
    ld a,051h
    call read_reg
    cp 2
    ret nc
    ld (m9_saved51),a
    xor 1
    ld e,a
    ld a,051h
    call write_reg
    ld a,051h
    call read_reg
    ld d,a
    ld a,(m9_saved51)
    ld e,a
    ld a,051h
    call write_reg
    ld a,e
    xor 1
    cp d
    ret nz
    ld a,1
    ld (m9_pages),a
    ld a,(m9_fast)
    inc a
    ld (m9_cap),a
    ret
m9_restore:
    ld a,(m9_pages)
    or a
    jr z,m9_restore_window
    ld a,(m9_saved50)
    ld e,a
    ld a,050h
    call write_reg
    ld a,(m9_saved51)
    ld e,a
    ld a,051h
    call write_reg
m9_restore_window:
    ld a,(m9_window)
    or a
    jr z,m9_restore_mirror
    ld a,(m9_saved53)
    ld e,a
    ld a,053h
    call write_reg
    ld a,(m9_saved52)
    ld e,a
    ld a,052h
    call write_reg
m9_restore_mirror:
    ld a,(m9_mirror)
    or a
    ret z
    ld a,(m9_saved43)
    ld e,a
    ld a,043h
    jp write_reg

m9_render:
    call m9_raw
    jp c,m9_unavailable
    ld a,(m9_cap)
    or a
    jp z,m9_unavailable
    cp 2
    jr nz,m9_draw_page
    ld e,0
    ld a,053h
    call write_reg
m9_draw_page:
    ld a,(m9_page)
    ld e,a
    ld a,051h
    call write_reg
    call m9_upload
    jp c,render_return
    xor a
    ld (m9_continue),a
m9_next_packet:
    ld a,3
    ld (0b181h),a
    ld a,(m9_cap)
    ld (0b182h),a
    ld a,(ramp)
    or a
    ld e,7
    jr z,m9_tint_set
    ld e,4
    cp 1
    jr z,m9_tint_set
    ld e,2
    cp 2
    jr z,m9_tint_set
    ld a,(tint)
    ld e,a
m9_tint_set:
    ld a,e
    ld (0b183h),a
    ld hl,m9_sp
    ld (0b184h),hl
    ld a,(m9_page)
    ld (0b186h),a
    ld a,(m9_continue)
    ld (0b187h),a
    ld a,(m9_reset)
    ld (0b188h),a
    ld hl,64
    ld (0b114h),hl
    ld a,12
    call command
    jp c,render_return
    ld a,3
    call command
    jp c,render_return
    ld hl,08000h
    ld a,(hl)
    cp 'V'
    jp nz,m9_unavailable
    inc hl
    ld a,(hl)
    cp '9'
    jp nz,m9_unavailable
    inc hl
    ld a,(hl)
    cp 'C'
    jp nz,m9_unavailable
    inc hl
    ld a,(hl)
    cp 1
    jp nz,m9_unavailable
    ld a,(08004h)
    ld (m9_done),a
    call m9_execute
    ld a,1
    ld (m9_continue),a
    ld a,(m9_done)
    or a
    jp z,m9_next_packet
    ld a,(m9_page)
    ld e,a
    xor 1
    ld (m9_page),a
    ld a,050h
    call write_reg
    ld e,9
    ld a,041h
    call write_reg
    ld a,041h
    call read_reg
    cp 9
    jp nz,m9_unavailable
    ld e,1
    ld a,040h
    call write_reg
    xor a
    out (0feh),a
    ld (m9_reset),a
    jp render_return
m9_unavailable:
    xor a
    out (0f4h),a
    ld (m9_cap),a
    jp select_default_ecm
m9_execute:
    ld (m9_sp),sp
    jp 08020h
m9_sp: dw 0
    ret

; Send only the changed chrome group: all 32 text scanlines on entry, then
; the eight live-footer scanlines. Bits remain native 64-column glyphs.
m9_upload:
    ld a,(m9_chrome_dirty)
    or a
    ld a,0
    ld hl,0
    jr nz,m9_upload_start
    ld a,184
    ld hl,1536
m9_upload_start:
    ld (m9_y),a
    ld (m9_offset),hl
    xor a
    ld (m9_col),a
    ld (m9_chrome_dirty),a
    call m9_row
m9_upload_packet:
    ld a,4
    ld (0b181h),a
    ld hl,(m9_offset)
    ld (0b182h),hl
    ld de,0b185h
    ld b,59
m9_upload_byte:
    call m9_byte
    ld (de),a
    inc de
    ld a,(m9_y)
    cp 192
    jr z,m9_upload_send
    djnz m9_upload_byte
m9_upload_send:
    ld a,e
    sub 085h
    ld (0b184h),a
    ld c,a
    ld b,0
    ld hl,(m9_offset)
    add hl,bc
    ld (m9_offset),hl
    ld hl,64
    ld (0b114h),hl
    ld a,12
    call command
    ret c
    ld a,13
    call command
    ret c
    ld a,(m9_y)
    cp 192
    jr nz,m9_upload_packet
    or a
    ret
m9_byte:
    ld hl,(m9_source)
    ld a,(hl)
    push af
    ld a,h
    xor 020h
    ld h,a
    bit 5,h
    jr nz,m9_byte_next
    inc l
m9_byte_next:
    ld (m9_source),hl
    ld a,(m9_col)
    inc a
    and 63
    ld (m9_col),a
    jr nz,m9_byte_done
    ld a,(m9_y)
    inc a
    cp 24
    jr nz,m9_y_next
    ld a,184
m9_y_next:
    ld (m9_y),a
    call m9_row
m9_byte_done:
    pop af
    ret
m9_row:
    ld a,(m9_y)
    and 7
    ld h,a
    ld a,(m9_y)
    and 0c0h
    rrca
    rrca
    rrca
    or h
    or 040h
    ld h,a
    ld a,(m9_y)
    and 038h
    rlca
    rlca
    ld l,a
    ld (m9_source),hl
    ret
m9_cap: db 0
m9_pages: db 0
m9_fast: db 0
m9_window: db 0
m9_mirror: db 0
m9_saved43: db 0
m9_saved50: db 0
m9_saved51: db 0
m9_saved52: db 0
m9_saved53: db 0
m9_page: db 0
m9_reset: db 1
m9_continue: db 0
m9_done: db 0
m9_chrome_dirty: db 1
m9_y: db 0
m9_col: db 0
m9_source: dw 0
m9_offset: dw 0
