; Isolated viewer and compact staging in HOME C900-DF9F polygon scratch.
; original editor/ROM/scanner code is never executed with DF2 covering it.
org 0c900h
include "build/vu3d-controls.inc"
gray_start:
    ld (style),a
    ld a,b
    ld (ula_present),a
    ld (ula_ecm_cap),a
    ld a,(style)
    cp 9
    ld a,(quality)
    jr nz,initial_quality
    or 040h
initial_quality:
    ld (options),a
    di
    ld (return_sp),sp
    ld sp,0df90h
    xor a
    ld (gray_capable),a
    ld (hires),a
    ld (ramp),a
    ld (text_wide),a
    ld (selector_saved),a
    ld (mode_saved),a
    ld a,(ula_present)
    or a
    jr z,native_entry
    ld bc,0bf3bh
    in a,(c)
    ld (old_selector),a
    ld a,1
    ld (selector_saved),a
    ld d,0
    ld hl,old_palette
save_palette:
    ld a,d
    call read_reg
    ld (hl),a
    inc hl
    inc d
    ld a,d
    cp 64
    jr nz,save_palette
    ld a,64
    call read_reg
    ld (old_enable),a
    cp 2
    jp nc,native_entry
    ld a,65
    call read_reg
    ld (old_mode),a
    cp 7
    jp nc,native_palette_entry
    ld a,1
    ld (mode_saved),a
    call m9_probe
    jr viewer_backup
native_entry:
    xor a
    ld (ula_present),a
native_palette_entry:
    xor a
    ld (ula_ecm_cap),a
    ld a,3
    ld (hires),a
viewer_backup:
    ; Both standard and ULA+ ECM need DF2, so the isolated viewer is used
    ; even on an original TS2068 without any palette/video extension.
    ld a,004h
    out (0f4h),a
    ld hl,06000h
    ld de,04000h
    ld bc,6144
    ldir
    ld a,030h
    out (0f4h),a
    ld a,(0b111h)
    ld (request),a
    ld a,(0b105h)
    ld (generation),a
    xor a
    out (0f4h),a
    inc a
    ld (gray_capable),a
    ld e,2
    jp set_video
gray_controls:
    ld bc,0fbfeh
    in a,(c)
    bit 0,a
    jp z,gray_release
    ld bc,0fefeh
    in a,(c)
    ld bc,20
    bit 0,a
    jr nz,step_set
    ld bc,5
step_set:
    ld (step),bc
    ld ix,0dfe4h
    ld bc,0effeh
    in a,(c)
    bit 2,a ; 8
    jr nz,left_key
    ld bc,(step)
    jr turn
left_key:
    ld bc,0f7feh
    in a,(c)
    bit 4,a ; 5
    jr nz,up_key
    call negative_step
    jr turn
up_key:
    inc ix
    ld bc,0effeh
    in a,(c)
    bit 3,a ; 7
    jr nz,down_key
    ld bc,(step)
    jr turn
down_key:
    bit 4,a ; 6
    jr nz,view_keys
    call negative_step
turn:
    call angular_step
    ld l,(ix+0)
    ld h,(ix+3)
    add hl,bc
    call 0ade9h
    ld (ix+0),l
    ld (ix+3),h
    call gray_render
    jp c,gray_exit
    jr gray_controls
view_keys:
    call extra_keys
    ; Fixed camera increments: 4 normally, 1 with Shift. Rotation above
    ; retains its continuous 12/3 angular step and held-key repetition.
    ld a,(step)
    cp 20
    ld hl,1
    jr nz,camera_step_set
    ld l,4
camera_step_set:
    ld (step),hl
    ld bc,0fefeh
    in a,(c)
    bit 3,a ; C
    jp z,cycle_ramp
    ld bc,0bffeh
    in a,(c)
    bit 4,a ; H
    jp z,toggle_hires
    ld bc,07ffeh
    in a,(c)
    bit 2,a ; M
    jr z,magnify
    bit 3,a ; N
    jr z,near
    ld bc,0fbfeh
    in a,(c)
    bit 3,a ; R
    jr z,reduce
    ld bc,0fdfeh
    in a,(c)
    bit 3,a ; F
    jr z,far
    jp gray_controls
magnify:
    ld hl,(0dfdbh)
    ld de,(step)
    add hl,de
    ld a,h
    cp 060h
    jr c,set_zoom
    ld hl,05fffh
    jr set_zoom
reduce:
    ld hl,(0dfdbh)
    ld de,(step)
    or a
    sbc hl,de
    jr nc,set_zoom
    ld hl,0
