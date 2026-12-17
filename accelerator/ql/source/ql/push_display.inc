; Execute firmware-generated PUSH code with HOME video and HOME client mapped.
; The compiler restores SP and jumps to push_sp+2. No display LDIR remains.
configure_push:
    ld (0b118h),a
    ld hl,push_sp
    ld (0b116h),hl
    xor a
    ld (0b119h),a
    ld a,192
    ld (0b11ah),a
    ld a,11
    jp command
draw_push:
    ld (push_sp),sp
    ld a,033h
    out (0f4h),a
    jp 0
push_sp: dw 0
push_resume:
    ld a,030h
    out (0f4h),a
    ret
