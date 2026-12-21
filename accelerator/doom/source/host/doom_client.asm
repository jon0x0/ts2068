; Dedicated DOOM bridge. Control code and the real stack stay in HOME C000+.
; Published data/code is immutable until B104 ACK; PUSH code runs at DOCK 8800
; and restores the HOME stack before returning from temporary video-stack use.
org 0c000h
start:
    di
    ld sp,0dff0h
    xor a
    out (0ffh),a
    ld a,033h
    out (0f4h),a
    ld a,(0b100h)
    cp 'D'
    jp nz,start
    ; Probe ULA+ and Mode 9 without enabling either prematurely.
    ld bc,0bf3bh
    ld a,64
    out (c),a
    ld b,0ffh
    in a,(c)
    cp 0ffh
    ld a,0
    jr z,detected
    inc a
    ld (maximum_mode),a
    ld bc,0bf3bh
    ld a,81
    out (c),a
    ld b,0ffh
    in a,(c)
    cp 0ffh
    ld a,1
    jr z,detected
    inc a
detected:
    ld (maximum_mode),a
    xor a
    ld (0b115h),a
    ld a,(maximum_mode)
    cp 2
    jr nz,window_probe_done
    ld bc,0bf3bh
    ld a,052h
    out (c),a
    ld b,0ffh
    in a,(c)
    cp 7
    jr nc,window_probe_done
    ld b,0bfh
    ld a,053h
    out (c),a
    ld b,0ffh
    in a,(c)
    and 07fh
    jr nz,window_probe_done
    ld a,1
    ld (0b115h),a
window_probe_done:
    ld a,(maximum_mode)
    or a
    jr z,default_selected
    ld a,1 ; start in usable full-resolution ULA+, rather than slow Mode 9
default_selected:
    ld (0b105h),a
    xor a
    ld (0b104h),a
    ld (0b106h),a
    ld (0b107h),a
    ld (0b112h),a
    xor a
    ld (0b113h),a
    inc a
    ld (0b117h),a ; frontend supports the temporary video-setting label
    ld a,05ah
    ld (0b10bh),a
    ; Native joystick ports, matching the existing accelerator clients.
    ld a,7
    out (0f5h),a
    ld bc,000f6h
    in a,(c)
    res 6,a
    out (0f6h),a
    call audio_init
wait_packet:
    ld a,(0b10bh)
    cp 05ah
    jp nz,start
    call controls
    ld a,(0b104h)
    cp 1
    jr nz,wait_packet
    ld a,(0b108h)
    ld (packet_mode),a
    cp 2
    jp z,draw_mode9
    cp 5
    jp z,draw_mode9
    ld a,(0b109h)
    or a
    call z,configure
    ld a,(0b114h)
    cp 2
    jp z,draw_push
    ld a,(packet_mode)
    cp 3
    jr z,attributes_only
    ld hl,00000h
    ld de,04000h
    call copy_plane
    ld de,06000h
    call copy_plane
    jp acknowledge
attributes_only:
    ld hl,00000h
    ld de,06000h
    call copy_plane
    jp acknowledge
draw_mode9:
    ld a,(0b109h)
    or a
    call z,configure
    ld a,(0b114h)
    or a
    jp nz,draw_mode9_push
    ld a,(packet_mode)
    cp 5
    jr z,run_mode9_code
    ; Full-page blocks use a sequential address; fast-window code sets rows.
    ld a,(0b109h)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld a,l
    out (0e2h),a
    ld a,h
    out (0e3h),a
    xor a
    out (0e1h),a
run_mode9_code:
    ; Code runs from immutable DOCK 0000 while the stack/ISR stay HOME.
    call 0000h
mode9_after_code:
    xor a
    out (0feh),a
    ld a,(0b10ah)
    or a
    jr z,acknowledge
    ld a,(hidden_page)
    ld e,a
    ld a,80
    call video_register
    ; Activate Mode 9 only after its first hidden page has been filled.
    ld e,9
    ld a,65
    call video_register
    ld e,1
    ld a,64
    call video_register
    ld a,(hidden_page)
    xor 1
    ld (hidden_page),a
    ; Register 50 latches at a video frame boundary. Leave a full 50 Hz frame
    ; before the next packet can write the page which used to be visible.
    call wait_page_flip