set_zoom:
    ld (0dfdbh),hl
    jr camera_changed
near:
    ld hl,(0dfd6h)
    ld de,(step)
    or a
    sbc hl,de
    jr clamp_depth
far:
    ld hl,(0dfd6h)
    ld de,(step)
    add hl,de
clamp_depth:
    bit 7,h
    jr nz,negative_depth
    ld a,h
    cp 060h
    jr c,set_depth
    ld hl,05fffh
    jr set_depth
negative_depth:
    ld a,h
    cp 0a0h
    jr nc,set_depth
    ld hl,0a001h
set_depth:
    ld (0dfd6h),hl
camera_changed:
    call gray_render
    jp c,gray_exit
    call all_released
    jp gray_controls
negative_step:
    ld hl,0
    ld de,(step)
    or a
    sbc hl,de
    ld b,h
    ld c,l
    ret
all_released:
    ld bc,000feh
    in a,(c)
    and 31
    cp 31
    jr nz,all_released
    ret
toggle_hires:
    ld a,(hires)
    cp 1
    jr z,select_default_ecm
    ld a,1
    jp video_cycle_set
select_default_ecm:
    ld a,(ula_ecm_cap)
    or a
    ld a,0
    jp nz,video_cycle_set
    ld a,3
    jp video_cycle_set
cycle_ramp:
    ld a,(ramp)
    inc a
    cp 3
    jr c,ramp_set
    xor a
ramp_set:
    ld (ramp),a
    ld a,(hires)
    cp 2
    jp z,video_cycle_set
    cp 3
    jp z,video_cycle_set
    jp select_default_ecm
    ld e,2
set_video:
    ld a,(ula_present)
    or a
    jr z,video_accepted
    ld a,(hires)
    cp 3
    jr z,video_accepted
    cp 1
    jr z,video_accepted
    ld a,(ula_ecm_cap)
    or a
    jr z,video_accepted
    ld a,65
    call write_reg
    ld a,65
    call read_reg
    cp e
    jr z,video_accepted
    ld a,(hires)
    or a
    jp nz,select_default_ecm
    xor a
    ld (ula_ecm_cap),a
    ld a,3
    ld (hires),a
video_accepted:
    ld a,1
    ld (force_refresh),a
    ld (chrome_dirty),a
    ld a,(hires)
    cp 1
    jr z,wide_selected
    cp 2
wide_selected:
    ld a,0
    jr nz,width_ready
    inc a
width_ready:
    ld (text_wide),a
    ld a,(ula_present)
    or a
    jp z,video_native
    ld a,(hires)
    cp 3
    jp z,video_native
    cp 1
    jp z,video_native
    ld a,(ula_ecm_cap)
    or a
    jp z,video_native
    ld d,0
video_palette:
    ld a,(hires)
    or a
    jr z,video_gray
    ld a,d
    and 8
    ld e,0
    jr nz,video_color
    dec e
    jr video_color
video_gray:
    ld a,(ramp)
    cp 3
    jr z,custom_palette
    ld a,(ramp)
    or a
    jr z,neutral_palette
    ld a,d
    and 7
    add a,a
    add a,a
    ld e,a
    ld a,(ramp)
    cp 2
    jr z,video_color ; red: RRR in bits 4..2
    ld a,e
    add a,a
    add a,a
    add a,a
    ld e,a ; green: GGG in bits 7..5
    jr video_color
custom_palette:
    ld a,(tint)
    ld c,a
    ld a,d
    and 7
    ld b,a
    ld e,0
    bit 2,c
    jr z,tint_red
    rrca
    rrca
    rrca
    ld e,a
tint_red:
    ld a,b
    bit 1,c
    jr z,tint_blue
    add a,a
    add a,a
    or e
    ld e,a
tint_blue:
    bit 0,c
    jr z,video_color
    ld a,b
    ld c,a
    ld b,0
    ld hl,blue_values
    add hl,bc
    ld a,(hl)
    or e
    ld e,a
    jr video_color
neutral_palette:
    ld a,d
    and 3
    ld hl,gray_values
    ld c,a
    ld b,0
    add hl,bc
    ld e,(hl)
video_color:
    ld a,d
    call write_reg
    inc d
    ld a,d
    cp 64
    jr nz,video_palette
    ld a,55
    ld e,0ffh
    call write_reg
    ld e,1
    ld a,64
    call write_reg
    ld a,(text_wide)
    or a
    ld a,03eh
    jr nz,video_port
    ld a,0c7h
    jr video_attributes
video_native:
    ld a,(ula_present)
    or a
    jr z,native_disabled
    ld e,0
    ld a,64
    call write_reg
