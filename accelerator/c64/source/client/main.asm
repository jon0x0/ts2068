; HOME-resident C64 PicoCart client. No guest ROM is embedded in this DCK.
VIDEO_MODE equ 2
org 0c000h
start:
    di
    ld sp,0dff0h
    call view_save
    call quad_save
    call ula_save
    call audio_save
    xor a
    out (0ffh),a
    call media_loading
    ld hl,hello
    ld de,0b1f8h
    ld bc,8
    ldir
    ld bc,0
wait_hello:
    ld a,(0b100h)
    cp 0c7h
    jr z,hello_ok
    dec bc
    ld a,b
    or c
    jr nz,wait_hello
    jp failed
hello_ok:
    ld a,(0b111h)
    ld (request),a
    ld hl,media_loading_roms
    ld de,0200h
    call media_text
    ld hl,64
    ld (0b114h),hl
    ld a,1
    call publish_packet
    ld a,(08008h)
    or a
    jp z,boot_failed
    call view_auto
    ld hl,0
    ld (0e000h),hl
    ld a,1
    ld (state),a
main_loop:
    call keyboard
    ld a,9
    call packet
run_loop:
    ld hl,19656
    ld (0b182h),hl
    ld a,4
    ld (0b181h),a
    ld a,12
    call command
    ld a,13
    call command_begin
    ; The ARM executes the next frame while the Z80 plays the previous
    ; frame's SID samples from HOME. Neither reads a live DOCK buffer.
    call audio_play
    call command_wait_start
    call view_follow_c64
    call view_render
    call border_update
    call audio_tail
    call audio_fetch
    jp main_loop
packet:
    ld (0b181h),a
    ld a,12
    call command
    ld a,13
    jp command
publish_packet:
    ld (0b181h),a
    ld a,12
    call command
    ld a,3
    jp command
command:
    call command_begin
command_wait_start:
    ld d,16
    ld bc,0
    jp command_wait
command_begin:
    ld (0b110h),a
    ld a,(request)
    inc a
    ld (request),a
    ld (0b111h),a
    ret
command_wait:
    ld a,(request)
    ld hl,0b104h
    cp (hl)
    jr z,command_done
    dec bc
    ld a,b
    or c
    jr nz,command_wait
    dec d
    jr nz,command_wait
    jp failed
command_done:
    ld a,(0b103h)
    or a
    jp nz,failed
    ret
keyboard:
    ld hl,0b182h
    ld bc,0fefeh
keyboard_row:
    in a,(c)
    cpl
    and 31
    ld (hl),a
    inc hl
    rlc b
    jr c,keyboard_row
    call joystick_read
    ld a,(0b182h)
    bit 0,a
    jr z,no_chord
    ld a,(0b189h)
    bit 1,a
    jr z,no_chord
    bit 0,a
    jp nz,exit
    ; QLEmu convention: D opens storage. J swaps sticks; S cycles audio.
    ld a,(0b188h)
    bit 3,a
    ld a,32
    jr nz,local_action
    ld a,(0b183h)
    bit 2,a
    ld a,22
    jr nz,local_action
    ld a,(0b183h)
    bit 1,a
    jr z,keyboard_view
    ld a,31
    jr local_action
keyboard_view:
    call view_keyboard
    ret
no_chord:
    xor a
    ld (view_latch),a
    ld (action_latch),a
    ret
local_action:
    ld e,a
    ld a,(action_latch)
    cp e
    ret z
    ld a,e
    ld (action_latch),a
    cp 22
    jp z,media_menu
    cp 31
    jr z,toggle_audio
    cp 32
    jr z,toggle_joystick
    call packet
    ret
toggle_joystick:
    ld a,(joystick_swap)
    xor 1
    ld (joystick_swap),a
    ret
joystick_read:
    ld a,14
    out (0f5h),a
    ld bc,01f6h
    in d,(c)
    inc b
    in e,(c)
    ld a,(joystick_swap)
    or a
    jr z,joystick_store
    ld a,d
    ld d,e
    ld e,a
joystick_store:
    ld a,d
    call joystick_convert
    ld (0b18ah),a
    ld a,e
    call joystick_convert
    ld (0b18bh),a
    ret
joystick_convert:
    ld h,a
    and 15
    ld l,a
    ld a,h
    rrca
    rrca
    rrca
    and 16
    or l
    or 224
    ret
