; Megabank ECM/ULA+ movie. Compact input compiled on the Z80; stock controller.
; Entry points called from BASIC. Compiled rows execute in chunk 5, A000.
; During PUSH drawing interrupts MUST stay disabled: SP points into HOME ROM.
org 0c000h
probe:
    ld a,012h
    call mb_read
    cp 0a5h
    jp nz,no_board
    ld a,013h
    call mb_read
    cp 05ah
    jp nz,no_board
    ld a,016h
    call mb_read
    ld (version),a
    cp 4
    jp c,old_board
    ld a,015h
    call mb_read
    cp 64
    jp nz,small_board
    ld a,014h
    call mb_read
    ld (bank_base),a
    ld a,011h
    call mb_read
    and 1
    jp nz,protected
    ld a,010h
    call mb_read
    and 020h
    jp nz,protected
    ; Reject active expansion mappings; never disturb somebody else's bank.
    ld d,8
    xor a
probe_owners:
    ld e,a
    call mb_read
    or a
    jr z,owner_ok
    cp 254
    jp c,busy_map
owner_ok:
    ld a,e
    inc a
    dec d
    jr nz,probe_owners
    in a,(0f4h)
    or a
    jp nz,busy_map
    ld a,052h
    call pv_read
    cp 7
    jp nc,no_hdmi
    ld a,053h
    call pv_read
    or a
    jr z,probe_pages
    cp 080h
    jr z,probe_pages
    cp 0c0h
    jp nz,no_hdmi
probe_pages:
    ; The bulk reader uses the modern SYNC/status protocol, ROM 2.5+ only.
    ld a,(101)
    cp 025h
    jp c,old_tspico
    ld a,050h
    call pv_read
    cp 2
    jp nc,no_hdmi
    ld a,051h
    call pv_read
    cp 2
    jp nc,no_hdmi
    ld hl,0
    ld (load_page),hl
    ld (compile_y),hl
    ld bc,0
    ret
no_board: ld bc,1
    ret
old_board: ld bc,2
    ret
small_board: ld bc,3
    ret
protected: ld bc,4
    ret
busy_map: ld bc,5
    ret
no_hdmi: ld bc,6
    ret
old_tspico: ld bc,10
    ret

; Input: 58 rows of 32 bitmap + 32 attribute bytes at 8000.
; Output: 58 executable 140-byte rows plus 72 padding bytes in banked SRAM.
; Every emitted byte is read back before proceeding. EI keeps the load ETA live.
store_page:
    ld hl,(load_page)
    ld a,h
    cp 2
    jp nc,store_full
    di
    call map_page
    ei
    xor a
    ld (store_error),a
    ld hl,08000h
    ld (source_ptr),hl
    ld de,0a000h
    ld a,58
    ld (compile_rows),a
compile_row:
    ld a,(compile_y)
    ld l,a
    ld h,0
    add hl,hl
    ld bc,row_addresses
    add hl,bc
    ld c,(hl)
    inc hl
    ld b,(hl)
    call compile_plane
    ld a,b
    add a,020h
    ld b,a
    call compile_plane
    ; Next slot, or beginning of the next SRAM page.
    ld h,d
    ld l,e
    ld bc,6
    add hl,bc
    ld a,h
    cp 0bfh
    jr nz,compile_next
    ld a,l
    cp 0b8h
    jr nz,compile_next
    ld hl,0a000h
compile_next:
    ld a,021h
    call emit
    ld a,l
    call emit
    ld a,h
    call emit
    ld a,(compile_y)
    inc a
    cp 144
    jr nz,compile_not_frame
    xor a
    ld (compile_y),a
    ld hl,frame_ready
    jr compile_jump
compile_not_frame:
    ld (compile_y),a
    ld a,h
    cp 0a0h
    jr nz,compile_jump
    ld a,l
    or a
    jr nz,compile_jump
    ld hl,page_done
compile_jump:
    ld a,0c3h
    call emit
    ld a,l
    call emit
    ld a,h
    call emit
    ld a,(compile_rows)
    dec a
    ld (compile_rows),a
    jp nz,compile_row
    ld b,72
compile_padding:
    xor a
    call emit
    djnz compile_padding
    di
    call unmap
    ld a,(store_error)
    or a
    jr nz,store_bad
    ld hl,(load_page)
    inc hl
    ld (load_page),hl
    ld bc,0
    ei
    ret
