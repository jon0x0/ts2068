; HOME RAM bridge for the original VU-3D. Pasmo syntax.
; 6000-67FF is outside its 7800-FFFF program/model and the 69C0 scanner.
; CPU code, private stack and return cell remain HOME with DOCK 33h mapped.
org 06200h
initialize:
    di
    xor a
    ld (available),a
    call install
    ei
    ret
; Both USR gateways reinstall hooks after a file load and remove them before
; BASIC can save a full program image. Saved code remains stock VU-3D code.
startup_entry:
    call install
    call 07800h
    jr application_return
application_entry:
    call install
    call 07805h
application_return:
    push bc
    call uninstall
    pop bc
    ret
uninstall:
    ld hl,original_wire
    ld de,08418h
    ld bc,6
    ldir
    ld hl,original_shade
    ld de,09b36h
    ld bc,3
    ldir
    ret
install:
    ld a,0cdh
    ld (08418h),a
    ld hl,wire
    ld (08419h),hl
    ld a,0c3h
    ld (0841bh),a
    ld hl,08161h
    ld (0841ch),hl
    ld a,0c3h
    ld (09b36h),a
    ld hl,shade
    ld (09b37h),hl
    ret
wire:
    xor a
    ld (render_mode),a
    call accelerate
    ret nc
    ; Original display path if no compatible runtime is present.
    call 086c3h
    call 087abh
    call 08629h
    call 08afah
    call 08434h
    call 0858bh
    xor a
    call 0a8cdh
    jp 084aah
shade:
    ld a,(0e8c8h)
    and 010h
    ld a,1
    jr z,shade_mode
    inc a
shade_mode:
    ld (render_mode),a
    call accelerate
    ret nc
    call 09b6ch
    jp 09b39h
accelerate:
    push af
    push bc
    push de
    push hl
    push ix
    push iy
    ld (caller_sp),sp
    ld sp,067f0h
    di
    ; Reuse only the tiny original sine/cosine matrix setup. The native
    ; renderer handles vertices, projection, visibility and rasterization.
    ld ix,0dfe3h
    ld hl,0dfa7h
    call 0aba4h
    ld hl,0dfa7h
    ld de,parameters
    ld bc,9
    ldir
    ld hl,(0dfd6h)
    ld (parameters+9),hl
    ld hl,(0dfdbh)
    ld (parameters+11),hl
    ld a,(0dfddh)
    ld (parameters+13),a
    ld a,(0dfdeh)
    ld (parameters+14),a
    ld a,(0e8c8h)
    ld (parameters+15),a
    ld a,(render_mode)
    ld (parameters+16),a
    in a,(0f4h)
    ld (saved_f4),a
    in a,(0ffh)
    ld (saved_ff),a
    and 07fh
    out (0ffh),a
    ld a,030h
    out (0f4h),a
    ld a,(available)
    or a
    jr nz,connected
    ld hl,hello
    ld de,0b1f8h
    ld bc,8
    ldir
    ld bc,0
hello_wait:
    ld a,(0b100h)
    cp 0c7h
    jr z,hello_found
    dec bc
    ld a,b
    or c
    jr nz,hello_wait
    jp failed
hello_found:
    ld a,(0b107h)
    and 010h
    jp z,failed
    ld a,(0b111h)
    ld (request),a
    ld a,1
    ld (available),a
connected:
    ; Publish packet operation through the generic 64-byte input mailbox.
    ; Input byte 0 is reserved for the runtime's existing key byte.
    ld hl,0afdbh
    ld de,0
    ld bc,1824
    call upload
    jp c,failed
    ld hl,0c017h
    ld de,1824
    ld bc,2076
    call upload
    jp c,failed
    ld hl,parameters
    ld de,3900
    ld bc,17
    call upload
    jp c,failed
    ; Re-negotiate each time. Other Z80 editor operations have modified HOME
    ; screen memory since the previous render; force a complete viewport.
    ld hl,compiled_sp
    ld (0b116h),hl
    ld a,1
    ld (0b118h),a
    ld a,24
    ld (0b119h),a
    ld a,184
    ld (0b11ah),a
    ld a,11
    call command
    jp c,failed
    ld a,2
    ld (0b181h),a
    ld hl,64
    ld (0b114h),hl
    ld a,12
    call command
    jp c,failed
    ld a,3
    call command
    jp c,failed
    ld (compiled_sp),sp
    ld a,033h
    out (0f4h),a
    jp 0
compiled_sp: dw 0
compiled_return:
    ld a,030h
    out (0f4h),a
    xor a
    jr restore
failed:
    xor a
    ld (available),a
    scf
restore:
    push af
    ld a,(saved_f4)
    out (0f4h),a
    ld a,(saved_ff)
    out (0ffh),a
    pop af
    ld sp,(caller_sp)
    pop iy
    pop ix
    pop hl
    pop de
    pop bc
    ; Keep the success/failure carry while restoring the caller's A.
    ld (result_flags),a
    pop af
    ld a,(available)
    or a
    jr nz,success
    scf
    ret
success:
    or a
    ret
upload:
    ; Source and destination offset and remaining byte count survive each
    ; acknowledged packet. No source is read while hidden by DOCK.
    ld (source),hl
    ld (offset),de
    ld (remaining),bc
next_packet:
    ld hl,(remaining)
    ld a,h
    or a
    ld a,59
    jr nz,packet_size
    ld a,l
    cp 60
    jr c,packet_size
    ld a,59
packet_size:
    ld (packet_length),a
    ld b,0
    ld c,a
    ld hl,(remaining)
    or a
    sbc hl,bc
    ld (remaining),hl
    ld hl,(offset)
    ld (0b182h),hl
    add hl,bc
    ld (offset),hl
    ld a,1
    ld (0b181h),a
    ld a,c
    ld (0b184h),a
    ; Source C017+ is HOME; source AFDB is hidden by DOCK chunk 5.
    xor a
    out (0f4h),a
    ld hl,(source)
    ld de,staging
    ldir
    ld (source),hl
    ld a,030h
    out (0f4h),a
    ld hl,staging
    ld de,0b185h
    ld a,(packet_length)
    ld b,0
    ld c,a
    ldir
    ld hl,64
    ld (0b114h),hl
    ld a,12
    call command
    ret c
    ld a,13
    call command
    ret c
    ld hl,(remaining)
    ld a,h
    or l
    jr nz,next_packet
    ret
command:
    ld (0b110h),a
    ld a,(request)
    inc a
    ld (request),a
    ld (0b111h),a
    ld bc,0
wait:
    ld a,(request)
    ld d,a
    ld a,(0b104h)
    cp d
    jr nz,advance
    ld a,(0b102h)
    cp 1
    jr z,advance
    cp 3
    jr z,error
    or a
    ret
advance:
    dec bc
    ld a,b
    or c
    jr nz,wait
error:
    scf
    ret
hello: db "MBSTART!"
original_wire: db 0cdh,0c3h,086h,0cdh,0abh,087h
original_shade: db 0cdh,06ch,09bh
caller_sp: dw 0
saved_f4: db 0
saved_ff: db 0
available: db 0
request: db 0
render_mode: db 0
result_flags: db 0
source: dw 0
offset: dw 0
remaining: dw 0
packet_length: db 0
parameters: defs 17,0
staging: defs 59,0
end