native_disabled:
    ld a,(text_wide)
    or a
    ld a,03eh
    jr nz,video_port
    ld a,7
video_attributes:
    ld hl,06000h
    ld de,06001h
    ld bc,6143
    ld (hl),a
    ldir
    ld a,2
video_port:
    out (0ffh),a
    call gray_render
    jp c,gray_exit
    call all_released
    jp gray_controls
gray_release:
    ld bc,0fbfeh
    in a,(c)
    bit 0,a
    jr z,gray_release
gray_exit:
    xor a
    out (0f4h),a
    out (0ffh),a
    ld a,(ula_present)
    or a
    jr z,restore_workspace
    ld e,0
    ld a,64
    call write_reg
    ld d,0
    ld hl,old_palette
restore_palette:
    ld e,(hl)
    ld a,d
    call write_reg
    inc hl
    inc d
    ld a,d
    cp 64
    jr nz,restore_palette
    ld a,(mode_saved)
    or a
    jr z,mode_restored
    ld a,(old_mode)
    ld e,a
    ld a,65
    call write_reg
mode_restored:
    ld a,(old_enable)
    ld e,a
    ld a,64
    call write_reg
restore_workspace:
    ld a,004h
    out (0f4h),a
    ld hl,04000h
    ld de,06000h
    ld bc,6144
    ldir
    xor a
    out (0f4h),a
    ld a,(options)
    ld (quality),a
    and 040h
    jr nz,gray_style_kept
    ld hl,(view_mode_ptr)
    ld a,(hl)
    cp 9
    jr nz,gray_style_kept
    ld (hl),2
gray_style_kept:
    call 0ab75h
    db 0,2,"                                ",0
    call m9_restore
    ld a,(selector_saved)
    or a
    jr z,selector_restored
    ld bc,0bf3bh
    ld a,(old_selector)
    out (c),a
selector_restored:
    ld sp,(return_sp)
    ret
gray_cancel:
    ; Unsupported register readback: no display or memory writes occurred.
    ld bc,0bf3bh
    ld a,(old_selector)
    out (c),a
    ld sp,(return_sp)
    ret
gray_render:
    ; Format the footer off-screen; publish only finished rows.
    call footer_restore
    ; Formatter also clears the busy marker at (0,0), so draw help afterwards.
    ld a,0c9h
    ld (08418h),a
    ld a,0c3h
    ld (0a9b4h),a
    ld hl,footer_address
    ld (0a9b5h),hl
format_footer_begin:
    call 08385h
format_footer_end:
    ld a,0cdh
    ld (0a9b4h),a
    ld hl,0ae35h
    ld (0a9b5h),hl
    ld a,0cdh
    ld (08418h),a
    call publish_footer
    ld a,(chrome_dirty)
    or a
    jp z,hints_done
    ld (m9_chrome_dirty),a
    xor a
    ld (chrome_dirty),a
    call gray_text
    db 0,0,"M:MAG R:RED N:NEAR F:FAR        ",0
    call gray_text
    db 0,1,"5-8:TURN W:WIRE S:SHADE Q:BACK  ",0
    call gray_text
    db 0,2,"A:AA0 B:GOU0 C:RAMP V:VID I:TINT",0
    ld a,(options)
    and 080h
    ld a,'0'
    jr z,aa_caption
    ld a,'1'
aa_caption:
    ld bc,00204h
    call gray_glyph
    ld a,(options)
    and 040h
    ld a,'0'
    jr z,smooth_caption
    ld a,'1'
smooth_caption:
    ld bc,0020bh
    call gray_glyph
    ld a,(text_wide)
    or a
    jr nz,wide_caption
    ld a,(hires)
    cp 3
    jr z,plain_caption
    call gray_text
    db 24,0,"ECM ULA+",0
    jp hints_done
plain_caption:
    call gray_text
    db 24,0,"ECM STD ",0
    jp hints_done
wide_caption:
    ld a,(hires)
    cp 2
    jr z,m9_caption
    call gray_text
    db 51,0,"HIRES 512X192",0
    jr video_caption_done
m9_caption:
    call gray_text
    db 51,0,"MODE9 512X192",0
video_caption_done:
    call gray_text
    db 38,1,"SHIFT:FINE Y:HIDDEN",0
    call gray_text
    db 38,2,"B:FLAT/GOURAUD",0
    call gray_text
    db 32,23," 512X192 | 64COL TEXT | Q:BACK",0
hints_done:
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
    ld a,(ramp)
    or a
    ld a,(0e8c8h)
    jr z,parameter_light
    or 080h