store_bad:
    ld bc,7
    ei
    ret
store_full:
    ld bc,8
    ret
; BC=screen row end, preserved. Leave ROM IY untouched while EI.
compile_plane:
    ld a,031h
    call emit
    ld a,c
    call emit
    ld a,b
    call emit
    push bc
    ld hl,(source_ptr)
    ld bc,30
    add hl,bc
    ld b,16
compile_pair:
    ld a,021h
    call emit
    ld a,(hl)
    call emit
    inc hl
    ld a,(hl)
    call emit
    ld a,0e5h
    call emit
    dec hl
    dec hl
    dec hl
    djnz compile_pair
    ld hl,(source_ptr)
    ld bc,32
    add hl,bc
    ld (source_ptr),hl
    pop bc
    ret
emit:
    ld (de),a
    ex de,hl
    cp (hl)
    ex de,hl
    jr z,emit_ok
    ld a,1
    ld (store_error),a
emit_ok:
    inc de
    ret

play:
    ld hl,(load_page)
    ld de,512
    or a
    sbc hl,de
    jp nz,store_full
    di
    ld (caller_sp),sp
    ld sp,0fff0h
    ; ECM attributes occupy HOME 6000-77FF, overlapping BASIC.
    ; Input buffer is free during playback; preserve the whole 6000-7FFF.
    ld hl,06000h
    ld de,08000h
    ld bc,8192
    ldir
    ld hl,saved_pv
    ld a,040h
    call save_reg
    ld a,041h
    call save_reg
    ld a,043h
    call save_reg
    ld a,052h
    call save_reg
    ld hl,saved_palette
    xor a
save_palette_loop:
    push af
    call save_reg
    pop af
    inc a
    cp 64
    jr nz,save_palette_loop
    ld e,0
    ld a,052h
    call pv_write
    ld a,043h
    call pv_write
    ld hl,palette
    xor a
set_palette_loop:
    push af
    call restore_reg
    pop af
    inc a
    cp 64
    jr nz,set_palette_loop
    ld hl,04000h
    ld de,04001h
    ld bc,6143
    ld (hl),0
    ldir
    ld hl,06000h
    ld de,06001h
    ld bc,6143
    ld (hl),0
    ldir
    ld e,2
    ld a,041h
    call pv_write
    ld e,1
    ld a,040h
    call pv_write
    xor a
    ld (cadence),a
restart:
    ld hl,0
    ld (stream_page),hl
    ld (frame_index),hl
    call map_page
    ld hl,0a000h
frame_start:
    jp (hl)
page_done:
    ld sp,0fff0h
    call advance_page
    jp (hl)
advance_page:
    ld hl,(stream_page)
    inc hl
    ld (stream_page),hl
    call map_page
    ld hl,0a000h
    ret
frame_ready:
    ld sp,0fff0h
    ld (next_row),hl
    call wait_sync
    jp c,sync_error
    ld a,(cadence)
    xor 1
    ld (cadence),a
    jr nz,present
    call wait_sync
    jp c,sync_error
present:
    ld bc,07ffeh
    in a,(c)
    and 1
    jp z,play_done
    ld hl,(frame_index)
    inc hl
    ld (frame_index),hl
    ld de,206
    or a
    sbc hl,de
    jp z,restart
    ld hl,(next_row)
    ld a,h
    cp 0a0h
    jr nz,frame_start
    ld a,l
    or a
    jr nz,frame_start
    call advance_page
    jr frame_start
sync_error:
    ld a,9
    jr finish
play_done:
    xor a
finish:
    ld (result),a
    call unmap
    ld hl,08000h
    ld de,06000h
    ld bc,8192
    ldir
    ld hl,saved_palette
    xor a
restore_palette_loop:
    push af
    call restore_reg
    pop af
    inc a
    cp 64
    jr nz,restore_palette_loop
    ld hl,saved_pv
    ld a,040h
    call restore_reg
    ld a,041h
    call restore_reg
    ld a,043h
    call restore_reg
    ld a,052h
    call restore_reg
    ld a,(result)
    ld c,a
    ld b,0
    ld sp,(caller_sp)
    ei
    ret
