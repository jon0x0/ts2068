; Compressed-video host. Runs from HOME; SRAM and PicoCart never mapped
; over resident code/stack. See tools/build_picocart_video.py for constants.
org 0c000h
run:
    di
    ld (saved_sp),sp
    ld sp,0dff0h
    xor a
    ld (basic_saved),a
    ld (display_saved),a
    ld (irq_active),a
    ld (owns4),a
    ld (owns5),a
    ld (video_cd_done),a
    ld (video_tpi_phase),a
    ld (video_tpi_status),a
    ld (cart_parked),a
    ld (palette_uploaded),a
    ld (load_clock_valid),a
if VIDEO_HDMI
    inc a
    ld (hdmi_page),a
    xor a
endif
    out (0f4h),a
    out (0ffh),a
    ; DCK autostart need not have BASIC's IY/IM1 environment initialized.
    ; Own the timer before any tape routine enables interrupts.
    call irq_init
    call title
    ; Explicit destructive-load confirmation, for both DCK and TAP entry.
confirm:
    ld bc,0dffeh
    in a,(c)
    bit 4,a ; Y
    jr z,confirmed
    ld bc,07ffeh
    in a,(c)
    bit 0,a ; SPACE cancels
    jr nz,confirm
    jp leave
confirmed:
    ld a,1
    ld (error_stage),a
    call probe
    ld (error_result),bc
    ld a,b
    or c
    jp nz,error
    call connect_service
    ; The service clock keeps running during DI and while TSPico mounts SD
    ; files. Fall back to the IRQ timer only with an older shared module.
    ld a,6
    call packet_op
    jp c,error
    ld a,(0b136h)
    cp 'T'
    jr nz,load_clock_ready
    ld a,(0b137h)
    cp 'M'
    jr nz,load_clock_ready
    ld a,1
    ld (load_clock_valid),a
load_clock_ready:
    xor a
    out (0f4h),a
    ld hl,(video_ticks)
    ld (load_start_ticks),hl
loading:
    ld a,2
    ld (error_stage),a
    call load_next
    ld (error_result),bc
    ld a,b
    or c
    jp nz,error
    ld a,3
    ld (error_stage),a
    ld hl,7
    ld (error_result),hl
    di
    ld hl,(load_page)
    call map_page
    ld hl,08000h
    ld de,0a000h
    ld bc,8192
    ldir
    ld hl,08000h
    ld de,0a000h
    ld bc,8192
verify:
    ld a,(de)
    cp (hl)
    jp nz,verify_failed
    inc de
    inc hl
    dec bc
    ld a,b
    or c
    jr nz,verify
    call unmap
    ld hl,(load_page)
    inc hl
    ld (load_page),hl
    call progress
    ld de,VIDEO_PAGES
    or a
    sbc hl,de
    jr nz,loading
    ; Save BASIC's upper 8 KiB before ECM occupies 6000..77FF.
    ld hl,511
    call map_page
    ld hl,06000h
    ld de,0a000h
    ld bc,8192
    ldir
    call unmap
    ld a,1
    ld (basic_saved),a
    ld a,030h
    out (0f4h),a
    ld hl,0
    ld (stream_page),hl
    ld (stream_offset),hl
    ld hl,VIDEO_FRAMES
    ld (frames_left),hl
    ; Header is fixed 32 bytes; package builder validates the complete file.
    ld hl,32
    ld (stream_offset),hl
    call save_display
    ld e,0
    ld a,043h
    call pv_write
    ld e,0
    ld a,052h
    call pv_write
    ld a,1
    ld (display_saved),a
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
    ei
movie:
    ld a,6
    ld (error_stage),a
    ld hl,30
    ld (error_result),hl
    ld hl,(video_ticks)
    ld (frame_tick),hl
    ld a,(load_clock_valid)
    or a
    jr z,frame_clock_ready
    ld a,7
    call packet_op
    jp c,error
    ld hl,(0b138h)
    ld (wall_frame_tick),hl
frame_clock_ready:
    call get_byte
    ld (remaining),a
    call get_byte
    ld (remaining+1),a
    ld hl,(remaining)
    ld a,h
    or l
    jp z,error
    ld de,16385
    or a
    sbc hl,de
    jp nc,error
    ; Timestamp before input/decoding, for paced maximum frame rate.
    ld a,60
    ld (ticks_left),a
    ld a,(load_clock_valid)
    or a
    jr nz,chunks
    call sync
    jp c,error