parameter_light:
    ld (parameters+15),a
    xor a
    ld (parameters+17),a
    ld a,(hires)
    cp 3
    jr nz,select_surface
    call plain_ink
    inc a
    ld (parameters+17),a
select_surface:
    ld a,(style)
    cp 2
    jr c,parameter_style
    ld a,5
parameter_style:
    ld b,a
    ld a,(hires)
    cp 3
    jr z,parameter_plain
    or a
    ld a,b
    jr z,parameter_ecm
    cp 2
    jr c,parameter_hires_wire
    ld a,6
    jr parameter_quality
parameter_hires_wire:
    or 010h
    jr parameter_quality
parameter_plain:
    ld a,(style)
    cp 2
    jr c,parameter_quality
    ld a,2
    jr parameter_quality
parameter_ecm:
    or 020h
parameter_quality:
    ld hl,options
    or (hl)
    ld (parameters+16),a
    ld a,030h
    out (0f4h),a
    ld a,1
    ld (0b181h),a
    ld hl,3900
    ld (0b182h),hl
    ld a,18
    ld (0b184h),a
    ld hl,parameters
    ld de,0b185h
    ld bc,18
    ldir
    ld hl,64
    ld (0b114h),hl
    ld a,12
    call command
    jp c,render_return
    ld a,13
    call command
    jp c,render_return
    ld a,(0b105h)
    ld b,a
    ld a,(generation)
    cp b
    jr nz,render_error
    ld a,(hires)
    cp 2
    jp z,m9_render
    call refresh_stream
    jp c,render_return
    ld hl,compiled_sp
    ld (0b116h),hl
    xor a
    ld (0b118h),a
    ld a,24
    ld (0b119h),a
    ld a,184
    ld (0b11ah),a
    ld a,11
    call command
    jp c,render_return
    ld a,2
    ld (0b181h),a
    ld a,12
    call command
    jp c,render_return
    ld a,3
    call command
    jp c,render_return
    ld (compiled_sp),sp
    ld a,033h
    out (0f4h),a
    jp 0
compiled_sp: dw 0
compiled_return:
    or a
    jr render_return
render_error:
    scf
render_return:
    push af
    xor a
    out (0f4h),a
    pop af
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
read_reg:
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    in a,(c)
    ret
write_reg:
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    out (c),e
    ret
gray_text:
    pop hl
    ld a,(text_wide)
    or a
    jr nz,text64
    call 0ab7ah
    jp (hl)
text64:
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
text_next:
    ld a,(hl)
    or a
    jr nz,text_char
    ld a,c
    or a
    jr z,text_end
    ld a,32
    jr text_draw
text_char:
    inc hl
text_draw:
    push hl
    call glyph64
    pop hl
    inc c
    ld a,c
    cp 64
    jr nz,text_next
    ld c,0
    inc b
    jr text_next
text_end:
    inc hl
    jp (hl)
gray_glyph:
    push af
    ld a,(text_wide)
    or a
    jr nz,glyph_high
    pop af
    call 0a8e5h
    jp 0a9b4h
glyph_high:
    pop af
glyph64:
    call 0a8e5h
    push bc
    ld a,c
    and 1
    push af
    srl c
    call 0ae35h
    pop af
    or a
    jr z,glyph_plane
    set 5,d
glyph_plane:
    ld b,8
glyph_row:
    ld a,(hl)
    inc hl
    ld (de),a
    inc d
    djnz glyph_row
    pop bc
    ret
; The original numeric formatter writes into a compact 256-byte stage.
; Its glyph writer is temporarily redirected; no visible intermediate digits.
footer_address:
    push bc
    ld e,c
    ld d,0
    push hl
    ld hl,footer_stage
    add hl,de
    ex de,hl
    pop hl
    ld b,8
footer_glyph_row:
    ld a,(hl)
    inc hl
    ld (de),a
    ld a,e
    add a,32
    ld e,a
    jr nc,footer_glyph_next
    inc d
footer_glyph_next:
    djnz footer_glyph_row
    pop bc
    ret
publish_footer:
    ld hl,footer_stage
    ld de,050e0h
    ld a,8
publish_row:
    push af
    push de
    ld a,(text_wide)
    or a
    jr nz,publish64
    ld bc,32
    ldir
    jr publish_next
publish64:
    ld b,16
publish_pair:
    ld a,(hl)
    inc hl
    ld (de),a
    set 5,d
    ld a,(hl)
    inc hl
    ld (de),a
    res 5,d
    inc e
    djnz publish_pair
