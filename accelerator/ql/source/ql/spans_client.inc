; Tracked spans: Q9S1 header, LE16 count/next; word-aligned pixel spans.
view_render_spans:
    ld a,(view_page)
    xor 1
    ld (view_page),a
    ld e,a
    ld a,051h
    call pv_write
    ld hl,0
    ld (span_cursor),hl
span_request:
    ld a,(view_top)
    ld (0b182h),a
    ld a,(view_fit)
    ld (0b183h),a
    ld hl,(span_cursor)
    ld (0b184h),hl
    ld a,(view_page)
    ld (0b186h),a
    ld a,(view_dirty)
    ld (0b187h),a
    ld a,31
    ld (0b181h),a
    ld a,12
    call command
    ld a,3
    call command
    ld de,(08004h)
    ld (span_count),de
    ld a,d
    or e
    jp z,span_packet_done
    ld hl,08040h
span_next:
    ld a,(hl)
    inc hl
    ld (span_row),a
    ld a,(hl)
    inc hl
    bit 7,a
    jr z,span_word_header
    ld e,a
    and 3
    rlca
    rlca
    rlca
    rlca
    ld (span_column),a
    ld a,e
    and 12
    add a,4
    rlca
    rlca
    jr span_length
span_word_header:
    ld (span_column),a
    ld a,(hl)
    inc hl
span_length:
    ld (span_words),a
    ld a,(span_column)
    add a,a
    add a,a
    add a,a
    out (0e1h),a
    ld a,(span_column)
    rrca
    rrca
    rrca
    rrca
    rrca
    and 1
    ld e,a
    ld a,(span_row)
    add a,a
    ld d,0
    rl d
    or e
    out (0e2h),a
    ld a,d
    out (0e3h),a
    ld a,(span_words)
    and 3
    ld e,a
    ld a,(span_words)
    srl a
    srl a
    ld d,a
    ld bc,000e0h
    or a
    jr z,span_tail
span_bulk:
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    dec d
    jr nz,span_bulk
span_tail:
    ld a,e
    or a
    jr z,span_written
    ld d,e
span_tail_loop:
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    outi
    dec d
    jr nz,span_tail_loop
span_written:
    ld de,(span_count)
    dec de
    ld (span_count),de
    ld a,d
    or e
    jp nz,span_next
span_packet_done:
    ld a,(08008h)
    or a
    jr nz,span_finish
    ld hl,(08006h)
    ld (span_cursor),hl
    jp span_request
span_finish:
    ld a,(view_page)
    ld (0b182h),a
    ld a,32
    call packet
    ld a,(view_page)
    ld e,a
    ld a,050h
    call pv_write
    ld e,9
    ld a,041h
    call pv_write
    ld e,1
    ld a,040h
    call pv_write
    ld bc,4096
span_page_wait:
    dec bc
    ld a,b
    or c
    jr nz,span_page_wait
    jp view_render_done
span_cursor: dw 0
span_count: dw 0
span_row: db 0
span_column: db 0
span_words: db 0
