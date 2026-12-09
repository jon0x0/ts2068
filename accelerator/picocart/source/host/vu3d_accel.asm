; HOME RAM bridge for the original VU-3D. Pasmo syntax.
; 6000-67FF is outside its 7800-FFFF program/model and the 69C0 scanner.
; CPU code, private stack and return cell remain HOME with DOCK 33h mapped.
org 06200h
include "build/vu3d-gray.inc"
include "build/vu3d-controls.inc"
initialize:
    di
    ld a,010h
    out (0f4h),a
    ld hl,08600h
    ld de,06800h
    ld bc,controls_length
    ldir
    xor a
    out (0f4h),a
    ld (available),a
    ld (geometry_valid),a
    ld (view_mode),a
    ld (picture_active),a
    call probe_gray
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
    ld hl,original_display
    ld de,0812ah
    ld bc,3
    ldir
    ld hl,original_picture
    ld de,081adh
    ld bc,3
    ldir
    ld hl,original_number
    ld de,07fc4h
    ld bc,3
    ldir
    ld a,20
    ld (0818eh),a
    ld a,1
    ld (08189h),a
    ld hl,080d3h
    ld (07bb6h),hl
    ld hl,07a0ah
    ld (07bb9h),hl
    ld hl,081adh
    ld (08220h),hl
    ld hl,0ade9h
    ld (0837dh),hl
    ret
install:
    ld a,0cdh
    ld (08418h),a
    ld hl,wire
    ld (08419h),hl
    ld a,0c3h
    ld (0841bh),a
    ld hl,view_resume
    ld (0841ch),hl
    ld a,0c3h
    ld (09b36h),a
    ld hl,shade
    ld (09b37h),hl
    ld a,0cdh
    ld (0812ah),a
    ld hl,begin_display
    ld (0812bh),hl
    ld a,0c3h
    ld (081adh),a
    ld hl,picture_loop
    ld (081aeh),hl
    ld hl,number_key
    ld (07fc5h),hl
    ; WU-3D-like normal ~7 degrees, Shift one quarter of that.
    ld a,5
    ld (08189h),a
    ld hl,print_handler
    ld (07bb6h),hl
    ld hl,07ae0h
    ld (07bb9h),hl
    ld hl,08385h
    ld (08220h),hl
    ld hl,rotation_fix
    ld (0837dh),hl
    ret
begin_display:
    xor a
    ld (geometry_valid),a
    ld (view_mode),a
    ld (picture_active),a
    ld hl,(0c017h)
    ret
number_key:
    call 08061h
    cp '0'
    ret c
    cp '8'
    ret nc
    ; The direct cartridge scanner has no key-up wait. Numeric prompts
    ; share 7FC4: consume one digit once, without changing held rotation.
    push af
    push bc
number_release:
    ld bc,000feh
    in a,(c)
    and 31
    cp 31
    jr nz,number_release
    pop bc
    pop af
    ret
view_resume:
    ld a,(picture_active)
    or a
    jp z,08161h
    jp 081adh
picture_loop:
    ld a,(picture_active)
    or a
    jr z,picture_banner
    ld a,(banner_dirty)
    or a
    jr z,picture_banner_done
picture_banner:
    xor a
    ld (banner_dirty),a
    call 0ab75h
    db 8,2,"V:GOURAUD A:AA T:STYLE",0
picture_banner_done:
    ld a,1
    ld (picture_active),a
    ld bc,0fbfeh
    in a,(c)
    bit 0,a ; Q keeps the original return-to-display action.
    jr nz,picture_keys
    xor a
    ld (picture_active),a
    jp original_picture_loop
picture_keys:
    call quality_keys
    ld bc,0fefeh
    in a,(c)
    bit 4,a ; V directly selects Gouraud in the original Picture controls.
    jr nz,picture_style_keys
gouraud_release:
    in a,(c)
    bit 4,a
    jr z,gouraud_release
    ld a,9
    jr select_view
picture_style_keys:
    ld bc,0fbfeh
    in a,(c)
    bit 1,a ; W = wireframe
    jr nz,texture_key
    xor a
    jr select_view
texture_key:
    bit 4,a ; T cycles Bayer, halftone and shaded-with-edges.
    jr nz,camera_keys
    ld a,(view_mode)
    inc a
    cp 5
    jr nz,texture_next
    ld a,9 ; Gouraud smooth shading
texture_next:
    cp 2
    jr nc,texture_min
    ld a,2
texture_min:
    cp 10
    jr c,select_view
    ld a,2
select_view:
    ld (view_mode),a
    call style_hint
    ; Debounce mode keys; held rotation keys deliberately repeat.
mode_release:
    ld bc,0fbfeh
    in a,(c)
    and 012h
    cp 012h
    jr nz,mode_release
    jp 08385h
camera_keys:
    ld bc,0effeh ; 6,7,8
    in a,(c)
    and 01ch
    cp 01ch
    jp nz,0817fh
    ld bc,0f7feh ; 5
    in a,(c)
    bit 4,a
    jp z,0817fh
    ld bc,07ffeh ; M,N
    in a,(c)
    and 00ch
    cp 00ch
    jp nz,0817fh
    ld bc,0fbfeh ; R
    in a,(c)
    bit 3,a
    jp z,0817fh
    ld bc,0fdfeh ; F
    in a,(c)
    bit 3,a
    jp z,0817fh
    bit 4,a ; G = detected four-gray ECM viewer
    jr nz,original_picture_loop
    ld a,(gray_supported)
    or a
    jr z,original_picture_loop
    call wire
    call gray_enter
    jp 08385h