publish_next:
    pop de
    inc d
    pop af
    dec a
    jr nz,publish_row
    ret
angular_step:
    ld a,c
    bit 7,b
    jr z,angular_magnitude
    neg
angular_magnitude:
    cp 20
    ld a,3
    jr nz,angular_selected
    ld a,12
angular_selected:
    bit 7,b
    jr z,angular_store
    neg
angular_store:
    ld c,a
    ret
; The original formatter changes only its numeric fields. Keep an unexpanded
; footer template in unused polygon scratch instead of redrawing 32 glyphs.
footer_restore:
    ld a,(footer_ready)
    or a
    jr nz,footer_load
    call 0ab75h
    db 0,23," MAG=000.00 ROT 000,000 Z=+00000",0
    ld a,1
    ld (footer_ready),a
    ld hl,050e0h
    ld de,footer_template
    ld a,8
footer_save:
    ld bc,32
    ldir
    ld bc,224
    add hl,bc
    dec a
    jr nz,footer_save
    jr footer_load
footer_load:
    ld hl,footer_template
    ld de,footer_stage
    ld bc,256
    ldir
    ret
; These controls never call the scanner inside the live DF2 area.
extra_keys:
    ld bc,0fdfeh
    in a,(c)
    bit 0,a
    ld e,080h
    jp z,extra_option
    bit 1,a ; S: shaded surface
    ld e,2
    jp z,extra_style
    ld bc,0fefeh
    in a,(c)
    bit 4,a ; V: cycle detected video modes
    jp z,cycle_video
    ld bc,07ffeh
    in a,(c)
    bit 4,a ; B: Gouraud interpolation
    ld e,040h
    jp z,extra_option
    ld bc,0fbfeh
    in a,(c)
    bit 1,a ; W: wireframe
    ld e,0
    jp z,extra_style
    ld bc,0dffeh
    in a,(c)
    bit 4,a ; Y: hidden lines
    ld e,1
    jp z,extra_style
    bit 2,a ; I: choose any original Spectrum tint, with separate presses
    ret nz
    pop hl
    call all_released
    call gray_text
    db 0,2,"TINT:0-7 BLACK TO WHITE Q:CANCEL ",0
    ld a,(hires)
    cp 2
    jr nz,extra_digit_start
    ld a,1
    ld (m9_chrome_dirty),a
    call gray_render
    jp c,gray_exit
extra_digit_start:
    ld hl,digit_keys
    ld d,0
extra_digit:
    ld b,(hl)
    inc hl
    ld c,0feh
    in a,(c)
    and (hl)
    jr z,extra_tint
    inc hl
    inc d
    ld a,d
    cp 8
    jr c,extra_digit
    ld bc,0fbfeh
    in a,(c)
    bit 0,a
    jr nz,extra_digit_start
    call all_released
    ld a,1
    ld (chrome_dirty),a
    ld (m9_chrome_dirty),a
    call gray_render
    jp c,gray_exit
    jp gray_controls
extra_tint:
    ld a,d
    ld (tint),a
    ld a,3
    ld (ramp),a
    ld a,(hires)
    cp 2
    jp z,video_cycle_set
    cp 3
    jp z,video_cycle_set
    jp select_default_ecm
    ld e,2
    jp set_video
extra_option:
    ld a,(options)
    xor e
    ld (options),a
    jr extra_redraw
extra_style:
    ld a,e
    ld (style),a
extra_redraw:
    pop hl
    ld a,1
    ld (chrome_dirty),a
    ld (m9_chrome_dirty),a
    call gray_render
    jp c,gray_exit
    call all_released
    jp gray_controls
digit_keys: db 0efh,1,0f7h,1,0f7h,2,0f7h,4,0f7h,8,0f7h,16,0efh,16,0efh,8
include "host/vu3d_mode9.inc"
style: db 2
chrome_dirty: db 1
footer_ready: db 0
options: db 0
tint: db 7
hires: db 0 ; 0=ECM ULA+, 1=native highres, 2=Mode9, 3=standard ECM
text_wide: db 0
ula_present: db 0
ula_ecm_cap: db 0
selector_saved: db 0
mode_saved: db 0
ramp: db 0
return_sp: dw 0
step: dw 20
request: db 0
generation: db 0
gray_capable: db 0
old_selector: db 0
old_enable: db 0
old_mode: db 0
old_palette EQU 0dd00h
footer_stage EQU 0db00h
footer_template EQU 0dc00h
force_refresh: db 1
gray_values: db 0,049h,0b6h,0ffh
blue_values: db 0,0,1,1,2,2,3,3
parameters: defs 18,0
end