chunks:
    ; Fill HOME scratch; 4092 bytes leaves room for the packet header.
    ld hl,(remaining)
    ld de,4092
    or a
    sbc hl,de
    jr nc,full_chunk
    ld de,(remaining)
full_chunk:
    ld (chunk_bytes),de
    ld hl,(remaining)
    or a
    sbc hl,de
    ld (remaining),hl
    ld hl,08004h
    ld (destination),hl
    ; LDIR bursts through HOME: no destination/source overlap. Bound each
    ; burst by the source page, packet remainder and HOME buffer capacity.
fill_chunk:
    ld de,(chunk_bytes)
    ld a,d
    or e
    jr z,submit_chunk
    ld hl,1024
    or a
    sbc hl,de
    jr c,bounce_full
    ld h,d
    ld l,e
    jr bounce_size
bounce_full:
    ld hl,1024
bounce_size:
    ld (bounce_bytes),hl
    ld hl,8192
    ld de,(stream_offset)
    or a
    sbc hl,de
    ld de,(bounce_bytes)
    or a
    sbc hl,de
    jr nc,bounce_page_ok
    add hl,de
    ld (bounce_bytes),hl
bounce_page_ok:
    ld hl,(chunk_bytes)
    ld de,(bounce_bytes)
    or a
    sbc hl,de
    ld (chunk_bytes),hl
    ld hl,(stream_page)
    call map_source
    ld hl,(stream_offset)
    set 7,h
    ld de,bounce
    ld bc,(bounce_bytes)
    ldir
    ld de,08000h
    or a
    sbc hl,de
    ld a,h
    cp 020h
    jr nz,burst_position
    ld hl,(stream_page)
    inc hl
    ld (stream_page),hl
    ld hl,0
burst_position:
    ld (stream_offset),hl
    call source_unmap
    ld hl,bounce
    ld de,(destination)
    ld bc,(bounce_bytes)
    ldir
    ld (destination),de
    jr fill_chunk
submit_chunk:
    ld hl,(destination)
    ld de,08004h
    or a
    sbc hl,de
    ld (08002h),hl
    ld de,4
    add hl,de
    ld (0b114h),hl
    ld a,2
    ld (08001h),a
    ld a,29
    call command
    jp c,error
    ld a,(0b134h)
    or a
    jp nz,error
    ld hl,(remaining)
    ld a,h
    or l
    jp nz,chunks
    ld a,3
    call packet_op
    jp c,error
    ld a,(0b134h)
    or a
    jp nz,error
    ; Ordinary RUN with a no-op packet publishes using the legacy compiler.
if VIDEO_HDMI
    jp hdmi_frame_start
endif
    xor a
    call packet_op
    jp c,error
    ld a,3
    call command
    jp c,error
    ld a,(palette_uploaded)
    or a
    jr nz,palette_ready
    call upload_palette
    call set_display
    ld a,1
    ld (palette_uploaded),a
palette_ready:
    ld (compiled_sp),sp
    ld a,033h
    out (0f4h),a
    jp 0
compiled_sp: dw 0
compiled_return:
    ld a,030h
    out (0f4h),a
    ei
if VIDEO_HDMI
    ld a,(hdmi_band_index)
    inc a
    ld (hdmi_band_index),a
    cp 18
    jp nz,hdmi_band_next
    call sync
    jp c,error
    ld a,(hdmi_page)
    ld e,a
    ld a,050h
    call pv_write
    call hdmi_wait_flip
    jp c,error
    ld a,(hdmi_page)
    xor 1
    ld (hdmi_page),a
    ld a,(palette_uploaded)
    or a
    call z,set_display
    ld a,1
    ld (palette_uploaded),a
endif
    ; Pace at VSYNC, with a finite timeout; actual throughput may be lower.
pace:
    ld a,(load_clock_valid)
    or a
    jr z,pace_irq
    ld a,7
    call packet_op
    jp c,error
    ld hl,(0b138h)
    ld de,(wall_frame_tick)
    or a
    sbc hl,de
    ld de,VIDEO_FRAME_MS
    or a
    sbc hl,de
    jp nc,paced
    call sync
    jp c,error
    ld hl,ticks_left
    dec (hl)
    jp z,error
    jr pace
