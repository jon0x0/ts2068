; QL IPC BEEP -> AY channel A. Updated with each presented guest frame.
; Pitch table uses the IPC's 11MHz/15 clock and TS2068 AY 1.76475MHz.
; Duration/status are maintained in guest cycles by hardware.inc.
; Extended gradient/random/fuzzy effects are not synthesized yet.
audio_save:
    ld hl,audio_saved
    ld b,14
    xor a
audio_save_loop:
    out (0f5h),a
    ld c,a
    in a,(0f6h)
    ld (hl),a
    inc hl
    ld a,c
    inc a
    djnz audio_save_loop
    call joystick_save
    ld a,(joystick_mixer)
    and 128
    or 62
    ld e,a
    ld a,7
    call audio_write
    jp audio_mute
audio_restore:
    ld hl,audio_saved
    ld b,14
    xor a
audio_restore_loop:
    ld e,(hl)
    call audio_write
    inc hl
    inc a
    djnz audio_restore_loop
    ret
; A=register, E=value, preserves A and loop registers.
audio_write:
    out (0f5h),a
    push af
    ld a,e
    out (0f6h),a
    pop af
    ret
audio_mute:
    ld e,0
    ld a,8
    call audio_write
    inc a
    call audio_write
    inc a
    jp audio_write
audio_play:
    ld a,(0b160h)
    cp 'A'
    jp nz,audio_mute
    ld a,(0b161h)
    cp 'Y'
    jp nz,audio_mute
    ld a,(audio_generation)
    ld b,a
    ld a,(0b162h)
    ld (audio_generation),a
    cp b
    ld a,(0b163h)
    jr z,audio_same
    ; A completed short beep gets one audible frame; STOP never replays it.
    and 2
    jr audio_check
audio_same:
    and 1
audio_check:
    jp z,audio_mute
    ld a,(0b164h)
    ld e,a
    ld a,(0b16ah)
    bit 7,a
    jr z,audio_pitch
    ld a,(0b165h)
    ld e,a
audio_pitch:
    ld d,0
    ld hl,audio_periods
    add hl,de
    add hl,de
    ld e,(hl)
    inc hl
    ld d,(hl)
    ; Finite-duration IPC loop has 55 extra machine cycles per half wave.
    ld hl,(0b168h)
    ld a,h
    or l
    ex de,hl
    jr z,audio_period
    ld de,17
    add hl,de
audio_period:
    ld e,l
    xor a
    call audio_write
    ld e,h
    inc a
    call audio_write
    ld a,8
    ld e,12
    jp audio_write
audio_generation: db 0
audio_saved: defs 14
audio_periods:
include "ql/audio_periods.inc"
