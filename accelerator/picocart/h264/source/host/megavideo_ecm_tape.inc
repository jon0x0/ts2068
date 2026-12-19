; Modern TS-Pico 2.5 TAP reader. Mount 64K parts rather than a 4MB TAP:
; mounting copies to internal flash and must fit the ROM command timeout.
; Unlike ROM LOAD (which uses DI), keep IM1 enabled so FRAMES measures time.
; Protocol source: tspico-firmware-build/src/TS/tspico_io.py LOAD_TS;
; pacing / SYNC from the TS2068 TSPico skill's tpi.asm (MIT).
load_next:
    ei
    ld hl,(load_page)
    ld a,l
    and 7
    call z,mount_part
    jp c,mount_failed
    xor a
    ld hl,tape_header
    ld bc,17
    call tape_block
    jr c,tape_failed
    ld a,(tape_header)
    cp 3
    jr nz,header_failed
    ld hl,(tape_header+11)
    ld de,3712
    or a
    sbc hl,de
    jr nz,header_failed
    ld hl,(tape_header+13)
    ld de,08000h
    or a
    sbc hl,de
    jr nz,header_failed
    ; Validate the sequence using the 4 decimal digits of MVnnnn.
    ld hl,tape_header+1
    ld a,(hl)
    cp 'M'
    jr nz,header_failed
    inc hl
    ld a,(hl)
    cp 'V'
    jr nz,header_failed
    inc hl
    ld de,0
    ld b,4
header_digit:
    ld a,(hl)
    sub '0'
    cp 10
    jr nc,header_failed
    inc hl
    push hl
    ex de,hl
    add hl,hl
    ld d,h
    ld e,l
    add hl,hl
    add hl,hl
    add hl,de
    ld e,a
    ld d,0
    add hl,de
    ex de,hl
    pop hl
    djnz header_digit
    ld hl,(load_page)
    or a
    sbc hl,de
    jr nz,header_failed
    ld a,255
    ld hl,08000h
    ld bc,3712
    call tape_block
    jr c,tape_failed
    ld bc,0
    ret
tape_failed:
    ld bc,11
    ret
header_failed:
    ld bc,12
    ret
mount_failed:
    ld bc,13
    ret

; Native B/TADDR=1 command with interrupts enabled: mount time counts in ETA.
mount_part:
    srl h
    rr l
    srl h
    rr l
    srl h
    rr l
    ld a,l
    ld b,'0'
mount_tens:
    cp 10
    jr c,mount_digits
    sub 10
    inc b
    jr mount_tens
mount_digits:
    add a,'0'
    ld (mount_number+1),a
    ld a,b
    ld (mount_number),a
    call tape_idle
    ret c
    ld a,3
    out (00fh),a
    call tape_idle
    ret c
    ld d,0
    ld a,'B'
    call tape_tx
    ld a,1
    call tape_tx
    ld a,025h             ; current ROM identity, matching native commands
    call tape_tx
    xor a
    call tape_tx
    xor a
    call tape_tx
    xor a
    call tape_tx
    xor a
    call tape_tx
    ld a,mount_length
    call tape_tx
    xor a
    call tape_tx
    ld a,d
    call tape_tx
    call tape_rx
    cp 1
    jp nz,tape_error
    call tape_ready
    ret c
    ld d,0
    ld a,'D'
    call tape_tx
    ld a,mount_length
    call tape_tx
    xor a
    call tape_tx
    ld hl,mount_command
    ld b,mount_length
mount_body:
    ld a,(hl)
    inc hl
    call tape_tx
    djnz mount_body
    ld a,d
    call tape_tx
    call tape_ready
    ret c
    jp tape_read_reply
mount_command: db 'tpi:MV'
mount_number: db '00.TAP'
mount_end:
mount_length equ mount_end-mount_command

; A=flag, HL=destination, BC=length. Carry on any transport/checksum error.
tape_block:
    ld (tape_flag),a
    ld (tape_dest),hl
    ld (tape_length),bc
    call tape_idle
    ret c
    ld a,3
    out (00fh),a
    call tape_idle
    ret c
    ld d,0
    ld a,(tape_flag)
    call tape_tx
    ld a,1
    call tape_tx
    ld a,255
    call tape_tx
    xor a
    call tape_tx
    xor a
    call tape_tx
    ld hl,(tape_dest)
    ld a,l
    call tape_tx
    ld a,h
    call tape_tx
    ld bc,(tape_length)
    ld a,c
    call tape_tx
    ld a,b
    call tape_tx
    ld a,d
    call tape_tx
    call tape_rx
    cp 1
    jr nz,tape_error
    call tape_ready
    ret c
    ld a,(tape_flag)
    call tape_tx
    call tape_rx
    ld d,a
    ld a,(tape_flag)
    xor d
    ld (tape_badflag),a
    ld hl,(tape_dest)
    ld bc,(tape_length)
tape_bytes:
    call tape_rx
    ld (hl),a
    inc hl
    xor d
    ld d,a
    dec bc
    ld a,b
    or c
    jr nz,tape_bytes
    call tape_rx
    xor d
    ld (tape_crc),a
    call tape_tx
    call tape_ready
    ret c
    call tape_read_reply
    ret c
    ld a,(tape_crc)
    ld d,a
    ld a,(tape_badflag)
    or d
    ret z
    jr tape_error
tape_read_reply:
    call tape_rx
    cp 081h
    jr nz,tape_status
    call tape_rx
    ld (tape_reply),a
    ld bc,0
tape_drain:
    call tape_rx
    or a
    jr z,tape_drained
    dec bc
    ld a,b
    or c
    jr nz,tape_drain
    jr tape_error
tape_drained:
    ld a,(tape_reply)
tape_status:
    cp 1
    jr nz,tape_error
    jp tape_idle
tape_error:
    scf
    ret
tape_idle:
    ld bc,0
tape_idle_loop:
    in a,(00fh)
    and 048h
    cp 048h
    ret z
    dec bc
    ld a,b
    or c
    jr nz,tape_idle_loop
    scf
    ret
tape_ready:
    push bc
    push de
    ld de,20
    ld bc,0
tape_ready_loop:
    in a,(00fh)
    bit 6,a
    jr nz,tape_ready_check
    dec bc
    ld a,b
    or c
    jr nz,tape_ready_loop
    dec de
    ld a,d
    or e
    jr nz,tape_ready_loop
    pop de
    pop bc
    scf
    ret
tape_ready_check:
    bit 2,a
    pop de
    pop bc
    jr z,tape_error
    or a
    ret
tape_tx:
    out (00eh),a
    xor d
    ld d,a
    push bc
    ld b,11
tape_tx_delay:
    djnz tape_tx_delay
    pop bc
    ret
tape_rx:
    push bc
    ld b,18
tape_rx_delay:
    djnz tape_rx_delay
    pop bc
    in a,(00eh)
    ret
tape_flag: db 0
tape_dest: dw 0
tape_length: dw 0
tape_badflag: db 0
tape_crc: db 0
tape_reply: db 0
tape_header: defs 17
