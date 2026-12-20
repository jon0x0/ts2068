; Local view controls and four interchangeable backends. No guest reset.
view_keyboard:
    ld bc,0fbfeh
    in a,(c)
    bit 4,a
    ld a,9
    jr z,view_key_ready
    ld bc,0bffeh
    in a,(c)
    bit 3,a
    ld a,8
    jr z,view_key_ready
    ld bc,0fefeh
    in a,(c)
    bit 4,a
    ld a,1
    jr z,view_key_ready
    ld bc,07ffeh
    in a,(c)
    bit 2,a
    ld a,2
    jr z,view_key_ready
    ld bc,0effeh
    in a,(c)
    bit 3,a
    ld a,3
    jr z,view_key_ready
    in a,(c)
    bit 4,a
    ld a,4
    jr z,view_key_ready
    in a,(c)
    bit 2,a
    ld a,6
    jr z,view_key_ready
    ld bc,0fdfeh
    in a,(c)
    bit 0,a
    ld a,7
    jr z,view_key_ready
    ld bc,0f7feh
    in a,(c)
    bit 4,a
    ld a,5
    jr z,view_key_ready
    xor a
view_key_ready:
    ld b,a
    ld a,(view_latch)
    cp b
    ret z
    ld a,b
    ld (view_latch),a
    or a
    ret z
    cp 1
    jr z,view_toggle
    cp 2
    jr z,view_cycle
    cp 7
    jr z,view_auto_command
    cp 8
    jp z,joystick_toggle
    cp 9
    jp z,view_speed_toggle
    ld a,(view_top)
    ld c,a
    ld a,b
    cp 3
    jr z,view_up
    cp 4
    jr z,view_down
    cp 5
    ld a,0
    jr z,view_set_top
    ld a,64
    jr view_set_top
view_up:
    ld a,c
    sub 8
    jr nc,view_set_top
    xor a
    jr view_set_top
view_down:
    ld a,c
    add a,8
    cp 65
    jr c,view_set_top
    ld a,64
view_set_top:
    ld (view_top),a
    xor a
    ld (view_fit),a
    jr view_changed
view_toggle:
    ld a,(view_fit)
    xor 3
    ld (view_fit),a
    jr view_changed
view_auto_command:
    call view_auto
    jr view_changed
view_auto:
    ; Prefer confirmed Mode 9, then attribute mode, then native ECM.
    ld a,(mode9_available)
    or a
    ld a,9
    jr nz,view_auto_set
    ld a,(mode7_available)
    or a
    ld a,7
    jr nz,view_auto_set
    ld a,2
view_auto_set:
    ld (view_backend),a
    jp view_apply
view_cycle:
    ld a,(view_backend)
    cp 2
    ld a,6
    jr z,view_set_backend
    ld a,(view_backend)
    cp 6
    ld a,7
    jr z,view_set_backend
    ld a,(view_backend)
    cp 7
    jr nz,view_wrap
    ld a,(mode9_available)
    or a
    ld a,9
    jr nz,view_set_backend
view_wrap:
    ld a,2
view_set_backend:
    ld (view_backend),a
    call view_apply
view_changed:
    ld a,1
    ld (view_dirty),a
    ret
; A=register, E=value. Preserve caller loop counters.
pv_write:
    push bc
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    out (c),e
    pop bc
    ret
pv_read:
    push bc
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    in a,(c)
    pop bc
    ret
view_save:
    ; Official PicoVideo probe: selected register readback and BCD version.
    ld bc,0bf3bh
    ld a,07fh
    out (c),a
    in a,(c)
    cp 07fh
    jr nz,view_save_controls
    ld a,07fh
    call pv_read
    cp 040h
    jr c,view_save_controls
    cp 080h
    jr nc,view_save_controls
    and 15
    cp 10
    jr nc,view_save_controls
    ld a,1
    ld (mode7_available),a
view_save_controls:
    ld a,040h
    call pv_read
    ld (saved_40),a
    ld a,041h
    call pv_read
    ld (saved_41),a
    ld a,043h
    call pv_read
    ld (saved_43),a
    ld a,050h
    call pv_read
    ld (saved_50),a
    cp 2
    ret nc
    ld (view_page),a
    ld a,051h
    call pv_read
    ld (saved_51),a
    cp 2
    ret nc
    ld a,1
    ld (mode9_available),a
    ret
view_apply:
    ld e,0
    ld a,040h
    call pv_write
    ld a,041h
    call pv_write
    ld a,043h
    call pv_write
    ld a,(view_backend)
    cp 9
    jr z,view_apply9
    out (0ffh),a
    ret
view_apply9:
    ld a,6
    out (0ffh),a
    ; Enable the override only after the first complete page upload.
    ret
view_restore:
    ld e,0
    ld a,040h
    call pv_write
    ld a,041h
    call pv_write
    ld a,(saved_40)
    cp 255
    ret z
    ld a,(saved_43)
    ld e,a
    ld a,043h
    call pv_write
    ld a,(mode9_available)
    or a
    jr z,view_restore_normal
    ld a,(saved_50)
    ld e,a
    ld a,050h
    call pv_write
    ld a,(saved_51)
    ld e,a
    ld a,051h
    call pv_write
