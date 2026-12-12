; Fire-specific AY-3-8912 service. Channel C noise + one-shot decay envelope.
; Envelope terminates on the AY itself, including while PUSH drawing masks IRQs.
fire_audio_init:
    ld a,255
    ld (fire_last_ui),a
    xor a
    ld (fire_last_pop),a
    ld a,0a7h
    ld (fire_crackle_seed),a
    ld hl,fire_ay_saved
    ld d,6
fire_save_ay:
    ld a,d
    out (0f5h),a
    ld bc,000f6h
    in a,(c)
    ld (hl),a
    inc hl
    inc d
    ld a,d
    cp 14
    jr nz,fire_save_ay
    ret
fire_audio_frame:
    ld a,(057ffh)
    ld d,a
    ld a,(fire_last_pop)
    cp d
    ld a,d
    ld (fire_last_pop),a
    ld e,0
    jr z,fire_no_new_pop
    inc e
fire_no_new_pop:
    ld a,(057feh)
    or a
    jr nz,fire_sound_enabled
    ld a,9
    ld e,0
    call fire_ay_write
    ld a,10
    ld e,0
    jp fire_ay_write
fire_sound_enabled:
    push de
    cp 2
    jr z,fire_crackle
    ld e,0
    ld a,9
    call fire_ay_write
    jr fire_background_done
fire_crackle:
    ; Soft, irregular noise bed on B, with independent short envelope pops on C.
    ld a,(fire_crackle_seed)
    srl a
    jr nc,fire_crackle_shifted
    xor 0b8h
fire_crackle_shifted:
    ld (fire_crackle_seed),a
    and 7
    cp 5
    jr c,fire_crackle_volume
    xor a
fire_crackle_volume:
    ld e,a
    ld a,9
    call fire_ay_write
    ld a,(fire_crackle_seed)
    and 7
    add a,24
    ld e,a
    ld a,6
    call fire_ay_write
    ld a,(fire_ay_saved+1)
    and 0cfh
    or 6
    ld e,a
    ld a,7
    call fire_ay_write
fire_background_done:
    pop de
    ld a,e
    or a
    ret z
    ld a,d
    and 15
    add a,3
    ld e,a
    ld a,6
    call fire_ay_write
    ld a,(057feh)
    cp 2
    ld a,(fire_ay_saved+1) ; R7 after joystick initialization
    jr nz,fire_pop_only_mixer
    and 0cfh
    or 6
    jr fire_pop_mixer_ready
fire_pop_only_mixer:
    and 0dfh             ; noise C enabled, preserve I/O direction and A/B
    or 4                 ; tone C disabled
fire_pop_mixer_ready:
    ld e,a
    ld a,7
    call fire_ay_write
    ld a,d
    and 63
    add a,80
    ld e,a
    ld a,11
    call fire_ay_write
    ld e,0
    ld a,12
    call fire_ay_write
    ld e,010h
    ld a,10
    call fire_ay_write
    ld e,0               ; falling envelope, holds at zero
    ld a,13
    jp fire_ay_write
fire_ay_write:
    out (0f5h),a
    ld a,e
    out (0f6h),a
    ret
fire_audio_restore:
    ld hl,fire_ay_saved
    ld d,6
fire_restore_ay_loop:
    ld e,(hl)
    ld a,d
    call fire_ay_write
    inc hl
    inc d
    ld a,d
    cp 14
    jr nz,fire_restore_ay_loop
    ret
fire_last_pop: db 0
fire_crackle_seed: db 0a7h
fire_ay_saved: defs 8,0

; Clear the entire HOME overlay on a visible-to-hidden transition. The ARM
; reserves scanlines 176..190 as black when hidden. No steady-frame copy cost.
fire_ui_frame:
    ld a,(057fdh)
    ld d,a
    ld a,(fire_last_ui)
    cp d
    ret z
    ld a,d
    ld (fire_last_ui),a
    or a
    ret nz
    ld hl,050c0h
    ld d,8
    call fire_ui_rows
    ld hl,050e0h
    ld d,7
    call fire_ui_rows
    ld hl,070c0h
    ld d,8
    call fire_ui_rows
    ld hl,070e0h
    ld d,7
    jp fire_ui_rows
fire_ui_rows:
    ld b,32
    xor a
fire_ui_cell:
    ld (hl),a
    inc l
    djnz fire_ui_cell
    inc h
    ld a,l
    sub 32
    ld l,a
    dec d
    jr nz,fire_ui_rows
    ret
fire_last_ui: db 255
