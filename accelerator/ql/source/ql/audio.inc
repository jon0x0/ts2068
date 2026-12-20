; QSound -> all AY channels; IPC BEEP -> channel A, per presented frame.
; Pitch table uses the IPC's 11MHz/15 clock and TS2068 AY 1.76475MHz.
; Duration/status are maintained in guest cycles by hardware.inc.
; Extended gradient/random/fuzzy effects are not synthesized yet.
audio_save:
    xor a
    ld (audio_envelope_valid),a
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
    xor a
    ld (audio_envelope_valid),a
    ld e,0
    ld a,8
    call audio_write
    inc a
    call audio_write
    inc a
    jp audio_write
audio_play:
    ld a,(0b160h)
    cp 'Q'
    jr nz,audio_ipc
    ld a,(0b161h)
    cp 'Y'
    jp z,audio_qsound
audio_ipc:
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
    ld a,(joystick_mixer)
    and 128
    or 62
    ld e,a
    ld a,7
    call audio_write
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
; QSound metadata contains converted registers 0..13 at B164..B171.
; Keep TS2068 port A as an input and port B's original direction.
audio_qsound:
    ld hl,0b164h
    xor a
    ld b,13
audio_qsound_loop:
    ld e,(hl)
    cp 7
    jr nz,audio_qsound_write
    push af
    ld a,e
    and 63
    ld e,a
    ld a,(joystick_mixer)
    and 128
    or e
    ld e,a
    pop af
audio_qsound_write:
    call audio_write
    inc hl
    inc a
    djnz audio_qsound_loop
    ; Register 13 is a strobe: equal values must retrigger on guest writes,
    ; but an unchanged frame must never restart the hardware envelope.
    ld a,(audio_envelope_valid)
    or a
    jr z,audio_qsound_envelope
    ld hl,0b172h
    ld de,audio_envelope
    ld b,4
audio_qsound_compare:
    ld a,(de)
    cp (hl)
    jr nz,audio_qsound_envelope
    inc hl
    inc de
    djnz audio_qsound_compare
    ret
audio_qsound_envelope:
    ld hl,0b172h
    ld de,audio_envelope
    ld bc,4
    ldir
    ld a,1
    ld (audio_envelope_valid),a
    ld a,(0b171h)
    ld e,a
    ld a,13
    jp audio_write
audio_envelope_valid: db 0
audio_envelope: defs 4
audio_saved: defs 14
audio_periods:
include "ql/audio_periods.inc"