acknowledge:
    xor a
    ld (0b104h),a
    jp wait_packet
draw_mode9_push:
    ; Select the 16 KiB segment containing this eight-row packet.
    ld a,(0b109h)
    ld b,a
    ld a,(packet_mode)
    cp 5
    ld a,b
    jr nz,push_segment
    add a,6 ; the fast window starts at physical row 48
push_segment:
    srl a
    srl a
    inc a
    ld e,a
    ld a,052h
    call video_register
    ld e,0
    ld a,053h
    call video_register
draw_push:
    di
    ld (push_saved_sp),sp
    ld a,030h ; writes below 4000 must target HOME; code stays DOCK 8800
    out (0f4h),a
    jp 08800h
push_return:
    ; Generated code restored SP before reaching this HOME trampoline.
    ld a,033h
    out (0f4h),a
    ld e,0
    ld a,052h
    call video_register
    ; ULA IRQ pulses can occur while PUSH uses the video stack. Catch up from
    ; the ARM's stable 60 Hz mailbox after every bounded eight-row packet.
    call audio_service
    ei
    ld a,(packet_mode)
    cp 2
    jp z,mode9_after_code
    cp 5
    jp z,mode9_after_code
    jp acknowledge
    jp mode9_after_code
push_saved_sp: dw 0
; Port 20 bit 7 is the active-low video sync signal, as in the media player.
; Wait for high then low so requests made during sync wait for the next edge.
; Cache a failed probe and retain the fixed hold on boards without this signal.
wait_page_flip:
    ld a,(sync_state)
    or a
    jr z,page_latch_fixed
    ld de,2048
page_sync_high:
    in a,(020h)
    and 080h
    jr nz,page_sync_begin
    dec de
    ld a,d
    or e
    jr nz,page_sync_high
    jr page_sync_failed
page_sync_begin:
    xor a
    ld (sync_seen_low),a
    ld de,2048
page_sync_low:
    ld a,(sync_seen_low)
    or a
    jr nz,page_sync_ok
    in a,(020h)
    and 080h
    jr z,page_sync_ok
    dec de
    ld a,d
    or e
    jr nz,page_sync_low
page_sync_failed:
    xor a
    ld (sync_state),a
page_latch_fixed:
    ld bc,4096
page_latch_wait:
    dec bc
    ld a,b
    or c
    jr nz,page_latch_wait
    ret
page_sync_ok:
    ld a,(sync_state)
    cp 255
    jr nz,page_sync_validated
    ; Validate a whole period once. Reject a floating/rapidly toggling input,
    ; not just stuck-high/low signals, before trusting it for page ownership.
    ld de,2048
page_period_high:
    in a,(020h)
    and 080h
    jr nz,page_period_begin
    dec de
    ld a,d
    or e
    jr nz,page_period_high
    jr page_sync_failed
page_period_begin:
    xor a
    ld (sync_seen_low),a
page_period_low:
    ld a,(sync_seen_low)
    or a
    jr nz,page_period_done
    in a,(020h)
    and 080h
    jr z,page_period_done
    dec de
    ld a,d
    or e
    jr nz,page_period_low
    jr page_sync_failed
page_period_done:
    ld a,d
    cp 6 ; fewer than ~512 polls is too fast for 50/60 Hz video
    jr nc,page_sync_failed
page_sync_validated:
    ld a,1
    ld (sync_state),a
    ret
sync_state: db 255
sync_seen_low: db 0
copy_plane:
    ld bc,01800h
copy_plane_block:
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    jp pe,copy_plane_block
    ret
