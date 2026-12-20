; Reuse the already executed bootstrap-line area below the 6900 decoder.
; Keep the still-live BASIC continuation at 6A40 and above intact.
org 06800h
quality: db 0
quality_keys:
    ld bc,0fdfeh
    in a,(c)
    bit 0,a ; A: antialiasing
    ret nz
    ld a,(quality)
    xor 080h
    ld (quality),a
quality_release:
    ld bc,0fdfeh
    in a,(c)
    bit 0,a
    jr z,quality_release
    ld a,(quality)
    and 080h
    jr z,quality_off
    call 0ab75h
    db 0,2,"AA ON  ",0
    jr quality_drawn
quality_off:
    call 0ab75h
    db 0,2,"AA OFF ",0
quality_drawn:
    pop hl ; return directly to the view redraw
    jp 08385h
style_hint:
    ld hl,quality
    res 6,(hl)
    cp 9
    jr nz,flat_hint
    set 6,(hl)
    call 0ab75h
    db 0,2,"GOURAUD",0
    ret
flat_hint:
    call 0ab75h
    db 0,2,"       ",0
    ret
print_handler:
    push bc
print_release:
    ld bc,0dffeh
    in a,(c)
    bit 0,a
    jr z,print_release
    pop bc
    in a,(0fbh)
    bit 6,a ; TS2040/ZX printer presence: high means absent
    jp z,080d3h ; preserve the original printer/BASIC gateway when connected
    call 0ab75h
    db 0,2,"NO TS2040 PRINTER - VIEW KEPT     ",0
    pop hl
    jp 07b24h ; resume the Picture coroutine without leaving for BASIC
rotation_fix:
    ; Original 837B has already added the camera step. Replace only its
    ; angular increment, leaving magnification and near/far unchanged.
    or a
    sbc hl,bc
    call rotation_step
    add hl,bc
    jp 0ade9h
rotation_step:
    ld a,c
    bit 7,b
    jr z,rotation_magnitude
    neg
rotation_magnitude:
    cp 4
    ld a,3
    jr nz,rotation_selected
    ld a,12
rotation_selected:
    bit 7,b
    jr z,rotation_store
    neg
rotation_store:
    ld c,a
    ret
view_mode_ptr: dw 0 ; builder links the main bridge's current mode cell
camera_release:
    ld bc,07ffeh
    in a,(c)
    and 00ch
    cp 00ch
    jr nz,camera_release
    ld bc,0fbfeh
    in a,(c)
    bit 3,a
    jr z,camera_release
    ld bc,0fdfeh
    in a,(c)
    bit 3,a
    jr z,camera_release
    ret
end
