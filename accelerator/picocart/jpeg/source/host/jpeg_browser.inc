; Native cursor browser: instant bitmap text and cached directory pages.
; Cache 36 complete names in HOME A000-BAFF. Larger directories retain the
; paged scan fallback. No BASIC character-by-character filename construction.
menu_browser:
    xor a
    ld (browser_cursor),a
    ld (browser_last_key),a
    ld (browser_viewing),a
    ld (channel_only),a
    ld hl,0
    ld (menu_skip),hl
browser_refresh:
    call browser_cache_load
    ld a,b
    or c
    jp nz,browser_fail
browser_page:
    ld a,(browser_cache_valid)
    or a
    jr z,browser_page_disk
    ld hl,(menu_skip)
    ld a,h
    or a
    jr nz,browser_page_disk
    ld a,l
    cp 36
    jr nc,browser_page_disk
    ld b,a
    ld a,(browser_total)
    sub b
    jr c,browser_empty_page
    cp 12
    jr c,browser_count_ready
    ld a,12
    jr browser_count_ready
browser_empty_page:
    xor a
browser_count_ready:
    ld (menu_count),a
    add a,b
    ld c,a
    ld a,(browser_total)
    cp c
    ld a,(browser_cache_more)
    jr z,browser_more_ready
    ld a,1
browser_more_ready:
    ld (menu_more),a
    ld a,b
    call browser_record
    ld (menu_base),hl
    jr browser_redraw
browser_page_disk:
    xor a
    ld (browser_cache_valid),a
    call menu_scan
    ld a,b
    cp 255
    jp z,browser_fail
browser_redraw:
    ld a,(menu_count)
    ld b,a
    ld a,(browser_cursor)
    cp b
    jr c,browser_cursor_ready
    xor a
    ld (browser_cursor),a
browser_cursor_ready:
    call browser_draw
browser_loop:
    call browser_event
    or a
    jr z,browser_loop
    cp 32
    jp z,browser_exit
    cp 13
    jp z,browser_view
    cp 'L'
    jp z,browser_slideshow
    cp 'R'
    jr z,browser_reload
    cp 8
    jr z,browser_previous
    cp 9
    jr z,browser_next
    cp 11
    jr z,browser_up
    cp 10
    jr z,browser_down
    jr browser_loop
browser_reload:
    call browser_release
    xor a
    ld (browser_cursor),a
    ld hl,0
    ld (menu_skip),hl
    jp browser_refresh
browser_previous:
    ld hl,(menu_skip)
    ld de,12
    or a
    sbc hl,de
    jr c,browser_loop
    jr browser_change_page
browser_next:
    ld a,(menu_more)
    or a
    jr z,browser_loop
    ld hl,(menu_skip)
    ld de,12
    add hl,de
    jr c,browser_loop
browser_change_page:
    ld (menu_skip),hl
    xor a
    ld (browser_cursor),a
    jp browser_page
browser_up:
    ld a,(browser_cursor)
    or a
    jr z,browser_loop
    call browser_unhighlight
    ld hl,browser_cursor
    dec (hl)
    call browser_highlight
    jr browser_loop
browser_down:
    ld a,(browser_cursor)
    inc a
    ld hl,menu_count
    cp (hl)
    jr nc,browser_loop
    call browser_unhighlight
    ld hl,browser_cursor
    inc (hl)
    call browser_highlight
    jr browser_loop
browser_view:
    ld a,(menu_count)
    or a
    jr z,browser_loop
    ld a,(browser_cursor)
    inc a
    ld (menu_choice),a
    call menu_select
    ld a,2
    jr browser_run
browser_slideshow:
    ld a,(menu_count)
    or a
    jp z,browser_loop
    call menu_reset
    xor a
browser_run:
    ld (control),a
    call browser_release
    ld hl,browser_loading
    ld de,01100h ; row 17, column 0
    call browser_line
    ld a,1
    ld (browser_viewing),a
    call run
    xor a
    ld (browser_viewing),a
    ld a,b
    or c
    jr z,browser_run_ok
    push bc
    ld hl,browser_error
    ld de,01100h
    call browser_line
    pop hl
    call browser_number
    call browser_release