joystick_swap: db 1
toggle_audio:
    ld a,(audio_enabled)
    inc a
    cp 3
    jr c,audio_mode_set
    xor a
audio_mode_set:
    ld (audio_enabled),a
    ld hl,0
    ld (0e000h),hl
    ld (audio_tail_count),hl
    call audio_mute
    ret
exit:
    ld a,30
    call packet
    call ula_restore
    call quad_restore
    call view_restore
    call audio_restore
    ld a,8
    call command
    xor a
    out (0f4h),a
    out (0ffh),a
    jp 0
boot_failed:
    call media_clear
    ld hl,media_boot_failed
    ld de,0000h
    call media_text
    ld hl,media_boot_help
    ld de,0200h
    call media_text
    ld hl,media_rom_help
    ld de,0300h
    call media_text
    ; Release native storage so an ejected PC volume can be remounted.
    ld a,30
    call packet
    ld a,8
    call command
failed:
    ld a,2
    ld (state),a
    out (0feh),a
    ; The exit chord remains available even after a missing ROM or busy lease.
    ld bc,0fefeh
    in a,(c)
    bit 0,a
    jr nz,failed
    ld b,07fh
    in a,(c)
    and 3
    jr nz,failed
    ; Request unload even when a failed transport cannot provide an ACK.
    ld a,8
    ld (0b110h),a
    ld a,(request)
    inc a
    ld (0b111h),a
    call ula_restore
    call view_restore
    call quad_restore
    call audio_restore
    xor a
    out (0f4h),a
    out (0ffh),a
    jp 0
hello: db 'MBSTART!'
request: db 0
state: db 0
action_latch: db 0
audio_enabled: db 1

; AY-3-8912 volume DAC. Tone/noise disabled; SID is mixed by the ARM core.
audio_save:
    ld hl,ay_saved
    ld c,0
audio_save_loop:
    ld a,c
    out (0f5h),a
    in a,(0f6h)
    ld (hl),a
    inc hl
    inc c
    ld a,c
    cp 14
    jr nz,audio_save_loop
    ld a,7
    out (0f5h),a
    ld a,(ay_saved+7)
    and 191
    or 63
    out (0f6h),a
    ld a,9
    out (0f5h),a
    xor a
    out (0f6h),a
    ld a,10
    out (0f5h),a
    xor a
    out (0f6h),a
    ret
audio_restore:
    ld hl,ay_saved
    ld c,0
audio_restore_loop:
    ld a,c
    out (0f5h),a
    ld a,(hl)
    out (0f6h),a
    inc hl
    inc c
    ld a,c
    cp 14
    jr nz,audio_restore_loop
    ret
audio_play:
    ld de,(0e000h)
    ld a,(audio_enabled)
    or a
    jr z,audio_mute
    cp 2
    jp z,audio_harmonic
    ; PCM is volume DAC output: all tone/noise gates off, port A input.
    ld a,7
    out (0f5h),a
    ld a,(ay_saved+7)
    and 191
    or 63
    out (0f6h),a
    ld h,d
    ld l,e
    srl h
    rr l
    srl h
    rr l
    ; Put three quarters under CPU/VIC/SID work and one quarter under
    ; conversion. The faster converter no longer needs a 3/8 tail.
    ld (audio_tail_count),hl
    ex de,hl
    or a
    sbc hl,de
    ex de,hl
    ld hl,0e002h
    call audio_render
    ld (audio_tail_source),hl
    ret
audio_tail:
    ld de,(audio_tail_count)
    ld hl,0
    ld (audio_tail_count),hl
    ld hl,(audio_tail_source)
audio_render:
    ld a,d
    or e
    ret z
    ld a,8
    out (0f5h),a
audio_sample:
    ld a,(hl)
    out (0f6h),a
    inc hl
    ld b,13
audio_delay:
    djnz audio_delay
    dec de
    ld a,d
    or e
    jr nz,audio_sample
    ret
audio_mute:
    ld hl,0
    ld (audio_tail_count),hl
    ld a,7
    out (0f5h),a
    ld a,(ay_saved+7)
    and 191
    or 63
    out (0f6h),a
    ld b,3
    ld c,8
audio_mute_channel:
    ld a,c
    out (0f5h),a
    xor a
    out (0f6h),a
    inc c
    djnz audio_mute_channel
    ret
