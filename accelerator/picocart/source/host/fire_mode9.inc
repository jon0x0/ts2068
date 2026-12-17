; Optional Fire mode-9 client. V selects ECM / direct GRB332. No runtime fork.
; Buffers and page/mode registers are explicitly owned/restored by this client.
fire9_init:
    ld a,255
    ld (fire9_scene),a
    xor a
    ld (fire9_mode),a
    ld (fire9_vheld),a
    ld (fire9_cap),a
    ld a,040h
    call fire9_read
    ld (fire9_saved40),a
    ld a,041h
    call fire9_read
    ld (fire9_saved41),a
    ld a,050h
    call fire9_read
    cp 2
    ret nc
    ld (fire9_saved50),a
    xor 1
    ld (fire9_page),a
    ld a,051h
    call fire9_read
    cp 2
    ret nc
    ld (fire9_saved51),a
    xor 1
    ld e,a
    ld a,051h
    call fire9_write
    ld a,051h
    call fire9_read
    ld d,a
    ld a,(fire9_saved51)
    ld e,a
    ld a,051h
    call fire9_write
    ld a,(fire9_saved51)
    xor 1
    cp d
    ret nz
    ld a,1
    ld (fire9_cap),a
    ld a,052h
    call fire9_read
    cp 7
    jr nc,fire9_gamma
    ld (fire9_saved52),a
    ld a,053h
    call fire9_read
    cp 0
    jr z,fire9_window
    cp 080h
    jr z,fire9_window
    cp 0c0h
    jr nz,fire9_gamma
fire9_window:
    ld (fire9_saved53),a
    ld a,2
    ld (fire9_cap),a
    ld (fire9_mode),a         ; HDMI: start in 256 colours without a V press.
    ld e,0
    ld a,052h
    call fire9_write
    ret
fire9_gamma:
    ; HDMI without a usable window can still identify itself by gamma x10.
    ; VGA leaves this register FF; do not infer HDMI from version numbers.
    ld a,054h
    call fire9_read
    cp 5
    ret c
    cp 31
    ret nc
    ld a,1
    ld (fire9_mode),a
    ret
fire9_read:
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    in a,(c)
    ret
fire9_write:
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    ld a,e
    out (c),a
    ret
fire9_inputs:
    ld bc,0fefeh             ; V: CAPS/Z/X/C/V row, bit 4
    in a,(c)
    and 16
    ld d,a
    ld a,(fire9_vheld)
    cp d
    ld a,d
    ld (fire9_vheld),a
    jr z,fire9_stage
    or a
    jr nz,fire9_stage
    ld a,(fire9_cap)
    or a
    jr z,fire9_stage
    ld e,a
    ld a,(fire9_mode)
    or a
    ld a,e
    jr z,fire9_selected
    xor a
fire9_selected:
    ld (fire9_mode),a
    ld a,255
    ld (fire9_scene),a
    ld a,(fire9_mode)
    or a
    jr nz,fire9_stage
    ld e,2
    ld a,041h
    call fire9_write
    ld e,1
    ld a,040h
    call fire9_write
fire9_stage:
    xor a
    ld (fire9_packet+5),a
fire9_send:
    ld a,(fire9_mode)
    ld (fire9_packet+4),a
    ld hl,fire9_packet
    ld de,0b180h
    ld bc,8
    ldir
    ld hl,8
    ld (0b114h),hl
    ld a,12
    call command
    ; SET_INPUT can acknowledge in IDLE before the first RUN, or READY later.
    ; Wait for its request acknowledgement, not a rendered-frame state.
    ld bc,0
fire9_input_wait:
    ld a,(request)
    ld d,a
    ld a,(0b104h)
    cp d
    jr z,fire9_input_ack
    dec bc
    ld a,b
    or c
    jr nz,fire9_input_wait
    scf
    ret
fire9_input_ack:
    ld a,(0b103h)
    or a
    ret z
    scf
    ret
fire9_copy:
    ld a,(fire9_mode)
    or a
    jr nz,fire9_draw
    call fire_photo_sync
    call copy_frame
    call fire_ui_frame
    jp fire_audio_frame
fire9_draw:
    ld hl,08000h
    ld a,(hl)
    cp 'F'
    ret nz
    inc hl
    ld a,(hl)
    cp '9'
    ret nz
    inc hl
    ld a,(hl)
    cp 'C'
    ret nz
    inc hl
    ld a,(hl)
    cp 1
    ret nz
    ld a,(08008h)
    ld d,a
    ld a,(fire9_scene)
    cp d
    call nz,fire9_background
    ld a,(08004h)
    ld (fire9_done),a
    ld a,(08005h)
    ld (057feh),a
    ld a,(08006h)
    ld (057ffh),a
    ld a,(08007h)
    ld (057fdh),a
    xor a
    ld (fire9_pipelined),a
    ld a,(fire9_done)
    or a
    jr nz,fire9_current_ready
    ld a,(0b107h)
    and 2
    jr z,fire9_current_ready
    ld a,1
    ld (fire9_packet+5),a
    ld (fire9_pipelined),a
    call fire9_send
    ld a,9
    call command             ; Prepare next packet while this one is drawn.