pace_irq:
    call sync
    jp c,error
    ld hl,(video_ticks)
    ld de,(frame_tick)
    or a
    sbc hl,de
    ld a,h
    or a
    jr nz,paced
    ld a,l
    cp VIDEO_TICKS
    jr c,pace
paced:
    ld bc,07ffeh
    in a,(c)
    bit 0,a
    jp z,leave
    ld hl,(frames_left)
    dec hl
    ld (frames_left),hl
    ld a,h
    or l
    jp nz,movie
    ; Repeat directly from staged SRAM. Recreate decoder state because the
    ; first access unit carries its SPS/PPS/IDR, without reloading any TAP.
    call reset_video_decoder
    ld hl,0
    ld (stream_page),hl
    ld hl,32
    ld (stream_offset),hl
    ld hl,VIDEO_FRAMES
    ld (frames_left),hl
    jp movie
leave:
    di
    ld a,(irq_active)
    or a
    jr z,no_irq_restore
    ld a,(saved_i)
    ld i,a
    im 1
no_irq_restore:
    call unmap
    ld a,(display_saved)
    or a
    call nz,restore_display
    ld a,(basic_saved)
    or a
    jr z,exit_stack
    ld hl,511
    call map_page
    ld hl,0a000h
    ld de,06000h
    ld bc,8192
    ldir
    call unmap
exit_stack:
    ld sp,(saved_sp)
    ei
    ret
irq_init:
    ld a,i
    ld (saved_i),a
    ld hl,0
    ld (video_ticks),hl
    ld (frame_tick),hl
    ld a,0c3h
    ld (0d8d8h),a
    ld hl,video_isr
    ld (0d8d9h),hl
    ld hl,0d900h
    ld de,0d901h
    ld bc,256
    ld (hl),0d8h
    ldir
    ld a,0d9h
    ld i,a
    im 2
    ld a,1
    ld (irq_active),a
    ei
    ret
video_isr:
    push hl
    ld hl,(video_ticks)
    inc hl
    ld (video_ticks),hl
    pop hl
    ei
    reti
verify_failed:
    ld (verify_actual),a
    ld a,(hl)
    ld (verify_expected),a
    ld (verify_address),hl
    jp error
error:
    call unmap
    ld a,(display_saved)
    or a
    call nz,restore_display
    xor a
    ld (display_saved),a
    call title
    ld hl,error_stage_hex
    ld a,(error_stage)
    call format_byte
    ld hl,error_result_hex
    ld de,(error_result)
    call format_word
    ld hl,error_pc_hex
    ld a,(last_pc_error)
    call format_byte
    ld hl,error_page_hex
    ld de,(load_page)
    call format_word
    ld hl,error_source_hex
    ld de,(stream_page)
    call format_word
    ld hl,error_tpi_phase_hex
    ld a,(video_tpi_phase)
    call format_byte
    ld hl,error_tpi_status_hex
    ld a,(video_tpi_status)
    call format_byte
    ld hl,error_mb_hex
    ld a,012h
    call mb_read
    call format_byte
    inc hl
    ld a,013h
    call mb_read
    call format_byte
    ld hl,error_version_hex
    ld a,016h
    call mb_read
    call format_byte
    ld hl,error_size_hex
    ld a,015h
    call mb_read
    call format_byte
    ld hl,error_owners_hex
    ld d,8
    ld e,0
error_owners:
    ld a,e
    call mb_read
    call format_byte
    inc hl
    inc e
    dec d
    jr nz,error_owners
    ld hl,error_pv_hex
    ld d,4
    ld e,050h
error_pv:
    ld a,e
    push de
    call pv_read
    pop de
    call format_byte
    inc hl
    inc e
    dec d
    jr nz,error_pv
    ld hl,error_rom_hex
    ld a,(101)
    call format_byte
    ld hl,error_address_hex
    ld de,(verify_address)
    call format_word
    ld hl,error_expected_hex
    ld a,(verify_expected)
    call format_byte
    ld hl,error_actual_hex
    ld a,(verify_actual)
    call format_byte
    ld hl,error_base_hex
    ld a,(bank_base)
    call format_byte
    ld hl,error_text
    ld de,04020h
    call print_text
    ld a,2
    out (0feh),a
