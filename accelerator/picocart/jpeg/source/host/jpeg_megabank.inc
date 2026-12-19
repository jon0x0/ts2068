; B: convert the directory once, cache dense executable PUSH pages, then loop.
; Uses chunk 4 (8000) only; code/real stack remain HOME C000/FFF0.
cache_browser:
    call menu_reset
    ld a,4
    jp browser_run
cache_format:
    ld a,(control)
    cp 4
    ld a,3
    ret z
    ld a,(view_format)
    ret
cache_start:
    ld a,(control)
    and 4
    ret z
    ld a,(0b137h)
    and 1
    jr z,cache_bad
    or a
    ret
cache_begin:
    xor a
    ld (cache_active),a
    ld (cache_images),a
    ld (cache_full),a
    ld hl,0
    ld (cache_pages),hl
    ld a,012h
    call cache_mb_read
    cp 0a5h
    jr nz,cache_bad
    ld a,013h
    call cache_mb_read
    cp 05ah
    jr nz,cache_bad
    ld a,016h
    call cache_mb_read
    cp 4
    jr c,cache_bad
    ld a,015h
    call cache_mb_read
    cp 64
    jr nz,cache_bad
    ld a,014h
    call cache_mb_read
    ld (cache_bank),a
    ld a,011h
    call cache_mb_read
    and 1
    jr nz,cache_bad
    ld a,010h
    call cache_mb_read
    and 020h
    jr nz,cache_bad
    xor a
    ld d,8
cache_owners:
    ld e,a
    call cache_mb_read
    or a
    jr z,cache_owner_ok
    cp 254
    jr c,cache_bad
cache_owner_ok:
    ld a,e
    inc a
    dec d
    jr nz,cache_owners
    ld a,1
    ld (cache_active),a
    ; HOME A000 staging replaces the cached filename list.
    xor a
    ld (browser_cache_valid),a
    or a
    ret
cache_bad:
    scf
    ret
cache_mb_read:
    out (0fdh),a
    in a,(0fch)
    ret
; Reserve a complete frame before starting its JPEG. 25 pages HDMI, 4 ECM.
cache_room:
    ld a,(settings)
    cp 2
    ld de,4
    jr nz,cache_room_add
    ld de,25
cache_room_add:
    ld hl,(cache_pages)
    add hl,de
    ld de,513
    or a
    sbc hl,de
    ret
cache_frame:
    ld a,1
    ld (cache_reset),a
cache_compile_next:
    call space
    jp z,live_done
    call disk_cart
    ld a,(cache_reset)
    ld (08004h),a
    ld hl,cache_sp
    ld (08005h),hl
    ld hl,3
    ld (08002h),hl
    ld hl,7
    ld (0b114h),hl
    ld a,10
    ld (08001h),a
    ld a,29
    call command
    jp c,live_error
    ld a,(0b134h)
    or a
    jp nz,jpeg_error
    xor a
    call packet_op
    jp c,live_error
    ld a,3
    call command
    jp c,live_error
    ; Read PicoCart chunk 4, write HOME chunk 5. No MegaBank mapping yet.
    ld a,010h
    out (0f4h),a
    ld hl,08000h
    ld de,0a000h
    ld bc,8192
    ldir
    ld a,(0a040h)
    ld (cache_last),a
    ld hl,(cache_pages)
    push hl
    call cache_map
    ld hl,0a000h
    ld de,08000h
    ld bc,8192
    ldir
    ld hl,0a000h
    ld de,08000h
    ld bc,8192
cache_verify:
    ld a,(de)
    cp (hl)
    jp nz,live_error
    inc hl
    inc de
    dec bc
    ld a,b
    or c
    jr nz,cache_verify
    call cache_unmap
    pop hl
    inc hl
    ld (cache_pages),hl
    xor a
    ld (cache_reset),a
    ld a,(cache_last)
    or a
    jr z,cache_compile_next
    ld hl,cache_images
    inc (hl)
    ld hl,cache_loading
    ld de,01100h
    call browser_line
    ld a,(cache_images)
    ld l,a
    ld h,0
    call browser_number
    call disk_home
    jp next_name
