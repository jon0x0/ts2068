; TSPico read-only transport from AISkill_TS2068 ts2068-tspico-development assets/z80 (MIT).
WORK_BASE equ 0e800h
PMR1 equ WORK_BASE
PMR2 equ WORK_BASE+2
LAST_ERROR equ WORK_BASE+4
REPLY_STATUS equ WORK_BASE+5
CMD_LENGTH equ WORK_BASE+6
CMD_PTR equ WORK_BASE+8
FILE_PTR equ WORK_BASE+10
FILE_LEFT equ WORK_BASE+12
FILE_DONE equ WORK_BASE+14
FILE_CHUNK equ WORK_BASE+16
DIR_COUNT equ WORK_BASE+18
DIR_SELECTED equ WORK_BASE+19
DIR_TOP equ WORK_BASE+20
DIR_TRUNC equ WORK_BASE+21
DIR_POS equ WORK_BASE+22
DIR_OVERLONG equ WORK_BASE+23
DIR_WRITE equ WORK_BASE+24
DIR_READPOS equ WORK_BASE+26
DIR_READLEFT equ WORK_BASE+28
CURSOR_ROW equ WORK_BASE+29
CURSOR_COL equ WORK_BASE+30
FILENAME_LEN equ WORK_BASE+31
UI_MESSAGE equ WORK_BASE+32
BUFFER_LEN equ WORK_BASE+34
BUFFER_VALID equ WORK_BASE+36
VIEW_OFFSET equ WORK_BASE+38
PATH_BUFFER equ WORK_BASE+$40             ; 128 bytes, absolute public path
SELECTED_PATH equ WORK_BASE+$c0           ; 192 bytes
COMMAND_BUFFER equ WORK_BASE+$180        ; 256 bytes
RX_BUFFER equ WORK_BASE+$280             ; 255 bytes
NAME_BUFFER equ WORK_BASE+$380           ; 64 bytes
E_TIMEOUT equ 0e0h
E_SYNC equ 0e1h
E_CHECKSUM equ 0e2h
E_FUNCTION equ 0e3h
E_CAPACITY equ 0e4h
E_PATH equ 0e6h
; ROM-independent TPI 2.x transport. No ROM calls, self modification or EI.
; Callers serialize access, supply a writable stack, preserve their bank map.
; Errors: carry set, A=wire status or E_*. Success carry clear.

tpi_wait_idle:
        ld bc,0
tpi_wait_idle_poll:  in a,($0f)
        and $48
        cp $48
        ret z
        dec bc
        ld a,b
        or c
        jr nz,tpi_wait_idle_poll
        ld a,E_TIMEOUT
        scf
        ret

tpi_wait_ready:
        push bc
        push de
        ld de,20
        ld bc,0
tpi_wait_ready_poll:  in a,($0f)
        bit 6,a
        jr nz,tpi_wait_ready_ready
        dec bc
        ld a,b
        or c
        jr nz,tpi_wait_ready_poll
        dec de
        ld a,d
        or e
        jr nz,tpi_wait_ready_poll
        ld a,E_TIMEOUT
tpi_wait_ready_fail:  pop de
        pop bc
        scf
        ret
tpi_wait_ready_ready: bit 2,a
        ld a,E_SYNC
        jr z,tpi_wait_ready_fail
        pop de
        pop bc
        or a
        ret

; Explicit reset can recover a stalled prior exchange (2.x firmware only).
tpi_reset:
        ld a,3
        out ($0f),a
        jp tpi_wait_idle

; About 55 us between writes at 3.528 MHz. No per-byte ready poll.
tpi_tx:
        out ($0e),a
        xor d
        ld d,a
        push bc
        ld b,11
tpi_tx_delay: djnz tpi_tx_delay
        pop bc
        ret

; At least 75 us per received byte, including the call overhead.
tpi_rx:
        push bc
        ld b,18
tpi_rx_delay: djnz tpi_rx_delay
        pop bc
        in a,($0e)
        ret

; HL=NUL-terminated ASCII command; PMR1/2=parameters. Leaves answer unread.
; Length <=255 (COMMAND_BUFFER); an empty command is rejected.
tpi_command:
        ld (CMD_PTR),hl
        ld bc,0
tpi_command_length:ld a,(hl)
        or a
        jr z,tpi_command_have_length
        inc hl
        inc bc
        ld a,b
        or a
        jr z,tpi_command_length
        ld a,E_CAPACITY
        scf
        ret
tpi_command_have_length:
        ld a,c
        or a
        jr nz,tpi_command_nonempty
        ld a,E_PATH
        scf
        ret
tpi_command_nonempty:
        ld (CMD_LENGTH),bc
        call tpi_wait_idle
        ret c
        call tpi_reset
        ret c
        ld d,0
        ld a,'B'
        call tpi_tx
        xor a
        call tpi_tx
        ld a,$ff
        call tpi_tx
        ld a,(PMR1)
        call tpi_tx
        ld a,(PMR1+1)
        call tpi_tx
        ld a,(PMR2)
        call tpi_tx
        ld a,(PMR2+1)
        call tpi_tx
        ld bc,(CMD_LENGTH)
        ld a,c
        call tpi_tx
        ld a,b
        call tpi_tx
        ld a,d
        call tpi_tx
        in a,($0e)
        cp 1
        jr z,tpi_command_preload_ok
        ld a,E_SYNC
        scf
        ret