error_wait:
    ld bc,07ffeh
    in a,(c)
    bit 0,a
    jr nz,error_wait
    jp leave
format_word:
    ld a,d
    call format_byte
    ld a,e
format_byte:
    push af
    rrca
    rrca
    rrca
    rrca
    call format_nibble
    ld (hl),a
    inc hl
    pop af
    call format_nibble
    ld (hl),a
    inc hl
    ret
format_nibble:
    and 15
    add a,'0'
    cp '9'+1
    ret c
    add a,7
    ret
connect_service:
    ld a,4
    ld (error_stage),a
    ld hl,20
    ld (error_result),hl
    ld a,030h
    out (0f4h),a
    ld hl,hello
    ld de,0b1f8h
    ld bc,8
    ldir
    ld bc,0
hello_wait:
    ld a,(0b100h)
    cp 0c7h
    jr z,hello_ok
    dec bc
    ld a,b
    or c
    jr nz,hello_wait
    jp error
hello_ok:
    ld hl,21
    ld (error_result),hl
    ld hl,0b12ch
    ld de,video_magic
    ld b,4
check_magic:
    ld a,(de)
    cp (hl)
    jp nz,error
    inc hl
    inc de
    djnz check_magic
    ; Older VID1 firmware has no physical bus park support. Refuse before
    ; loading SRAM rather than letting PicoCart contend with Megabank.
    ld hl,25
    ld (error_result),hl
    ld hl,0b128h
    ld de,yield_magic
    ld b,4
check_yield:
    ld a,(de)
    cp (hl)
    jp nz,error
    inc hl
    inc de
    djnz check_yield
    ld hl,22
    ld (error_result),hl
    ld a,(0b111h)
    ld (request),a
    ld hl,compiled_sp
    ld (0b116h),hl
    xor a
if VIDEO_HDMI
    ld a,3 ; Existing raw-publication format; HDMI bands contain PUSH code.
endif
    ld (0b118h),a
    ld a,VIDEO_TOP
    ld (0b119h),a
    ld a,VIDEO_BOTTOM
    ld (0b11ah),a
    ld a,11
    call command
    jp c,error
    ld hl,0b180h
    ld de,0b181h
    ld bc,63
    ld (hl),0
    ldir
    ld hl,64
    ld (0b114h),hl
    ld a,12
    call command
    jp c,error
reset_video_decoder:
    ld a,1
    call packet_op
    jp c,error
    ld hl,23
    ld (error_result),hl
    ld hl,0b130h
    ld de,service_magic
    ld b,4
service_check:
    ld a,(de)
    cp (hl)
    jp nz,error
    inc hl
    inc de
    djnz service_check
    ld a,5
    ld (error_stage),a
    ld hl,24
    ld (error_result),hl
    ld hl,service_config
    ld de,08004h
    ld bc,72
    ldir
    ld hl,72
    ld (08002h),hl
    ld hl,76
    ld (0b114h),hl
    ld a,2
    ld (08001h),a
    ld a,29
    call command
    jp c,error
    ld a,4
    call packet_op
    jp c,error
    ld a,(0b134h)
    or a
    jp nz,error
    ld a,(0b135h)
    cp 1
    jp nz,error
    ret
packet_op:
    ld (08001h),a
    ld hl,0
    ld (08002h),hl
    ld hl,4
    ld (0b114h),hl
    ld a,29
command:
    ld (0b110h),a
    ld hl,request
    inc (hl)
    ld a,(hl)
    ld (0b111h),a
    ld de,0
    ld b,64
command_wait:
    ld a,(request)
    ld hl,0b104h
    cp (hl)
    jr z,command_ack
    dec de
    ld a,d
    or e
    jr nz,command_wait
    djnz command_wait
    scf
    ret
command_ack:
    ld a,(0b103h)
    ld (last_pc_error),a
    or a
    ret z
    scf
    ret
get_byte:
    ld hl,(stream_page)
    call map_source
    call source_byte
    push af
    call source_unmap
    pop af
    ret
source_byte:
    ld hl,(stream_offset)
    ld a,h
    or l
    jr nz,source_address
    ld hl,(stream_page)
    call map_source
    ld hl,0