configure:
    ; A window packet always disables its capture window before ACK.
    ld a,(packet_mode)
    cp 2
    jp z,configure_mode9
    cp 5
    jp z,configure_mode9
    ld b,a
    ld a,(configured_mode)
    cp b
    ret z
    ld a,b
    ld (configured_mode),a
    ; Disable old Mode 9 before publishing a native ECM screen.
    ld e,0
    ld a,65
    call video_register
    ld a,2
    out (0ffh),a
    ld a,(packet_mode)
    or a
    ld e,0
    jr z,configure_enable
    ld e,2
    ld a,65
    call video_register
    ld hl,0b000h
    ld d,0
palette:
    ld e,(hl)
    ld a,d
    call video_register
    inc hl
    inc d
    ld a,d
    cp 64
    jr nz,palette
    ld a,(packet_mode)
    cp 3
    jr nz,bitmap_ready
    ld hl,04000h
    ld de,04001h
    ld bc,6143
    ld (hl),0f0h
    ldir
bitmap_ready:
    ld e,1
configure_enable:
    ld a,64
    jp video_register
configure_mode9:
    ld a,(packet_mode)
    cp 5
    jr nz,mode9_full_setup
    ld a,(configured_mode)
    cp 5
    jr z,mode9_write_page
    ld a,5
    ld (configured_mode),a
    call clear_mode9_pages
    jr mode9_write_page
mode9_full_setup:
    ld a,2
    ld (configured_mode),a
mode9_write_page:
    ld a,(hidden_page)
    ld (0b116h),a
    ld e,a
    ld a,81
    jp video_register
clear_mode9_pages:
    ld e,0
    ld a,65
    call video_register
    ld e,0
    ld a,64
    call video_register
    ld e,0
    ld a,81
    call video_register
    call clear_mode9_page
    ld e,1
    ld a,81
    call video_register
    jp clear_mode9_page
clear_mode9_page:
    xor a
    out (0e1h),a
    out (0e2h),a
    out (0e3h),a
    ld d,12
clear_mode9_chunk:
    ld b,0
clear_mode9_group:
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    out (0e0h),a
    djnz clear_mode9_group
    dec d
    jr nz,clear_mode9_chunk
    ret
video_register:
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    out (c),e
    ret
controls:
    di ; serialize joystick register selection with AY audio IRQ
    ld e,0
    ld bc,0fbfeh ; Q forward
    in a,(c)
    bit 0,a
    jr nz,no_up
    set 0,e
no_up:
    ld b,0fdh ; A backward
    in a,(c)
    bit 0,a
    jr nz,no_down
    set 1,e
no_down:
    ld b,0dfh ; O/P turn, U use
    in a,(c)
    bit 1,a
    jr nz,no_left
    set 2,e
no_left:
    bit 0,a
    jr nz,no_right
    set 3,e
no_right:
    bit 3,a
    jr nz,no_use
    set 5,e
no_use:
    ld b,07fh ; SPACE opens/activates
    in a,(c)
    bit 0,a
    jr nz,no_space_use
    set 5,e
no_space_use:
    ; M cycles available video modes on a key-down edge.
    and 4
    ld d,a
    ld a,(mode_latch)
    cp d
    jr z,mode_same
    ld a,d
    ld (mode_latch),a
    or a
    jr nz,mode_same
    ld a,(0b105h)
mode_advance:
    ld hl,next_modes
    ld c,a
    ld b,0
    add hl,bc
    ld a,(hl)
    ld d,a
    ld a,(maximum_mode)
    or a
    jr z,mode_zero
    cp 1
    ld a,d
    jr nz,mode_set
    cp 2
    jr z,mode_advance
    cp 5
    jr z,mode_advance
    jr mode_set
mode_zero:
    xor a
mode_set:
    ld (0b105h),a
mode_same:
    ld bc,0bffeh ; ENTER fire/menu select, H escape/menu
    in a,(c)
    bit 0,a
    jr nz,no_enter
    set 6,e
no_enter:
    bit 4,a
    jr nz,no_escape
    set 7,e
no_escape:
    ld a,14
    out (0f5h),a
    ld bc,003f6h
    in a,(c)
    cpl
    bit 0,a
    jr z,joy_down
    set 0,e
joy_down:
    bit 1,a
    jr z,joy_left
    set 1,e