browser_error_wait:
    call browser_read_keys
    or a
    jr z,browser_error_wait
browser_run_ok:
    call browser_release
    jp browser_redraw
browser_exit:
    call browser_release
    call release_cart
    ld bc,0
    ret
browser_fail:
    call release_cart
    ld bc,20
    ret
browser_cache_load:
    call disk_home
    call menu_reset
    xor a
    ld (dir_left),a
    ld (browser_total),a
    ld (browser_cache_more),a
    ld (browser_cache_valid),a
    ld hl,directory
    ld de,mode_r
    ld a,201
    call f_open
    jp c,menu_fail
    ld hl,0a000h
    ld (menu_dest),hl
browser_cache_loop:
    call menu_read_name
    jp c,menu_close_fail
    ld a,b
    or c
    jr z,browser_cache_close
    ld a,(browser_total)
    cp 36
    jr z,browser_cache_full
    ld hl,filename
    ld de,(menu_dest)
    ld bc,192
    ldir
    ld (menu_dest),de
    ld hl,browser_total
    inc (hl)
    jr browser_cache_loop
browser_cache_full:
    ld a,1
    ld (browser_cache_more),a
browser_cache_close:
    ld a,201
    call f_close
    jp c,menu_fail
    call release_cart
    ld a,1
    ld (browser_cache_valid),a
    ld bc,0
    ret
browser_record:
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld d,h
    ld e,l
    add hl,hl
    add hl,de
    ld de,0a000h
    add hl,de
    ret
browser_draw:
    xor a
    out (0ffh),a
    out (0feh),a
    ld e,a
    ld a,041h
    call pv_write
    ld a,040h
    call pv_write
    ld hl,04000h
    ld de,04001h
    ld bc,6143
    ld (hl),0
    ldir
    ld hl,05800h
    ld de,05801h
    ld bc,767
    ld (hl),7
    ldir
    ld hl,browser_title
    ld de,0
    call browser_line
    ld hl,browser_subtitle
    ld de,0100h
    call browser_line
    ld hl,browser_page_text
    ld de,0200h
    call browser_line
    ld hl,(menu_skip)
    ld de,12
    ld bc,1
browser_page_number:
    or a
    sbc hl,de
    jr c,browser_page_number_done
    inc bc
    jr browser_page_number
browser_page_number_done:
    ld h,b
    ld l,c
    call browser_number
    ld a,(menu_more)
    or a
    jr z,browser_draw_names
    ld hl,browser_more_text
    call browser_text
browser_draw_names:
    ld hl,(menu_base)
    ld (browser_name),hl
    xor a
    ld (browser_row),a
browser_name_loop:
    ld a,(browser_row)
    ld hl,menu_count
    cp (hl)
    jr nc,browser_draw_footer
    add a,4
    ld (browser_y),a
    ld a,2
    ld (browser_x),a
    ld hl,(browser_name)
    ld b,29
browser_name_chars:
    ld a,(hl)
    or a
    jr z,browser_name_done
    inc hl
    push hl
    push bc
    call browser_char
    pop bc
    pop hl
    djnz browser_name_chars
browser_name_done:
    ld hl,(browser_name)
    ld de,192
    add hl,de
    ld (browser_name),hl
    ld hl,browser_row
    inc (hl)
    jr browser_name_loop
browser_draw_footer:
    ld hl,browser_keys1
    ld de,01200h
    call browser_line
    ld hl,browser_keys2
    ld de,01300h
    call browser_line
    ld hl,browser_keys3
    ld de,01400h
    call browser_line
    ld hl,browser_keys4
    ld de,01500h
    call browser_line
    ld hl,browser_time_text
    ld de,01600h
    call browser_line
    ld hl,prepare_time
    call browser_copy_time
    call browser_time
    ld a,(bulk_backend)
    or a
    ld hl,browser_channel_text
    jr z,browser_backend_text
    ld hl,browser_fast_text