source_address:
    ld a,h
    add a,080h
    ld h,a
    ld a,(hl)
    push af
    ld hl,(stream_offset)
    inc hl
    ld a,h
    cp 020h
    jr nz,source_position
    ld hl,(stream_page)
    inc hl
    ld (stream_page),hl
    ld hl,0
source_position:
    ld (stream_offset),hl
    pop af
    ret
map_source:
    call park_cartridge
    push hl
    ld de,VIDEO_PAGES
    or a
    sbc hl,de
    pop hl
    jp nc,error
    ld a,1
    ld (owns4),a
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
    ld a,4
    out (0fdh),a
    ld a,d
    out (0fch),a
    ld a,12
    out (0fdh),a
    ld a,e
    out (0fch),a
    ld a,030h
    out (0f4h),a
    ret
source_unmap:
    ld a,4
    out (0fdh),a
    xor a
    out (0fch),a
    ld (owns4),a
    call resume_cartridge
    ret
park_cartridge:
    ld a,1
    ld (cart_parked),a
    ld a,01fh
    out (0fdh),a
    ld a,0a5h
    out (0fch),a
    defs 8,0 ; HOME NOPs: give the other core time to apply the bus gate
    ret
resume_cartridge:
    ld a,(cart_parked)
    or a
    ret z
    xor a
    ld (cart_parked),a
    ld a,01fh
    out (0fdh),a
    xor a
    out (0fch),a
    defs 8,0 ; same bounded settle interval before the next cartridge access
    ret
; LOAD_TPI only accepts filenames from its listing. Change directory through
; its separate path-aware SAVE command, once before mounting the first part.
video_cd:
    ld a,(video_cd_done)
    or a
    ret nz
    ld a,1
    ld (video_tpi_phase),a
    ld a,255
    ld (video_tpi_status),a
    call tape_idle
    ret c
    ld a,3
    out (00fh),a
    call tape_idle
    ret c
    ld d,0
    ld a,'B'
    call tape_tx
    xor a
    call tape_tx
    ld a,(101)
    call tape_tx
    xor a
    call tape_tx
    xor a
    call tape_tx
    xor a
    call tape_tx
    xor a
    call tape_tx
    ld a,video_directory_length
    call tape_tx
    xor a
    call tape_tx
    ld a,d
    call tape_tx
    call tape_rx
    ld (video_tpi_status),a
    cp 1
    jp nz,tape_error
    call tape_ready
    ret c
    ld a,2
    ld (video_tpi_phase),a
    ld d,0
    ld a,'D'
    call tape_tx
    ld a,video_directory_length
    call tape_tx
    xor a
    call tape_tx
    ld hl,video_directory_command
    ld b,video_directory_length
video_cd_body:
    ld a,(hl)
    inc hl
    call tape_tx
    djnz video_cd_body
    ld a,d
    call tape_tx
    call tape_ready
    ret c
    call tape_read_reply
    ret c
    ld a,1
    ld (video_cd_done),a
    or a
    ret
sync:
    ld de,(video_ticks)
    ld bc,0
sync_tick:
    ld hl,(video_ticks)
    or a
    sbc hl,de
    jr z,sync_wait
    or a
    ret
sync_wait:
    dec bc
    ld a,b
    or c
    jr nz,sync_tick
    scf
    ret
upload_palette:
if VIDEO_STANDARD_ECM
    ret
endif
    ld hl,0b140h
    ld d,0
palette_loop:
    ld bc,0bf3bh
    out (c),d
    ld b,0ffh
    ld a,(hl)
    out (c),a
    inc hl
    inc d
    ld a,d
    cp 64
    jr nz,palette_loop
    ret
set_display:
    ; BORDER 0 selects black (palette PAPER 0 is reserved as black).
    xor a
    out (0feh),a
if VIDEO_HDMI
    ld e,9
else
    ld e,2
endif
    ld a,041h
    call pv_write
if VIDEO_STANDARD_ECM
    ld e,0
else
    ld e,1
endif
    ld a,040h
    call pv_write
    ld a,2
    out (0ffh),a
    ret
save_display:
if VIDEO_HDMI
    ld hl,saved_hdmi
    ld a,050h
save_hdmi_register:
    push af
    call pv_read
    ld (hl),a
    inc hl
    pop af
    inc a
    cp 054h
    jr nz,save_hdmi_register
endif
    ld hl,saved_palette
    xor a