joy_left:
    bit 2,a
    jr z,joy_right
    set 2,e
joy_right:
    bit 3,a
    jr z,joy_fire
    set 3,e
joy_fire:
    bit 7,a
    jr z,joy_done
    set 4,e
joy_done:
    ld a,e
    ld (0b106h),a
    ld bc,0f7feh ; 1..5 weapon selection
    in a,(c)
    cpl
    and 31
    ld d,a
    ld b,0efh ; 6 and 7
    in a,(c)
    bit 4,a
    jr nz,no_six
    set 5,d
no_six:
    bit 3,a
    jr nz,no_seven
    set 6,d
no_seven:
    ld a,d
    ld (0b107h),a
    ld d,0
    ld b,0feh ; CAPS SHIFT runs
    in a,(c)
    bit 0,a
    jr nz,no_run
    set 0,d
no_run:
    ld (shift_row),a
    ; C cycles standard ECM style: colour, two-pixel blocks, brighter colour.
    and 8
    ld e,a
    ld a,(contrast_latch)
    cp e
    jr z,contrast_same
    ld a,e
    ld (contrast_latch),a
    or a
    jr nz,contrast_same
    ld a,(0b113h)
    inc a
    cp 3
    jr c,contrast_set
    xor a
contrast_set:
    ld (0b113h),a
contrast_same:
    ; V cycles just the ULA+ resolutions without visiting the Mode 9 modes.
    ld a,(shift_row)
    and 16
    ld e,a
    ld a,(resolution_latch)
    cp e
    jr z,resolution_same
    ld a,e
    ld (resolution_latch),a
    or a
    jr nz,resolution_same
    ld a,(maximum_mode)
    or a
    jr z,resolution_same
    ld a,(0b105h)
    cp 1
    ld a,4
    jr z,resolution_set
    ld a,(0b105h)
    cp 4
    ld a,3
    jr z,resolution_set
    ld a,1
resolution_set:
    ld (0b105h),a
resolution_same:
    ld b,07fh ; SYMBOL SHIFT strafes
    in a,(c)
    bit 1,a
    jr nz,no_strafe
    set 1,d
no_strafe:
    ld a,d
    ld (0b112h),a
    ei
    ret
; Private HOME IM2 vector, independent of the ROM and of packet copies.
audio_init:
    ld hl,0e000h
    ld de,0e001h
    ld bc,256
    ld (hl),0e2h
    ldir
    ld a,0c3h
    ld (0e2e2h),a
    ld hl,audio_irq
    ld (0e2e3h),hl
    ld a,0e0h
    ld i,a
    im 2
    ei
    ret
audio_irq:
    call audio_service
    ei
    reti
audio_service:
    push af
    push bc
    push de
    push hl
    ; An IRQ can cover the short active-low sync pulse. Latch it before the
    ; AY copy so the page wait can still observe that frame boundary.
    in a,(020h)
    and 080h
    jr nz,audio_sync_sampled
    ld a,1
    ld (sync_seen_low),a
audio_sync_sampled:
    ld a,(0b120h)
    bit 0,a
    jr nz,audio_irq_done
    ld (audio_expected),a
    ld hl,0b121h
    ld de,audio_buffer
    ld bc,11
    ldir
    ld a,(audio_expected)
    ld hl,0b120h
    cp (hl)
    jr nz,audio_irq_done
    ld hl,audio_buffer
    ld e,0
audio_register:
    ld bc,0fff5h
    out (c),e
    inc c
    ld a,(hl)
    out (c),a
    inc hl
    inc e
    ld a,e
    cp 11
    jr nz,audio_register
    ld a,14
    out (0f5h),a
audio_irq_done:
    pop hl
    pop de
    pop bc
    pop af
    ret
audio_expected: db 0
audio_buffer: defs 11,0
maximum_mode: db 0
packet_mode: db 0
mode_latch: db 4
contrast_latch: db 8
resolution_latch: db 16
shift_row: db 255
hidden_page: db 1
configured_mode: db 255
next_modes: db 1,4,0,5,3,2
end