browser_backend_text:
    call browser_text
    ld hl,browser_cpu_text
    ld de,01700h
    call browser_line
    ld hl,convert_time
    call browser_copy_time
    call browser_div1000 ; microseconds -> milliseconds
    ld h,b
    ld l,c
    ld (browser_work),hl
    ld hl,0
    ld (browser_work+2),hl
    call browser_time
    call browser_highlight
    ret
browser_copy_time:
    ld de,browser_work
    ld bc,4
    ldir
    ret
browser_time:
    call browser_div1000
    ld h,b
    ld l,c
    call browser_number
    ld a,'.'
    call browser_char
    ld hl,(browser_work)
    ld de,100
    ld b,'0'-1
browser_tenths:
    inc b
    or a
    sbc hl,de
    jr nc,browser_tenths
    ld a,b
    call browser_char
    ld a,'S'
    jp browser_char
browser_div1000:
    ld bc,0
browser_div_loop:
    ld hl,(browser_work)
    ld de,1000
    or a
    sbc hl,de
    jr nc,browser_div_store
    ld de,(browser_work+2)
    ld a,d
    or e
    ret z
    dec de
    ld (browser_work+2),de
browser_div_store:
    ld (browser_work),hl
    inc bc
    jr browser_div_loop
browser_unhighlight:
    ld e,7
    ld a,' '
    jr browser_mark
browser_highlight:
    ld a,(menu_count)
    or a
    ret z
    ld e,038h
    ld a,'>'
browser_mark:
    push af
    push de
    ld a,(browser_cursor)
    add a,4
    ld (browser_y),a
    xor a
    ld (browser_x),a
    pop de
    ld a,(browser_y)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld bc,05800h
    add hl,bc
    ld b,32
browser_attr:
    ld (hl),e
    inc hl
    djnz browser_attr
    pop af
    jp browser_char
; DE = row:column, HL = zero-terminated ASCII string.
browser_line:
    ld a,d
    ld (browser_y),a
    ld a,e
    ld (browser_x),a
browser_text:
    ld a,(hl)
    or a
    ret z
    inc hl
    push hl
    call browser_char
    pop hl
    jr browser_text
browser_char:
    cp 32
    jr c,browser_char_unknown
    cp 127
    jr c,browser_char_ok
browser_char_unknown:
    ld a,'?'
browser_char_ok:
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,(23606) ; CHARS points 256 bytes before glyph 32.
    add hl,de
    ld a,(browser_y)
    and 24
    add a,040h
    ld d,a
    ld a,(browser_y)
    and 7
    rrca
    rrca
    rrca
    ld e,a
    ld a,(browser_x)
    cp 32
    ret nc
    or e
    ld e,a
    ld b,8
browser_glyph:
    ld a,(hl)
    ld (de),a
    inc hl
    inc d
    djnz browser_glyph
    ld hl,browser_x
    inc (hl)
    ret
browser_number:
    xor a
    ld (browser_digits),a
    ld de,10000
    call browser_digit
    ld de,1000
    call browser_digit
    ld de,100
    call browser_digit
    ld de,10
    call browser_digit
    ld de,1
browser_digit:
    ld b,'0'-1
browser_digit_loop:
    inc b
    or a
    sbc hl,de
    jr nc,browser_digit_loop
    add hl,de
    ld a,b
    cp '0'
    jr nz,browser_digit_print
    ld a,(browser_digits)
    or a
    jr nz,browser_digit_zero
    ld a,e
    cp 1
    ret nz
browser_digit_zero:
    ld a,'0'
browser_digit_print:
    push hl
    push de
    push af
    ld a,1
    ld (browser_digits),a
    pop af
    call browser_char
    pop de
    pop hl
    ret
browser_release:
    call browser_read_keys
    or a
    jr nz,browser_release
    ld (browser_last_key),a
    ret
