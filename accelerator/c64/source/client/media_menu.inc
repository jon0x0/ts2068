; Paused device-8 disk menu. Native HOME buffers F000..F3BF; no guest ROM.
media_menu:
    ld a,1
    ld (media_active),a
    ld a,(view_backend)
    ld (media_backend),a
    xor a
    ld (view_backend),a
    call view_apply
    call audio_mute
    call media_clear
    ld hl,media_title
    ld de,0000h
    call media_text
    ld hl,media_scanning
    ld de,0200h
    call media_text
    xor a
    ld (media_error),a
media_page:
    xor a
    ld (media_cursor),a
    ld (media_count),a
    ld (media_seen),a
media_next_file:
    ld a,22
    call publish_packet
    ld a,(08040h)
    or a
    jp z,media_draw
    ld a,(media_seen)
    or a
    jr nz,media_check_wrap
    ld hl,08040h
    ld de,0f300h
    ld bc,96
    ldir
    ld a,1
    ld (media_seen),a
    jr media_check_disk
media_check_wrap:
    ld hl,08040h
    ld de,0f300h
    call media_compare
    jp z,media_draw
media_check_disk:
    ld hl,08040h
media_find_end:
    ld a,(hl)
    inc hl
    or a
    jr nz,media_find_end
    dec hl
    dec hl
    ld de,01416h
    ld b,'D'
    ld a,(media_kind)
    or a
    jr z,media_extension
    ld de,05452h
    ld b,'C'
    ld a,(hl)
    and 223
    cp 'N'
    jr nz,media_extension
    ld de,04e49h
    ld b,'B'
media_extension:
    ld a,(hl)
    and 223
    cp d
    jp nz,media_next_file
    dec hl
    ld a,(hl)
    and 223
    cp e
    jp nz,media_next_file
    dec hl
    ld a,(hl)
    and 223
    cp b
    jp nz,media_next_file
    dec hl
    ld a,(hl)
    cp '.'
    jp nz,media_next_file
    ld a,(media_count)
    call media_slot
    ex de,hl
    ld hl,08040h
    ld bc,96
    ldir
    ld a,(media_count)
    inc a
    ld (media_count),a
    cp 8
    jp nz,media_next_file
media_draw:
    call media_clear
    jr media_draw_text
; Same standard 256x192 menu setup as QLEmu; no ECM/PicoVideo dependency.
media_loading:
    xor a
    ld (view_backend),a
    call view_apply
    call media_clear
    ld hl,media_loading_title
    ld de,0000h
    call media_text
    ld hl,media_disks
    ld a,(media_kind)
    or a
    jr z,media_draw_kind
    ld hl,media_cartridges
media_draw_kind:
    ld de,0100h
    call media_text
    ld hl,media_loading_wait
    ld de,0200h
    jp media_text
media_clear:
    xor a
    out (0feh),a
    ld hl,04000h
    ld de,04001h
    ld bc,6143
    ld (hl),0
    ldir
    ld hl,05800h
    ld de,05801h
    ld bc,767
    ld (hl),71
    ldir
    ret
media_draw_text:
    ld hl,media_title
    ld de,0000h
    call media_text
    ld hl,media_directory
    ld a,(media_disk)
    or a
    jr z,media_draw_mode
    ld hl,media_image
media_draw_mode:
    ld de,0200h
    call media_text
    ld a,(media_disk)
    or a
    jr z,media_draw_entries
    ld hl,0f360h
    ld de,0300h
    call media_text
media_draw_entries:
    ld a,(media_cart)
    or a
    jr z,media_draw_list
    ld hl,0f3c0h
    ld de,0400h
    call media_text
media_draw_list:
    xor a
    ld (media_line),a
media_entry:
    ld a,(media_line)
    ld b,a
    ld a,(media_count)
    cp b
    jr z,media_footer
    ld a,b
    add a,'1'
    ld (media_number),a
    ld a,b
    add a,5
    ld d,a
    ld e,0
    ld hl,media_number
    call media_text
    ld a,(media_line)
    call media_slot
    ld a,(media_line)
    add a,5
    ld d,a
    ld e,3
    call media_text
    ld a,(media_line)
    inc a
    ld (media_line),a
    jr media_entry