tpi_command_preload_ok:
        call tpi_wait_ready
        ret c
        ld d,0
        ld a,'D'
        call tpi_tx
        ld bc,(CMD_LENGTH)
        ld a,c
        call tpi_tx
        ld a,b
        call tpi_tx
        ld hl,(CMD_PTR)
tpi_command_body:  ld a,(hl)
        inc hl
        call tpi_tx
        dec bc
        ld a,b
        or c
        jr nz,tpi_command_body
        ld a,d
        call tpi_tx
        jp tpi_wait_ready

; Ordinary reply: plain status or 81h message. Other functions are aborted.
; Text is drained, never printed, so verbose firmware cannot corrupt a UI.
tpi_reply:
        call tpi_rx
        cp $81
        jr z,tpi_reply_message
        cp $80
        jr nc,tpi_reply_unsupported
tpi_reply_status:cp 1
        jr nz,tpi_reply_error
        xor a
        ret
tpi_reply_error: scf
        ret
tpi_reply_message:
        call tpi_rx
        ld (REPLY_STATUS),a
        ld bc,0
tpi_reply_drain: call tpi_rx
        or a
        jr z,tpi_reply_end
        dec bc
        ld a,b
        or c
        jr nz,tpi_reply_drain
        call tpi_reset
        ld a,E_TIMEOUT
        scf
        ret
tpi_reply_end:   ld a,(REPLY_STATUS)
        jr tpi_reply_status
tpi_reply_unsupported:
        call tpi_reset
        ld a,E_FUNCTION
        scf
        ret

tpi_execute:
        call tpi_command
        ret c
        jp tpi_reply
; Core file interface, independent of display, keyboard, BASIC and ROM.
; f_open: A=stream, HL=path, DE=mode string (rb/wb/ab). Path <=191 bytes.
; f_close: A=stream. f_read: A=stream B=1..255 HL=destination.
; f_read returns BC=actual count, 0 at EOF; reads all packet bytes/checksum.
; f_write: A=stream B=count(1..96) HL=data. Rejects $17 before writing.
; f_load: HL=path DE=destination BC=capacity; FILE_DONE=bytes read.
; f_save: same inputs (BC=length). Entire input preflighted before open wb.

str_copy:                              ; HL source, DE destination, copies NUL
        ld a,(hl)
        ld (de),a
        inc hl
        inc de
        or a
        jr nz,str_copy
        dec de                         ; points at destination terminator
        ret

f_open:
        ld (PMR1),a
        xor a
        ld (PMR1+1),a
        ld (PMR2),a
        ld (PMR2+1),a
        push hl
        push de
        ld hl,cmd_open
        ld de,COMMAND_BUFFER
        call str_copy
        pop hl
        call str_copy
        ld a,' '
        ld (de),a
        inc de
        pop hl
        ld b,191
f_open_path:  ld a,(hl)
        ld (de),a
        inc de
        inc hl
        or a
        jr z,f_open_send
        djnz f_open_path
        ld a,E_PATH
        scf
        ret
f_open_send:  ld hl,COMMAND_BUFFER
        jp tpi_execute

f_close:
        ld (PMR1),a
        xor a
        ld (PMR1+1),a
        ld (PMR2),a
        ld (PMR2+1),a
        ld hl,cmd_close
        jp tpi_execute

f_read:
        ld (FILE_CHUNK),hl
        ld (PMR1),a
        xor a
        ld (PMR1+1),a
        ld (PMR2+1),a
        ld a,b
        or a
        jr nz,f_read_count_ok
        ld a,255
f_read_count_ok:
        ld (PMR2),a
        ld hl,cmd_read
        call tpi_command
        ret c
        call tpi_rx
        cp 7
        jr z,f_read_eof
        cp 1
        jr nz,f_read_error
        call tpi_rx
        or a
        jr z,f_read_bad_count
        ld c,a
        ld a,(PMR2)
        cp c
        jr c,f_read_bad_count
        ld a,c
        ld b,a
        ld e,0
        ld hl,(FILE_CHUNK)
f_read_bytes: call tpi_rx
        ld (hl),a
        inc hl
        xor e
        ld e,a
        djnz f_read_bytes
        call tpi_rx
        cp e
        jr nz,f_read_bad_crc
        ld b,0
        xor a
        ret
f_read_eof:  ld bc,0
        xor a
        ret
f_read_bad_crc:
        ld a,E_CHECKSUM
        jr f_read_error
f_read_bad_count:
        call tpi_reset
        ld a,E_CAPACITY
f_read_error: ld bc,0
        scf
        ret
cmd_open: db 'tpi:chopen ',0
cmd_close: db 'tpi:chclose',0
cmd_read: db 'tpi:chrd',0
mode_rb: db 'rb',0
mode_r: db 'r',0
