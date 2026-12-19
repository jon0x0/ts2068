; Session mode selection. Probe only reversible graphics registers, restoring
; each value before returning. Never change firmware or persistent settings.
view_initialize:
    ld a,(view_initialized)
    or a
    ret nz
view_detect:
    xor a
    ld (view_best),a
    ; ULA+ palette echo, using two values to reject an undriven/fixed bus.
    ld a,0
    ld e,015h
    call view_probe
    jr nz,view_detect_done
    ld a,0
    ld e,02ah
    call view_probe
    jr nz,view_detect_done
    ld a,1
    ld (view_best),a
    ; HDMI supports writable page and segment registers beyond ULA+.
    ld a,051h
    ld e,1
    call view_probe
    jr nz,view_detect_done
    ld a,051h
    ld e,0
    call view_probe
    jr nz,view_detect_done
    ld a,052h
    ld e,6
    call view_probe
    jr nz,view_detect_done
    ld a,2
    ld (view_best),a
view_detect_done:
    ld a,1
    ld (view_initialized),a
    ld a,(view_best)
    jp view_set
view_probe:
    push af
    push de
    call pv_read
    ld d,a
    pop hl
    pop af
    push af
    push de
    push hl
    ld e,l
    call pv_write
    pop hl
    pop de
    pop af
    push af
    push de
    push hl
    call pv_read
    pop hl
    cp l
    pop de
    pop bc
    push af
    ld a,b
    ld e,d
    call pv_write
    pop af
    ret
view_cycle:
    call view_next
    jp browser_redraw
view_next:
    ld a,(settings)
    inc a
    ld b,a
    ld a,(view_best)
    cp b
    ld a,b
    jr nc,view_cycle_set
    xor a
view_cycle_set:
    jp view_set
view_set:
    ld (settings),a
    ld b,a
    add a,a
    ld (view_hwmode),a
    xor a
    ld (view_format),a
    ld a,b
    cp 2
    ret nz
    ld a,9
    ld (view_hwmode),a
    ld a,3
    ld (view_format),a
    ret
view_title:
    ld a,(settings)
    ld hl,view_ecm_title
    or a
    ret z
    ld hl,view_ula_title
    dec a
    ret z
    ld hl,view_hdmi_title
    ret
view_ecm_title: db 'JPEG VIEWER - ECM',0
view_ula_title: db 'JPEG VIEWER - ECM ULA+',0
view_hdmi_title: db 'JPEG VIEWER - HDMI 512X192',0
view_initialized: db 0
view_best: db 0
view_format: db 3
view_hwmode: db 9