save_palette:
    push af
    call pv_read
    ld (hl),a
    inc hl
    pop af
    inc a
    cp 66
    jr nz,save_palette
    ld a,043h
    call pv_read
    ld (saved_43),a
    ld a,052h
    call pv_read
    ld (saved_52),a
    ret
restore_display:
if VIDEO_HDMI
    ld hl,saved_hdmi
    ld a,050h
restore_hdmi_register:
    push af
    ld e,(hl)
    inc hl
    call pv_write
    pop af
    inc a
    cp 054h
    jr nz,restore_hdmi_register
endif
    ld hl,saved_palette
    xor a
restore_palette:
    push af
    ld e,(hl)
    inc hl
    call pv_write
    pop af
    inc a
    cp 66
    jr nz,restore_palette
    ld a,(saved_43)
    ld e,a
    ld a,043h
    call pv_write
    ld a,(saved_52)
    ld e,a
    ld a,052h
    call pv_write
    xor a
    out (0ffh),a
    ret
title:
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
    ld hl,banner
    ld de,04000h
title_char:
print_text:
    ld a,(hl)
    inc hl
    or a
    ret z
    push hl
    sub 32
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    ld bc,font
    add hl,bc
    push de
    ld b,8
title_row:
    ld a,(hl)
    ld (de),a
    inc hl
    inc d
    djnz title_row
    pop de
    inc e
    pop hl
    jr title_char
progress:
    push hl
    ld de,VIDEO_PAGES
    or a
    sbc hl,de
    ld b,32
    jr z,progress_draw
    pop hl
    push hl
    ld de,VIDEO_PROGRESS_STEP
    ld b,0
progress_count:
    or a
    sbc hl,de
    jr c,progress_draw
    inc b
    jr progress_count
progress_draw:
    ld a,b
    or a
    jr z,progress_done
    ld hl,058a0h
progress_cell:
    ld (hl),038h
    inc hl
    djnz progress_cell
progress_done:
    pop hl
    push hl
    call loading_time
    pop hl
    ld bc,07ffeh
    in a,(c)
    bit 0,a
    jp z,leave
    ret
; Estimate from measured time and verified pages, including SD mount delays.
; The largest supported load fits within the 16-bit 60-Hz clock interval.
loading_time:
    ld a,(load_clock_valid)
    or a
    jr z,loading_irq_time
    ld a,030h
    out (0f4h),a
    ld a,6
    call packet_op
    jp c,error
    ld hl,(0b138h)
    ld b,h
    ld c,l
    xor a
    out (0f4h),a
    jr loading_seconds_done
loading_irq_time:
    ld hl,(video_ticks)
    ld de,(load_start_ticks)
    or a
    sbc hl,de
    ld de,60
    ld bc,0
loading_seconds:
    or a
    sbc hl,de
    jr c,loading_seconds_done
    inc bc
    jr loading_seconds
loading_seconds_done:
    ld (load_elapsed_seconds),bc
    ld h,b
    ld l,c
    ld de,loading_elapsed_text
    call decimal_time
    ld hl,(load_elapsed_seconds)
    ld a,h
    or l
    jp z,eta_draw
    ld hl,(load_page)
    ld a,h
    or l
    ret z
    ld hl,VIDEO_PAGES
    ld de,(load_page)
    or a
    sbc hl,de
    ld b,h
    ld c,l
    ld de,(load_elapsed_seconds)
    ld hl,0
    xor a
    ld (eta_high),a
    ld a,b
    or c
    jr z,eta_divide
eta_multiply:
    add hl,de
    jr nc,eta_no_carry
    ld a,(eta_high)
    inc a
    ld (eta_high),a
eta_no_carry:
    dec bc
    ld a,b
    or c
    jr nz,eta_multiply
eta_divide:
    ld de,(load_page)
    ld bc,0
eta_subtract:
    or a
    sbc hl,de
    jr nc,eta_count
    ld a,(eta_high)
    or a
    jr z,eta_ready
    dec a
    ld (eta_high),a
eta_count:
    inc bc
    ld a,b
    cp 024h ; cap implausible initial estimates at 99:59 below
    jr c,eta_subtract
    ld bc,5999
eta_ready:
    ld h,b
    ld l,c
    ld de,loading_eta_text
    call decimal_time
eta_draw:
    ld hl,loading_text
    ld de,04060h
    jp print_text