fire9_current_ready:
    call fire9_execute
    xor a
    out (0feh),a
    ld a,(fire9_done)
    or a
    jr nz,fire9_present
    ld a,(fire9_pipelined)
    or a
    jr z,fire9_serial_packet
    call wait_ready
    ret c
    ld a,10                  ; Publish only after current execution has returned.
    call command
    call wait_ready
    ret c
    jp fire9_draw
fire9_serial_packet:
    ld a,1
    ld (fire9_packet+5),a
    call fire9_send
    ld a,3
    call command
    call wait_ready
    ret c
    jp fire9_draw
fire9_present:
    ld a,(fire9_page)
    ld e,a
    ld a,050h
    call fire9_write
    ld e,9
    ld a,041h
    call fire9_write
    ld e,1
    ld a,040h
    call fire9_write
    jp fire_audio_frame
fire9_execute:
    ld (compiled_sp),sp
    jp 08020h
fire9_background:
    ld a,d
    ld (fire9_scene),a
    ld a,(fire9_page)
    ld e,a
    ld a,051h
    call fire9_write
    ld a,(fire9_cap)
    cp 2
    jr nz,fire9_clear
    ld e,0
    ld a,052h
    call fire9_write
    ld a,053h
    call fire9_write
fire9_clear:
    xor a
    out (0e1h),a
    out (0e2h),a
    out (0e3h),a
    ld hl,384
fire9_clear_chunk:
    ld b,0
    xor a
fire9_clear_pixel:
    out (0e0h),a
    djnz fire9_clear_pixel
    dec hl
    ld a,h
    or l
    jr nz,fire9_clear_chunk
    ld a,(fire9_scene)
    cp 1
    ret nz
    ; Packed direct-colour photo lives in DOCK 0000..3FFF, then 7000..7FFF.
    ; ECM cache at 4000..6FFF is retained for V fallback.
    ld a,00fh
    out (0f4h),a
    xor a
    out (0e1h),a
    out (0e2h),a
    out (0e3h),a
    ld hl,16                ; skip inert AROS header in the artwork bank
    ld de,fire9_colours
    ld bc,16
    ldir
    ld de,22528             ; two logical pixels per packed byte
fire9_photo_block:
    call fire9_asset_read
    ld b,a
    and 127
    inc a
    bit 7,b
    ld b,a
    jr nz,fire9_photo_run
fire9_photo_literal:
    call fire9_asset_read
    call fire9_photo_pair
    djnz fire9_photo_literal
    jr fire9_photo_next
fire9_photo_run:
    call fire9_asset_read
    ld c,a
fire9_photo_repeat:
    ld a,c
    call fire9_photo_pair
    djnz fire9_photo_repeat
fire9_photo_next:
    ld a,d
    or e
    jr nz,fire9_photo_block
    ld a,030h
    out (0f4h),a
    ret
fire9_asset_read:
    ld a,(hl)
    inc hl
    push af
    ld a,h
    cp 040h
    jr nz,fire9_asset_cont
    ld h,070h
fire9_asset_cont:
    pop af
    ret
fire9_photo_pair:
    push bc
    push de
    push hl
    ld c,a
    rrca
    rrca
    rrca
    rrca
    and 15
    call fire9_photo_colour
    ld a,c
    and 15
    call fire9_photo_colour
    pop hl
    pop de
    pop bc
    dec de
    ret
fire9_photo_colour:
    ld e,a
    ld d,0
    ld hl,fire9_colours
    add hl,de
    ld a,(hl)
    out (0e0h),a
    out (0e0h),a
    ret
fire9_restore:
    ld a,(fire9_cap)
    or a
    ret z
    cp 2
    jr nz,fire9_restore_pages
    ld a,(fire9_saved52)
    ld e,a
    ld a,052h
    call fire9_write
    ld a,(fire9_saved53)
    ld e,a
    ld a,053h
    call fire9_write
fire9_restore_pages:
    ld a,(fire9_saved50)
    ld e,a
    ld a,050h
    call fire9_write
    ld a,(fire9_saved51)
    ld e,a
    ld a,051h
    call fire9_write
    ld a,(fire9_saved41)
    ld e,a
    ld a,041h
    call fire9_write
    ld a,(fire9_saved40)
    ld e,a
    ld a,040h
    jp fire9_write
fire9_packet: db 0,0f9h
    dw compiled_sp
    db 0,0,0,0
fire9_mode: db 0
fire9_cap: db 0
fire9_vheld: db 16
fire9_scene: db 255
fire9_page: db 0
fire9_done: db 0
fire9_pipelined: db 0
fire9_colours: defs 16,0
fire9_saved40: db 0
fire9_saved41: db 0
fire9_saved50: db 0
fire9_saved51: db 0
fire9_saved52: db 0
fire9_saved53: db 0