media_footer:
    ld a,(media_count)
    or a
    jr nz,media_draw_help
    ld hl,media_empty
    ld a,(media_kind)
    or a
    jr z,media_empty_text
    ld hl,media_empty_crt
media_empty_text:
    ld de,0500h
    call media_text
media_draw_help:
    ld hl,media_help1
    ld de,0f00h
    call media_text
    ld hl,media_help2
    ld de,1000h
    call media_text
    ld hl,media_help3
    ld de,1100h
    call media_text
    ld hl,media_help4
    ld de,1200h
    call media_text
    ld hl,media_help5
    ld de,1300h
    call media_text
    ld a,(media_error)
    or a
    jr z,media_draw_done
    ld hl,media_failed
    ld a,(media_kind)
    or a
    jr z,media_error_text
    ld hl,media_failed_crt
media_error_text:
    ld de,1400h
    call media_text
media_draw_done:
    call media_highlight
    call media_release
media_wait:
    ld bc,0effeh
    in a,(c)
    bit 4,a
    jp z,media_cursor_next
    bit 3,a
    jp z,media_cursor_prev
    ld b,07fh
    in a,(c)
    bit 3,a
    jp z,media_page
    ld b,0fbh
    in a,(c)
    bit 0,a
    jp z,media_close
    in a,(c)
    bit 2,a
    jp z,media_eject
    in a,(c)
    bit 4,a
    jp z,media_toggle_kind
    ld b,0bfh
    in a,(c)
    bit 0,a
    jr nz,media_wait
    ld a,(media_cursor)
    inc a
    jp media_choose
media_cursor_next:
    ld a,(media_count)
    or a
    jr z,media_cursor_release
    ld b,a
    ld a,(media_cursor)
    inc a
    cp b
    jr c,media_cursor_set
    xor a
    jr media_cursor_set
media_cursor_prev:
    ld a,(media_count)
    or a
    jr z,media_cursor_release
    ld a,(media_cursor)
    or a
    jr nz,media_cursor_decrement
    ld a,(media_count)
media_cursor_decrement:
    dec a
media_cursor_set:
    ld (media_cursor),a
    call media_highlight
media_cursor_release:
    call media_release
    jp media_wait
; Match QL: full-width black text on bright yellow paper.
media_highlight:
    ld hl,058a0h
    ld de,058a1h
    ld bc,255
    ld (hl),71
    ldir
    ld a,(media_count)
    or a
    ret z
    ld a,(media_cursor)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,058a0h
    add hl,de
    ld d,h
    ld e,l
    inc de
    ld bc,31
    ld (hl),070h
    ldir
    ret
media_eject:
    ld a,(media_kind)
    or a
    jr nz,media_eject_cart
    ld a,24
    call publish_packet
    xor a
    ld (media_disk),a
    jp media_close
media_eject_cart:
    ld a,(media_cart)
    or a
    jp z,media_close
    ld a,28
    call publish_packet
    xor a
    ld (media_cart),a
    jp media_close
media_toggle_kind:
    ld a,(media_kind)
    xor 1
    ld (media_kind),a
    xor a
    ld (media_error),a
    ld a,26
    call publish_packet
    jp media_page
media_choose:
    dec a
    ld b,a
    ld a,(media_count)
    cp b
    jp z,media_wait
    jp c,media_wait
    ld a,b
    call media_slot
    ld (media_target),hl
    ld hl,08040h
    ld de,0f300h
    ld bc,96
    ldir
media_seek:
    ld hl,08040h
    ld de,(media_target)
    call media_compare
    jr z,media_insert
    ld a,22
    call publish_packet
    ld hl,08040h
    ld de,0f300h
    call media_compare
    jr nz,media_seek
    jr media_failure