; Cursor keys are CAPS SHIFT + 5/6/7/8; bare 5/6/7/8 and Q/A also work.
browser_read_keys:
    ld bc,07ffeh
    in a,(c)
    bit 4,a
    ld a,'B'
    ret z
    ld bc,07ffeh
    in a,(c)
    bit 2,a
    ld a,'M'
    ret z
    ld bc,07ffeh
    in a,(c)
    bit 0,a
    ld a,32
    ret z
    ld bc,0bffeh
    in a,(c)
    bit 0,a
    ld d,a
    ld a,13
    ret z
    ld a,d
    bit 1,a
    ld a,'L'
    ret z
    ld bc,0fbfeh
    in a,(c)
    bit 3,a
    ld d,a
    ld a,'R'
    ret z
    ld a,d
    bit 0,a
    ld a,11
    ret z
    ld bc,0fdfeh
    in a,(c)
    bit 0,a
    ld a,10
    ret z
    ld bc,0f7feh
    in a,(c)
    bit 4,a
    ld a,8
    ret z
    ld bc,0effeh
    in a,(c)
    ld d,a
    bit 2,a
    ld a,9
    ret z
    ld a,d
    bit 3,a
    ld a,11
    ret z
    ld a,d
    bit 4,a
    ld a,10
    ret z
    xor a
    ret
browser_event:
    call browser_read_keys
    ld b,a
    ld a,(browser_candidate)
    cp b
    jr z,browser_candidate_same
    ld a,b
    ld (browser_candidate),a
    ld hl,(23672)
    ld (browser_candidate_time),hl
    jr browser_event_zero
browser_candidate_same:
    ld hl,(23672)
    ld de,(browser_candidate_time)
    or a
    sbc hl,de
    ld de,2
    or a
    sbc hl,de
    jr c,browser_event_zero
    ld a,b
    or a
    jr z,browser_event_none
    ld b,a
    ld a,(browser_last_key)
    cp b
    jr nz,browser_event_new
    ld a,b
    cp 8
    jr c,browser_event_zero
    cp 12
    jr nc,browser_event_zero
    ld hl,(23672)
    ld de,(browser_key_time)
    or a
    sbc hl,de
    ld a,(browser_repeat)
    ld e,a
    ld d,0
    or a
    sbc hl,de
    jr c,browser_event_zero
    ld a,5
    ld (browser_repeat),a
    jr browser_event_stamp
browser_event_new:
    ld a,b
    ld (browser_last_key),a
    ld a,18
    ld (browser_repeat),a
browser_event_stamp:
    ld hl,(23672)
    ld (browser_key_time),hl
    ld a,b
    ret
browser_event_none:
    ld (browser_last_key),a
browser_event_zero:
    xor a
    ret
browser_title: db 'JPEG IMAGE VIEWER - '
if IMAGE_HDMI
    db 'HDMI',0
else
if IMAGE_ULA
    db 'ECM ULA+',0
else
    db 'ECM',0
endif
endif
browser_subtitle: db 'CURRENT DIRECTORY: JPEG IMAGES',0
browser_page_text: db 'PAGE ',0
browser_more_text: db '    MORE >',0
browser_keys1: db 'UP/DOWN: SELECT IMAGE',0
browser_keys2: db 'LEFT/RIGHT: CHANGE PAGE',0
browser_keys3: db 'ENTER: VIEW    L: LOOP ALL',0
browser_keys4: db 'SPACE: EXIT   R: REFRESH',0
browser_time_text: db 'LAST READ+CONVERT: ',0
browser_cpu_text: db 'CONVERT CPU: ',0
browser_fast_text: db ' FAST',0
browser_channel_text: db ' CHANNEL',0
browser_loading: db 'LOADING IMAGE...                ',0
browser_error: db 'IMAGE ERROR ',0
browser_cursor: db 0
browser_total: db 0
browser_cache_valid: db 0
browser_cache_more: db 0
browser_last_key: db 0
browser_repeat: db 18
browser_key_time: dw 0
browser_viewing: db 0
browser_x: db 0
browser_y: db 0
browser_row: db 0
browser_name: dw 0
browser_work: defs 4
browser_digits: db 0

browser_candidate: db 0
browser_candidate_time: dw 0