; HL seconds -> DE points at five ASCII MM:SS characters (saturate 99:59).
decimal_time:
    push de
    ld de,60
    ld b,0
decimal_minutes:
    or a
    sbc hl,de
    jr c,decimal_remainder
    inc b
    ld a,b
    cp 99
    jr c,decimal_minutes
    ld b,99
    ld hl,59
    jr decimal_fields
decimal_remainder:
    add hl,de
decimal_fields:
    pop de
    ld a,b
    call decimal_pair
    inc de
    ld a,l
decimal_pair:
    ld c,'0'
decimal_tens:
    cp 10
    jr c,decimal_units
    sub 10
    inc c
    jr decimal_tens
decimal_units:
    ld b,a
    ld a,c
    ld (de),a
    inc de
    ld a,b
    add a,'0'
    ld (de),a
    inc de
    ret
banner:
clip_title: db 'VIDEO PLAYER / ECM ULA+'
    defs 32-($-banner),' '
    db 'Y: LOAD + REPLACE VIDEO SRAM'
    defs 64-($-banner),' '
    db 'SPACE: CANCEL / STOP'
    defs 96-($-banner),' '
    db 0
error_text:
    db 'VIDEO ERROR - VALUES ARE HEX'
    defs 32-($-error_text),' '
    db 'STAGE:'
error_stage_hex: db '00'
    db ' CODE:'
error_result_hex: db '0000'
    db ' PC:'
error_pc_hex: db '00'
    defs 64-($-error_text),' '
    db 'PAGE:'
error_page_hex: db '0000'
    db ' SOURCE:'
error_source_hex: db '0000'
    db ' T:'
error_tpi_phase_hex: db '00'
    db ' S:'
error_tpi_status_hex: db '00'
    defs 96-($-error_text),' '
    db 'MB:'
error_mb_hex: db '00 00'
    db ' VER:'
error_version_hex: db '00'
    db ' SIZE:'
error_size_hex: db '00'
    defs 128-($-error_text),' '
    db 'OWN:'
error_owners_hex: db '00 00 00 00 00 00 00 00'
    defs 160-($-error_text),' '
    db 'PV:'
error_pv_hex: db '00 00 00 00'
    db ' ROM:'
error_rom_hex: db '00'
    defs 192-($-error_text),' '
    db 'AT:'
error_address_hex: db '0000'
    db ' EXP:'
error_expected_hex: db '00'
    db ' GOT:'
error_actual_hex: db '00'
    db ' BASE:'
error_base_hex: db '00'
    defs 224-($-error_text),' '
    db 'SPACE RETURNS TO BASIC',0
hello: db 'MBSTART!'
video_magic: db 'VID1'
yield_magic: db 'YLD1'
service_magic: db 'VSV1'
service_config:
if VIDEO_HDMI
    db 'PVC2'
else
    db 'PVC1'
endif
    dw VIDEO_WIDTH,VIDEO_HEIGHT
clip_palette: defs 64,0
error_stage: db 0
video_cd_done: db 0
video_tpi_phase: db 0
video_tpi_status: db 0
cart_parked: db 0
palette_uploaded: db 0
load_clock_valid: db 0
load_start_ticks: dw 0
load_elapsed_seconds: dw 0
eta_high: db 0
loading_text: db 'ELAPSED '
loading_elapsed_text: db '00:00'
    db '  LEFT '
loading_eta_text: db '--:--',0
verify_address: dw 0
verify_expected: db 0
verify_actual: db 0
last_pc_error: db 0
error_result: dw 0
saved_sp: dw 0
request: db 0
basic_saved: db 0
display_saved: db 0
stream_page: dw 0
stream_offset: dw 0
remaining: dw 0
chunk_bytes: dw 0
bounce_bytes: dw 0
destination: dw 0
frames_left: dw 0
ticks_left: db 0
video_ticks: dw 0
frame_tick: dw 0
wall_frame_tick: dw 0
saved_i: db 0
irq_active: db 0
owns4: db 0
owns5: db 0
saved_palette: defs 66,0
saved_43: db 0
saved_52: db 0
if VIDEO_HDMI
    include "host/picocart_video_hdmi.inc"
endif
bounce: defs 1024,0
font: incbin "build/picocart-video/font.bin"
; Probe/mapping/TSPico routines appended by the packager.