; HL=physical 8K page 0..511. Only chunk 5 changes, and F4 masks HOME writes.
map_page:
    ld a,l
    and 7
    ld e,a
    srl h
    rr l
    srl h
    rr l
    srl h
    rr l
    ld a,(bank_base)
    add a,l
    ld d,a
    ld a,020h
    out (0f4h),a
    ld a,5
    out (0fdh),a
    ld a,d
    out (0fch),a
    ld a,013
    out (0fdh),a
    ld a,e
    out (0fch),a
    ret
unmap:
    ld a,5
    out (0fdh),a
    xor a
    out (0fch),a
    out (0f4h),a
    ret
mb_read:
    out (0fdh),a
    in a,(0fch)
    ret
pv_read:
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    in a,(c)
    ret
pv_write:
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    ld a,e
    out (c),a
    ret

save_reg:
    call pv_read
    ld (hl),a
    inc hl
    ret
restore_reg:
    ld e,(hl)
    inc hl
    jp pv_write
wait_sync:
    ld de,0
sync_high:
    in a,(020h)
    and 080h
    jr nz,sync_begin
    dec de
    ld a,d
    or e
    jr nz,sync_high
    scf
    ret
sync_begin:
    ld de,0
sync_low:
    in a,(020h)
    and 080h
    ret z
    dec de
    ld a,d
    or e
    jr nz,sync_low
    scf
    ret
bank_base: db 1
version: db 0
load_page: dw 0
compile_y: db 0
compile_rows: db 0
store_error: db 0
source_ptr: dw 0
caller_sp: dw 0
stream_page: dw 0
frame_index: dw 0
next_row: dw 0
cadence: db 0
result: db 0
saved_pv: defs 4
saved_palette: defs 64
palette: defs 64
row_addresses:
    dw 16512
    dw 16768
    dw 17024
    dw 17280
    dw 17536
    dw 17792
    dw 18048
    dw 18304
    dw 16544
    dw 16800
    dw 17056
    dw 17312
    dw 17568
    dw 17824
    dw 18080
    dw 18336
    dw 16576
    dw 16832
    dw 17088
    dw 17344
    dw 17600
    dw 17856
    dw 18112
    dw 18368
    dw 16608
    dw 16864
    dw 17120
    dw 17376
    dw 17632
    dw 17888
    dw 18144
    dw 18400
    dw 16640
    dw 16896
    dw 17152
    dw 17408
    dw 17664
    dw 17920
    dw 18176
    dw 18432
    dw 18464
    dw 18720
    dw 18976
    dw 19232
    dw 19488
    dw 19744
    dw 20000
    dw 20256
    dw 18496
    dw 18752
    dw 19008
    dw 19264
    dw 19520
    dw 19776
    dw 20032
    dw 20288
    dw 18528
    dw 18784
    dw 19040
    dw 19296
    dw 19552
    dw 19808
    dw 20064
    dw 20320
    dw 18560
    dw 18816
    dw 19072
    dw 19328
    dw 19584
    dw 19840
    dw 20096
    dw 20352
    dw 18592
    dw 18848
    dw 19104
    dw 19360
    dw 19616
    dw 19872
    dw 20128
    dw 20384
    dw 18624
    dw 18880
    dw 19136
    dw 19392
    dw 19648
    dw 19904
    dw 20160
    dw 20416
    dw 18656
    dw 18912
    dw 19168
    dw 19424
    dw 19680
    dw 19936
    dw 20192
    dw 20448
    dw 18688
    dw 18944
    dw 19200
    dw 19456
    dw 19712
    dw 19968
    dw 20224
    dw 20480
    dw 20512
    dw 20768
    dw 21024
    dw 21280
    dw 21536
    dw 21792
    dw 22048
    dw 22304
    dw 20544
    dw 20800
    dw 21056
    dw 21312
    dw 21568
    dw 21824
    dw 22080
    dw 22336
    dw 20576
    dw 20832
    dw 21088
    dw 21344
    dw 21600
    dw 21856
    dw 22112
    dw 22368
    dw 20608
    dw 20864
    dw 21120
    dw 21376
    dw 21632
    dw 21888
    dw 22144
    dw 22400
    dw 20640
    dw 20896
    dw 21152
    dw 21408
    dw 21664
    dw 21920
    dw 22176
    dw 22432
include "host/megavideo_ecm_tape.inc"
end