cache_directory_end:
    ld a,(cache_images)
    or a
    jp z,disk_error
    call disk_home
    call cache_play
    jp live_done
cache_play:
    call live_activate
    ld hl,0
    ld (cache_play_page),hl
cache_play_frame:
    ld a,(settings)
    cp 2
    jr nz,cache_play_map
    ld a,(write_page)
    ld e,a
    ld a,051h
    call pv_write
cache_play_map:
    ld hl,(cache_play_page)
    call cache_map
    ld a,(settings)
    or a
    jr z,cache_execute
    cp 2
    jr z,cache_execute
    ; Each frame's first page contains its custom ULA+ palette.
    ld hl,08000h
    xor a
cache_palette:
    push af
    call restore_reg
    pop af
    inc a
    cp 64
    jr nz,cache_palette
cache_execute:
    ld (cache_sp),sp
    jp 08050h
cache_sp: dw 0
cache_return:
    ld a,(08040h)
    ld (cache_last),a
    ld hl,(cache_play_page)
    inc hl
    ld (cache_play_page),hl
    call space
    jr z,cache_play_done
    ld a,(cache_last)
    or a
    jr nz,cache_frame_ready
    call cache_map
    jr cache_execute
cache_frame_ready:
    ld a,(settings)
    cp 2
    jr nz,cache_next_frame
    call wait_sync
    jp c,live_error
    ld a,(write_page)
    ld e,a
    ld a,050h
    call pv_write
    call wait_sync
    jp c,live_error
    ld e,9
    ld a,041h
    call pv_write
    ld a,(write_page)
    xor 1
    ld (write_page),a
cache_next_frame:
    ld hl,(cache_play_page)
    ld de,(cache_pages)
    or a
    sbc hl,de
    jr c,cache_play_frame
    ld hl,0
    ld (cache_play_page),hl
    jr cache_play_frame
cache_play_done:
    jp cache_unmap
cache_map:
    push hl
    call disk_home ; physical PicoCart park before SRAM may drive the bus
    pop hl
    ld a,l
    and 7
    ld e,a
    srl h
    rr l
    srl h
    rr l
    srl h
    rr l
    ld a,(cache_bank)
    add a,l
    ld d,a
    ld a,010h
    out (0f4h),a
    ld a,4
    out (0fdh),a
    ld a,d
    out (0fch),a
    ld a,12
    out (0fdh),a
    ld a,e
    out (0fch),a
    ret
cache_unmap:
    ld a,4
    out (0fdh),a
    xor a
    out (0fch),a
    out (0f4h),a
    ret
cache_cleanup:
    ld a,(cache_active)
    or a
    ret z
    call cache_unmap
    xor a
    ld (cache_active),a
    ret
cache_hint:
    ld hl,cache_help
    ld de,01000h
    call browser_line
    ld a,(cache_images)
    or a
    ret z
    ld hl,cache_count_text
    ld de,01100h
    call browser_line
    ld a,(cache_images)
    ld l,a
    ld h,0
    call browser_number
    ld a,(cache_full)
    or a
    ret z
    ld hl,cache_full_text
    jp browser_text
cache_help: db 'B: MEGABANK CACHE + FAST LOOP',0
cache_count_text: db 'CACHED IMAGES: ',0
cache_full_text: db ' (SRAM FULL)',0
cache_loading: db 'CACHING IN MEGABANK: ',0
cache_active: db 0
cache_images: db 0
cache_bank: db 1
cache_reset: db 0
cache_last: db 0
cache_full: db 0
cache_pages: dw 0
cache_play_page: dw 0

; Ownership checks must precede live_save's HOME-8000 backup writes.
cache_preflight:
    ld a,(control)
    and 4
    ret z
    call disk_home
    jp cache_begin
