; Shared runner for trusted APC-supplied pages, separate from legacy command 11.
mp_render:
    ld (0b184h),a
    ld hl,push_sp
    ld (0b186h),hl
    ld a,(0b184h)
    cp 25
    ld a,19
    jr z,mp_normal_compute
    call mp_compute_audio
    jr mp_draw_loop
mp_normal_compute:
    call mp_compute
mp_draw_loop:
    ld a,26
    call command
    call execute_page
    ld hl,(0b136h)
    ld (0b116h),hl
    ld hl,(0b138h)
    ld (0b118h),hl
    ld a,27
    call command
    ld a,(0b17fh)
    or a
    jr nz,mp_draw_done
    ld a,20
    call mp_compute
    jr mp_draw_loop
mp_draw_done:
    ld a,21
mp_compute:
    ld (0b181h),a
    ld a,12
    call command
    ld a,13
    jp command
; C64 pipeline: finish the old HOME audio block while ARM renders the frame.
mp_compute_audio:
    ld (0b181h),a
    ld a,12
    call command
    ld a,13
    call command_begin
    call audio_tail
    jp command_wait_start
