; Local media browser: guest remains paused while this routine owns the UI.
media_hotkey:
    ld bc,0fdfeh
    in a,(c)
    bit 2,a
    ld a,0
    ret nz
    call media_browser
    ld a,1
    ret
media_rpc:
    ld (0b181h),a
    ld a,12
    call command
    ld a,3
    jp command
media_release_keys:
    ld bc,0fefeh
media_release_row:
    in a,(c)
    and 31
    cp 31
    jr nz,media_release_keys
    rlc b
    jr c,media_release_row
    ret
media_browser:
    call audio_mute
    ld e,0
    ld a,040h
    call pv_write
    xor a
    out (0ffh),a
    out (0feh),a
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
    call media_release_keys
    call media_set_folder
media_refresh:
    ; Clear the old selection before listing: errors must not leave a stale file.
    ld hl,media_empty
    ld b,10
    call print_row
    ld a,7
    call media_selection_colour
    ld hl,media_selected
    ld b,9
    call print_row
    ld hl,media_title
    ld b,1
    call print_row
    ld hl,media_folder_text
    ld b,3
    call print_row
    ld hl,media_keys1
    ld b,18
    call print_row
    ld hl,media_keys2
    ld b,19
    call print_row
    ld a,(media_drive)
    or a
    ld hl,media_drive1
    jr z,media_drive_label
    ld hl,media_drive2
media_drive_label:
    ld b,5
    call print_row
    ld a,25
    call media_rpc
    ld hl,08050h
    ld b,6
    call print_row
    ld c,0
    ld a,'1'
    call put_char
    ld hl,080b0h
    ld b,7
    call print_row
    ld c,0
    ld a,'2'
    call put_char
    ld hl,(media_cursor)
    ld (0b182h),hl
    ld a,22
    call media_rpc
    xor a
    ld (media_valid),a
    ld a,(08040h)
    or a
    jr nz,media_scan_error
    inc a
    ld (media_valid),a
    ld hl,(08044h)
    ld (media_next),hl
    ld a,(08048h)
    ld (media_isdir),a
    ld hl,08050h
    ld b,10
    call print_row
    ld a,070h
    call media_selection_colour
    ld hl,media_ok
    jr media_note
media_scan_error:
    cp 3
    ld hl,media_end
    jr z,media_note
    cp 0fah
    ld hl,media_busy
    jr z,media_note
    ld hl,media_error
media_note:
    ld b,12
    call print_row
media_wait:
    call media_get_key
    or a
    jr z,media_wait
    push af
    call media_release_keys
    pop af
    cp 1
    jp z,media_close
    cp 2
    jr z,media_prev
    cp 3
    jr z,media_forward
    cp 4
    jr z,media_pick
    cp 5
    jr z,media_drive_one
    cp 6
    jr z,media_drive_two
    cp 7
    jr z,media_eject
    cp 8
    jp z,media_parent
    jr media_wait
media_prev:
    ld hl,(media_cursor)
    ld a,h
    or l
    jr z,media_zero
    dec hl
    ld (media_cursor),hl
    jp media_refresh
media_forward:
    ld a,(media_valid)
    or a
    jr z,media_wait
    ld hl,(media_next)
    ld (media_cursor),hl
    jp media_refresh
media_zero:
    ld hl,0
    ld (media_cursor),hl
    jp media_refresh
media_drive_one:
    xor a
    jr media_set_drive
media_drive_two:
    ld a,1
media_set_drive:
    ld (media_drive),a
    jp media_refresh
media_eject:
    ld a,(media_drive)
    ld (0b182h),a
    ld a,24
    call media_rpc
    jp media_action_result
media_pick:
    ld a,(media_valid)
    or a
    jr z,media_wait
    ld a,(media_isdir)
    bit 3,a
    jp nz,media_enter_folder
    ld a,(media_drive)
    ld (0b182h),a
    ld a,23
    call media_rpc
media_action_result:
    ld a,(08040h)
    or a
    ld hl,media_mounted
    jr z,media_action_note
    cp 0ffh
    ld hl,media_unsupported
    jr z,media_action_note
    cp 0feh
    jr z,media_action_note
    ld hl,media_error
media_action_note:
    ld b,14
    call print_row
    jp media_refresh
media_enter_folder:
    ld hl,media_folder_text
    ld b,0
media_find_end:
    ld a,(hl)
    or a
    jr z,media_append
    inc hl
    inc b
    jr media_find_end
media_append:
    ld (hl),'/'
    inc hl
    inc b
    ld de,08050h
media_append_loop:
    ld a,(de)
    ld (hl),a
    or a
    jr z,media_folder_changed
    inc de
    inc hl
    inc b
    ld a,b
    cp 59
    jr c,media_append_loop
    ld hl,media_folder_text
    ld (hl),'/'
    inc hl
    ld (hl),'Q'
    inc hl
    ld (hl),'L'
    inc hl
    ld (hl),0