; R13 is deliberately skipped: no envelope restart, R14/15 untouched.
audio_harmonic:
    bit 7,d
    ret z
    ld hl,0e002h
    ld c,0
audio_harmonic_register:
    ld a,c
    out (0f5h),a
    ld a,(hl)
    ld e,a
    ld a,c
    cp 7
    ld a,e
    jr nz,audio_harmonic_write
    ld a,(ay_saved+7)
    and 128
    or e
audio_harmonic_write:
    out (0f6h),a
    inc hl
    inc c
    ld a,c
    cp 13
    jr nz,audio_harmonic_register
    ret
audio_fetch:
    xor a
    ld (0b182h),a
    ld a,(audio_enabled)
    ld (0b183h),a
    ld a,25
    jp mp_render
ay_saved: defs 14,0
audio_tail_count: dw 0
audio_tail_source: dw 0e002h

; PicoVideo ULA+ border uses CLUT-0 PAPER 0 (entry 8). The renderer
; reserves that slot, so changing it cannot recolour black screen cells.
; Require four suitable frames before enabling quad; leave immediately
; when a fifth colour or fine horizontal detail appears.
view_follow_c64:
    ld a,(view_automatic)
    or a
    ret z
    ld a,(mode7_available)
    or a
    ret z
    ld a,(08009h)
    cp 3
    jr nz,view_follow7
    ld a,(quad_stable)
    cp 4
    jr nc,view_follow3
    inc a
    ld (quad_stable),a
    cp 4
    ret c
view_follow3:
    ld a,3
    jr view_follow_set
view_follow7:
    xor a
    ld (quad_stable),a
    ld a,7
view_follow_set:
    ld hl,view_backend
    cp (hl)
    ret z
    ld (hl),a
    ld a,1
    ld (view_dirty),a
    jp view_apply
view_automatic: db 1
quad_stable: db 0
border_update:
    ld a,(view_backend)
    cp 3
    jr z,border_custom
    cp 7
    jr nz,border_native
border_custom:
    ld a,(0b17ch)
    ld hl,border_last
    cp (hl)
    ret z
    ld (hl),a
    ld a,(0b17dh)
    ld e,a
    ld a,8
    call pv_write
    xor a
    out (0feh),a
    ret
border_native:
    ld a,255
    ld (border_last),a
    ld a,(0b17eh)
    out (0feh),a
    ret
border_last: db 255

quad_save:
    ld a,(mode7_available)
    or a
    ret z
    ld hl,quad_saved
    ld d,0
quad_save_loop:
    ld e,d
    ld a,044h
    call pv_write
    ld a,047h
    call pv_read
    ld (hl),a
    inc hl
    inc d
    ld a,d
    cp 4
    jr nz,quad_save_loop
    jp quad_index_restore
quad_restore:
    ld a,(mode7_available)
    or a
    ret z
    ld e,0
    ld a,044h
    call pv_write
    ld a,047h
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    ld hl,quad_saved
    ld d,4
quad_restore_loop:
    ld a,(hl)
    out (c),a
    inc hl
    dec d
    jr nz,quad_restore_loop
quad_index_restore:
    ; The shared font/quad table index has no readback on VGA firmware.
    ld e,0
    ld a,044h
    call pv_write
    ld a,045h
    jp pv_write
quad_saved: defs 4,0

; Four ULA+ groups cover every pair of the 16 C64 colours. Each group
; holds eight ink entries and eight paper entries; bits 7/6 select it.
ula_save:
    ld a,(mode7_available)
    or a
    ret z
    ld hl,ula_saved
    ld d,0
ula_save_loop:
    ld a,d
    call pv_read
    ld (hl),a
    inc hl
    inc d
    ld a,d
    cp 64
    jr nz,ula_save_loop
    ret
ula_upload:
    ld hl,c64_ula_palette
    jr ula_write
ula_restore:
    ld a,(mode7_available)
    or a
    ret z
    ld hl,ula_saved
ula_write:
    ld d,0
ula_write_loop:
    ld e,(hl)
    ld a,d
    call pv_write
    inc hl
    inc d
    ld a,d
    cp 64
    jr nz,ula_write_loop
    ret
ula_saved: defs 64,0
include "build/c64_palette.inc"
include "client/media_menu.inc"