original_picture_loop:
    ld a,(0dfe1h)
    jp 081b0h
wire:
    ld a,(view_mode)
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
    ld (view_mode),a
    ld (render_mode),a
    ld a,1
    ld (banner_dirty),a
    call accelerate
    jr c,shade_fallback
    ld a,(render_mode)
    cp 2
    jr nz,shade_done
    ld a,(gray_supported)
    or a
    jr z,shade_done
    call gray_enter
    call accelerate
    jr c,shade_fallback
shade_done:
    or a
    ret
shade_fallback:
    call 09b6ch
    jp 09b39h
gray_enter:
    ld a,(gray_supported)
    or a
    ret z
    ld a,(available)
    or a
    ret z
    push af
    push bc
    push de
    push hl
    push ix
    push iy
    di
    ld a,1
    ld (banner_dirty),a
    ld a,080h
    out (0f4h),a
    ld hl,0f800h
    ld de,0c900h
    ld bc,gray_length
    ldir
    xor a
    out (0f4h),a
    ld a,(view_mode)
    call 0c900h
gray_returned:
    ; A failed/unsupported viewer can return before the Shade/G initiating
    ; key is released. Do not interpret the same press as another G action.
gray_key_up:
    ld bc,0fdfeh
    in a,(c)
    bit 4,a
    jr z,gray_key_up
    ld a,(gray_capability)
    or a
    jr nz,gray_capability_checked
    ld (gray_supported),a
gray_capability_checked:
    ; The isolated viewer advanced the shared mailbox sequence.
    ld a,030h
    out (0f4h),a
    ld a,(0b111h)
    ld (request),a
    xor a
    out (0f4h),a
    pop iy
    pop ix
    pop hl
    pop de
    pop bc
    pop af
    ret
probe_gray:
    xor a
    ld (gray_supported),a
    ld bc,0bf3bh
    in a,(c)
    and 07fh
    ld (probe_selector),a
    ld a,62
    call gray_read_reg
    ld (probe62),a
    ld a,63
    call gray_read_reg
    ld (probe63),a
    ld a,63
    ld e,055h
    call gray_write_reg
    ld a,63
    call gray_read_reg
    cp 055h
    jr nz,probe_restore
    ld a,62
    ld e,0aah
    call gray_write_reg
    ld a,62
    call gray_read_reg
    cp 0aah
    jr nz,probe_restore
    ld a,63
    call gray_read_reg
    cp 055h
    jr nz,probe_restore
    ld a,1
    ld (gray_supported),a
probe_restore:
    ld a,(probe62)
    ld e,a
    ld a,62
    call gray_write_reg
    ld a,(probe63)
    ld e,a
    ld a,63
    call gray_write_reg
    ld bc,0bf3bh
    ld a,(probe_selector)
    out (c),a
    ret
gray_read_reg:
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    in a,(c)
    ret
gray_write_reg:
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    out (c),e
    ret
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
    ld hl,quality
    or (hl)
    ld (parameters+16),a
    ; VU-3D's established runtime state is HOME, normal video (F4=FF=0).
    ; SCLD port readback is not a reliable software shadow on hardware.
    xor a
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
    ; Resolve pending module replacement before deciding whether its model
    ; cache is still valid. No-op is part of this application's packet ABI.
    xor a
    ld (0b181h),a
    ld hl,64
    ld (0b114h),hl
    ld a,12
    call command
    jp c,failed
    ld a,13
    call command
    jp c,failed
    ld a,(0b105h)
    ld b,a
    ld a,(cached_generation)
    cp b
    jr z,generation_checked
    xor a
    ld (geometry_valid),a
generation_checked:
    ld a,(geometry_valid)
    or a
    jr nz,upload_camera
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
    ld a,1
    ld (geometry_valid),a
    ld a,(0b105h)
    ld (cached_generation),a
upload_camera:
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
    ld (geometry_valid),a
    scf
restore:
    xor a
    out (0f4h),a
    out (0ffh),a
    ld sp,(caller_sp)
    pop iy
    pop ix
    pop hl
    pop de
    pop bc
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
; The bridge jumps to view_resume after a native view, while saved VU-3D code
; retains all original instructions and input-loop entry points.
original_wire: db 0cdh,0c3h,086h,0cdh,0abh,087h
original_shade: db 0cdh,06ch,09bh
original_display: db 02ah,017h,0c0h
original_picture: db 03ah,0e1h,0dfh
original_number: db 0cdh,061h,080h
caller_sp: dw 0
available: db 0
request: db 0
render_mode: db 0
view_mode: db 0
picture_active: db 0
geometry_valid: db 0
cached_generation: db 0
banner_dirty: db 0
gray_supported: db 0
probe_selector: db 0
probe62: db 0
probe63: db 0
source: dw 0
offset: dw 0
remaining: dw 0
packet_length: db 0
parameters: defs 17,0
staging: defs 59,0
end