media_insert:
    ld a,23
    call publish_packet
    ld hl,08004h
    ld a,(hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    inc hl
    or (hl)
    jr nz,media_failure
    ld hl,(media_target)
    ld de,0f360h
    ld a,(media_kind)
    or a
    jr nz,media_insert_cart
    ld a,1
    ld (media_disk),a
    jr media_insert_copy
media_insert_cart:
    ld de,0f3c0h
    ld a,1
    ld (media_cart),a
media_insert_copy:
    ld bc,96
    ldir
media_close:
    call media_release
    ld a,(media_backend)
    ld (view_backend),a
    call view_apply
    ld a,26
    call publish_packet
    ld hl,0
    ld (0e000h),hl
    xor a
    ld (media_active),a
    ret
media_failure:
    ld a,1
    ld (media_error),a
    jp media_draw
media_release:
    push bc
    push de
media_release_restart:
    ld d,24
media_release_scan:
    ld bc,0fefeh
media_release_row:
    in a,(c)
    and 31
    cp 31
    jr nz,media_release_restart
    rlc b
    jr c,media_release_row
    ; Require about 25 ms of continuously released rows to reject bounce.
    ld b,0
media_release_delay:
    djnz media_release_delay
    dec d
    jr nz,media_release_scan
    pop de
    pop bc
    ret
media_compare:
    ld a,(de)
    cp (hl)
    ret nz
    or a
    ret z
    inc hl
    inc de
    jr media_compare
media_slot:
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld d,h
    ld e,l
    add hl,hl
    add hl,de
    ld de,0f000h
    add hl,de
    ret
; HL=ASCII, D=character row, E=column. Own 5x7 font, 32-column ECM.
media_text:
    ld a,e
    cp 32
    ret nc
    ld a,(hl)
    inc hl
    or a
    ret z
    push hl
    push de
    cp 'a'
    jr c,media_upper
    cp 'z'+1
    jr nc,media_upper
    sub 32
media_upper:
    cp 32
    jr c,media_question
    cp 96
    jr c,media_glyph
media_question:
    ld a,'?'
media_glyph:
    sub 32
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    push hl
    ld a,d
    and 24
    add a,64
    ld b,a
    ld a,d
    and 7
    rrca
    rrca
    rrca
    or e
    ld c,a
    pop hl
    ld de,media_font
    add hl,de
    ld d,8
media_glyph_row:
    ld a,(hl)
    ld (bc),a
    inc hl
    inc b
    dec d
    jr nz,media_glyph_row
    pop de
    inc e
    pop hl
    jr media_text
media_active: db 0
media_backend: db 7
media_disk: db 0
media_kind: db 0
media_cart: db 0
media_count: db 0
media_cursor: db 0
media_seen: db 0
media_line: db 0
media_error: db 0
media_target: dw 0
media_number: db '1',0
media_title: db 'C64 MEDIA MENU',0
media_disks: db 'D64 DISK IMAGES',0
media_cartridges: db 'CRT / BIN CARTRIDGES',0
media_scanning: db 'READING /C64 FILES...',0
media_loading_title: db 'C64EMU2068 STARTING',0
media_loading_wait: db 'WAITING FOR PICOCART             ',0
media_loading_roms: db 'LOADING C64 ROMS                 ',0
media_boot_failed: db 'C64 STARTUP FAILED',0
media_boot_help: db 'CHECK /C64/C64CORE.DAT',0
media_rom_help: db 'AND BASIC / KERNAL / CHAR ROMS',0
media_directory: db 'DEVICE 8: /C64 FILES',0
media_image: db 'DEVICE 8: D64 DISK',0
media_empty: db 'NO D64 IMAGES IN /C64',0
media_empty_crt: db 'NO CRT / BIN IMAGES IN /C64',0
media_help1: db '6/7 MOVE HIGHLIGHT  N NEXT PAGE',0
media_help2: db 'ENTER INSERTS HIGHLIGHTED IMAGE',0
media_help3: db 'E EJECT SELECTED MEDIA TYPE',0
media_help4: db 'Q RETURN TO C64',0
media_help5: db 'T DISKS / CARTRIDGES',0
media_failed: db 'CANNOT INSERT THIS DISK',0
media_failed_crt: db 'UNSUPPORTED OR INVALID CARTRIDGE',0
include "build/media_font.inc"