media_folder_changed:
    call media_set_folder
    jp media_zero
media_parent:
    ld hl,media_folder_text+3
    ld de,media_folder_text+3
media_parent_find:
    ld a,(hl)
    or a
    jr z,media_parent_cut
    cp '/'
    jr nz,media_parent_next
    ld d,h
    ld e,l
media_parent_next:
    inc hl
    jr media_parent_find
media_parent_cut:
    xor a
    ld (de),a
    jr media_folder_changed
media_set_folder:
    ld hl,media_folder_text
    ld de,0b182h
    ld bc,60
    ldir
    ld a,27
    jp media_rpc
media_close:
    ; Release a browsing-only lease; mounted drives retain their lease.
    ld a,25
    call media_rpc
    ld a,(08048h)
    ld hl,08049h
    or (hl)
    jr nz,media_resume
    ld a,2
    ld (0b182h),a
    ld a,24
    call media_rpc
media_resume:
    ld a,1
    ld (view_dirty),a
    call view_apply
    call media_release_keys
    ld hl,0b182h
    ld de,0b183h
    ld bc,8
    ld (hl),0
    ldir
    ret
media_exit:
    ld a,2
    ld (0b182h),a
    ld a,24
    call media_rpc
    ld a,(08040h)
    or a
    ret z
    call media_browser
    ld a,1
    ret
media_get_key:
    ld bc,0fbfeh
    in a,(c)
    bit 0,a
    ld a,1
    ret z
    ld bc,0effeh
    in a,(c)
    bit 3,a
    ld a,2
    ret z
    in a,(c)
    bit 4,a
    ld a,3
    ret z
    ld bc,0bffeh
    in a,(c)
    bit 0,a
    ld a,4
    ret z
    ld bc,0f7feh
    in a,(c)
    bit 0,a
    ld a,5
    ret z
    in a,(c)
    bit 1,a
    ld a,6
    ret z
    ld bc,0fbfeh
    in a,(c)
    bit 2,a
    ld a,7
    ret z
    ld bc,07ffeh
    in a,(c)
    bit 4,a
    ld a,8
    ret z
    xor a
    ret
; Selection has black text on bright yellow paper; full row is highlighted.
media_selection_colour:
    ld hl,05940h
    ld de,05941h
    ld bc,31
    ld (hl),a
    ldir
    ret
media_empty: db 0
media_selected: db 'SELECTED - ENTER TO MOUNT/OPEN',0
media_cursor: dw 0
media_next: dw 0
media_drive: db 0
media_valid: db 0
media_isdir: db 0
media_folder_text: db '/QL',0
    defs 60,0
media_title: db 'QL MEDIA / PAUSED',0
media_drive1: db 'TARGET: MDV1_  (1/2 SELECT)',0
media_drive2: db 'TARGET: MDV2_  (1/2 SELECT)',0
media_keys1: db '6/7 NEXT/PREV  ENTER MOUNT/OPEN',0
media_keys2: db 'E EJECT  B PARENT  Q RESUME',0
media_ok: db 'SELECT A QLAY .MDV CARTRIDGE',0
media_end: db 'END OF DIRECTORY',0
media_busy: db 'EJECT PICOCART ON THE PC FIRST',0
media_error: db 'MISSING /QL OR MEDIA I/O ERROR',0
media_unsupported: db 'WRONG FORMAT: NEED QLAY .MDV',0
media_mounted: db 'DONE; Q RESUMES WITHOUT RESET',0
print_row:  LD C, 0
            LD A, ' '
            CALL put_char
            LD C, 1
.char:      LD A, (HL)
            OR A
            JR Z, .pad
            INC HL
            CALL put_char
            INC C
            LD A, C
            CP 31
            JR NZ, .char
.pad:       LD A, C
            CP 32
            RET Z
            LD A, ' '
            CALL put_char
            INC C
            JR .pad

; A = character, B = row, C = column; keeps BC and HL
put_char:   PUSH HL
            PUSH BC
            CP ' '
            JR C, .bad
            CP 128
            JR C, .ok
.bad:       LD A, '?'
.ok:        SUB ' '            ; DE = 03d00h + (A - 32) * 8
            LD L, A
            LD H, 0
            ADD HL, HL
            ADD HL, HL
            ADD HL, HL
            LD DE, 03d00h
            ADD HL, DE
            EX DE, HL
            LD A, B            ; HL = $4000 | (row & $18) << 8 | (row & 7) << 5 | column
            AND $18
            OR $40
            LD H, A
            LD A, B
            AND 7
            RRCA
            RRCA
            RRCA
            OR C
            LD L, A
            LD B, 8
.line:      LD A, (DE)
            LD (HL), A
            INC DE
            INC H
            DJNZ .line
            POP BC
            POP HL
            RET

