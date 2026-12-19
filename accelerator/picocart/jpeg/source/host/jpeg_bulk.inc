; TSPico 2.5 native-file CODE transfer. One SD->flash preparation, one header,
; one data transaction. Ordinary JPEG filenames; no companion TAPs required.
; Retain paced byte I/O and pause the stream only while feeding PicoCart.
; LOAD_TS allows a three-second inter-read stall; prepared images decode well
; inside that budget. Never use INIR/OTIR on the TSPico ports.
JPEG_BUFFER equ 0e000h ; HOME, outside DOCK mappings; TPI workspace is idle in data phase.
JPEG_SESSION equ 04a50h ; Distinct from BASIC's SID zero: an abandoned arm cannot hijack LOAD "".
bulk_open:
    xor a
    ld (bulk_active),a
    ld (bulk_started),a
    ld (bulk_finished),a
    ld (bulk_crc),a
    ld a,1
    ld (PMR1),a
    ld a,0afh ; CODE token; operation LOAD = 1
    ld (PMR1+1),a
    ld hl,JPEG_SESSION
    ld (PMR2),hl
    ld hl,bulk_command
    ld de,COMMAND_BUFFER
    call str_copy
    ld hl,filename
    call str_copy
    ld hl,COMMAND_BUFFER
    call tpi_execute
    ret c
    xor a
    ld bc,17
    call bulk_begin
    ret c
    ld hl,JPEG_BUFFER
    ld bc,17
    call bulk_bytes
    ret c
    call bulk_finish
    ret c
    ld a,(JPEG_BUFFER)
    cp 3
    jr nz,bulk_error
    ld hl,(JPEG_BUFFER+11)
    ld a,h
    or l
    jr z,bulk_error
    ld de,65534
    or a
    sbc hl,de
    jr nc,bulk_error
    add hl,de
    ld (bulk_left),hl
    xor a
    ld (bulk_started),a
    ld (bulk_finished),a
    ret
bulk_read:
    ld a,(bulk_finished)
    or a
    jr z,bulk_read_start
    ld bc,0
    or a
    ret
bulk_read_start:
    ld a,(bulk_started)
    or a
    jr nz,bulk_size
    ld a,1
    ld (bulk_started),a
    ld bc,(bulk_left)
    ld a,255
    call bulk_begin
    ret c
bulk_size:
    ld hl,(bulk_left)
    ld de,4092
    or a
    sbc hl,de
    jr nc,bulk_full
    ld de,(bulk_left)
bulk_full:
    ld (bulk_chunk),de
    ld hl,(bulk_left)
    or a
    sbc hl,de
    ld (bulk_left),hl
    ld b,d
    ld c,e
    ld hl,JPEG_BUFFER
    call bulk_bytes
    ret c
    ld hl,(bulk_left)
    ld a,h
    or l
    jr nz,bulk_read_return
    call bulk_finish
    ret c
    ld a,1
    ld (bulk_finished),a
bulk_read_return:
    ld bc,(bulk_chunk)
    or a
    ret
bulk_drain:
    ld a,(bulk_finished)
    or a
    ret nz
    call space
    jr z,bulk_error
    call bulk_read
    ret c
    jr bulk_drain
; A=flag, BC=complete block length. Begin the private JPEG LOAD session.
bulk_begin:
    ld (bulk_flag),a
    ld (bulk_length),bc
    call tpi_wait_idle
    ret c
    call tpi_reset
    ret c
    ld a,1
    ld (bulk_active),a
    ld d,0
    ld a,(bulk_flag)
    call tpi_tx
    ld a,1
    call tpi_tx
    ld a,255
    call tpi_tx
    ld a,050h
    call tpi_tx
    ld a,04ah
    call tpi_tx
    xor a
    call tpi_tx
    ld a,0e0h
    call tpi_tx
    ld bc,(bulk_length)
    ld a,c
    call tpi_tx
    ld a,b
    call tpi_tx
    ld a,d
    call tpi_tx
    call bulk_rx
    cp 1
    jr nz,bulk_error
    call tpi_wait_ready
    ret c
    ld a,(bulk_flag)
    call tpi_tx
    call bulk_rx
    ld d,a
    ld a,(bulk_flag)
    cp d
    jr nz,bulk_error
    ld (bulk_crc),a
    or a
    ret
bulk_bytes:
    ld a,b
    or c
    ret z
    ld a,(bulk_crc)
    ld d,a
bulk_byte_loop:
    call bulk_rx
    ld (hl),a
    inc hl
    xor d
    ld d,a
    dec bc
    ld a,b
    or c
    jr nz,bulk_byte_loop
    ld a,d
    ld (bulk_crc),a
    or a
    ret
bulk_finish:
    call bulk_rx
    ld hl,bulk_crc
    xor (hl)
    ld (bulk_residual),a
    call tpi_tx
    call tpi_wait_ready
    ret c
    call bulk_reply
    ret c
    call tpi_wait_idle
    ret c
    xor a
    ld (bulk_active),a
    ld a,(bulk_residual)
    or a
    jr nz,bulk_error
    ret
bulk_error:
    scf
    ret
; This reply parser deliberately keeps state outside E000-EFFF: that entire
; page holds a pending JPEG chunk, including the ordinary TPI workspace.
bulk_reply:
    call bulk_rx
    cp 081h
    jr z,bulk_reply_text
bulk_reply_status:
    cp 1
    jr nz,bulk_error
    or a
    ret
bulk_reply_text:
    call bulk_rx
    ld (bulk_status),a
    ld bc,0
bulk_reply_drain:
    call bulk_rx
    or a
    jr z,bulk_reply_end
    dec bc
    ld a,b
    or c
    jr nz,bulk_reply_drain
    jr bulk_error
bulk_reply_end:
    ld a,(bulk_status)
    jr bulk_reply_status
bulk_abort:
    ld a,(bulk_active)
    or a
    ret z
    call tpi_reset
    push af
    xor a
    ld (bulk_active),a
    pop af
    ret
; >=46 us between consecutive calls; normal byte loop about 60 us/byte.
; Header/status and TX loops retain their established framing/handshakes.
bulk_rx:
    push bc
    ld b,8
bulk_rx_delay:
    djnz bulk_rx_delay
    pop bc
    in a,(00eh)
    ret
bulk_command: db 'tpi:fopen ',0
bulk_active: db 0
bulk_started: db 0
bulk_finished: db 0
bulk_flag: db 0
bulk_crc: db 0
bulk_residual: db 0
bulk_status: db 0
bulk_length: dw 0
bulk_left: dw 0
bulk_chunk: dw 0