view_restore_normal:
    ld a,(saved_41)
    ld e,a
    ld a,041h
    call pv_write
    ld a,(saved_40)
    ld e,a
    ld a,040h
    jp pv_write
view_render:
    ld a,(view_dirty)
    or a
    jr nz,view_present
    ld a,(view_fast)
    or a
    jr z,view_present
    ld a,(view_skip)
    or a
    jr z,view_present
    dec a
    ld (view_skip),a
    ret
view_present:
    ld a,2
    ld (view_skip),a
    ld a,(view_dirty)
    or a
    jr z,view_not_dirty
    ld a,25
    call command
view_not_dirty:
    ld a,(view_backend)
    cp 9
    jp z,view_render9
    xor a
    call configure_push
    ld a,(view_top)
    ld (0b182h),a
    ld a,(view_fit)
    ld (0b183h),a
    ld a,(view_backend)
    cp 2
    ld a,13
    jr z,view_bitmap_op
    ld a,(view_backend)
    cp 6
    ld a,8
    jr z,view_bitmap_op
    ld a,17
view_bitmap_op:
    ld (0b181h),a
    ld a,12
    call command
    ld a,9
    call command
    call draw_push
    ld a,(view_backend)
    cp 7
    jr nz,view_render_done
    ld a,(view_dirty)
    or a
    jr nz,view_attributes
    ld a,(0b15ch)
    ld hl,0b15dh
    or (hl)
    inc hl
    or (hl)
    jr z,view_render_done
view_attributes:
    ld a,2
    call configure_push
    ld a,16
    ld (0b181h),a
    ld a,12
    call command
    ld a,9
    call command
    call draw_push
view_render_done:
    xor a
    ld (view_dirty),a
    jp audio_play
view_render9:
if WRITE_SPANS
    jp view_render_spans
else
    ld a,(view_page)
    xor 1
    ld (view_page),a
    ld e,a
    ld a,051h
    call pv_write
    ld hl,0
    ld (strip_y),hl
view_strip:
    ld a,(view_top)
    ld (0b182h),a
    ld a,(view_fit)
    ld (0b183h),a
    ld hl,(strip_y)
    ld (0b184h),hl
    ld a,(view_page)
    ld (0b186h),a
    ld a,(view_dirty)
    ld (0b187h),a
    ld a,30
    ld (0b181h),a
    ld a,12
    call command
    ld a,3
    call command
    ld a,(08004h)
    ld (strip_rows),a
    or a
    jp z,view_strip_done
    ld hl,08040h
view_delta_row:
    ld a,(hl)
    inc hl
    ld d,a
    ld a,(hl)
    inc hl
    ld (strip_width),a
    cp 12
    jr nz,view_tile_address
    ; A coalesced full row needs no column arithmetic.
    ld a,d
    add a,a
    out (0e2h),a
    ld a,0
    adc a,0
    out (0e3h),a
    xor a
    out (0e1h),a
    ld bc,000e0h
    ld d,16
    jr view_outi
view_tile_address:
    ld e,a
    rrca
    and 128
    out (0e1h),a
    ld a,e
    srl a
    and 1
    ld e,a
    ld a,d
    add a,a
    ld d,0
    rl d
    or e
    out (0e2h),a
    ld a,d
    out (0e3h),a
    ld bc,000e0h
    ld a,(strip_width)
    and 12
    add a,4
    ld d,a
view_outi:
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    dec d
    jr nz,view_outi
    ld a,(strip_rows)
    dec a
    ld (strip_rows),a
    jp nz,view_delta_row
view_strip_done:
    ld a,(08007h)
    or a
    jr nz,view_delta_done
    ld hl,(08005h)
    ld (strip_y),hl
    jp view_strip
view_delta_done:
    ld a,(view_page)
    ld e,a
    ld a,050h
    call pv_write
    ld e,9
    ld a,041h
    call pv_write
    ld e,1
    ld a,040h
    call pv_write
    ; Allow a 50/60Hz page change before reusing the formerly visible page.
    ld bc,4096
view_page_wait:
    dec bc
    ld a,b
    or c
    jr nz,view_page_wait
    jp view_render_done
endif
if WRITE_SPANS
include "ql/spans_client.inc"
endif
view_backend: db VIDEO_MODE
view_fit: db 3
view_top: db 0
view_latch: db 0
view_dirty: db 1
view_page: db 0
strip_y: dw 0
strip_rows: db 0
strip_width: db 0
mode7_available: db 0
mode9_available: db 0
; Caps+Symbol+T toggles one presentation per three CPU/input rounds.
; Each presentation renders the latest framebuffer; skipped frames are discarded.
view_speed_toggle:
    ld a,(view_fast)
    xor 1
    ld (view_fast),a
    jp view_changed
view_fast: db 0
view_skip: db 0
saved_40: db 255
saved_41: db 0
saved_43: db 0
saved_50: db 0
saved_51: db 0
