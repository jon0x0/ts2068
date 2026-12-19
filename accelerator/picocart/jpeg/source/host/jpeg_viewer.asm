; Live TSPico JPEG stream -> PicoCart decoder -> ECM or HDMI hidden page.
org 0c000h
run:
    di
    ld (caller_sp),sp
    ld sp,0fff0h
    xor a
    ld (display_saved),a
    ld (opened_dir),a
    ld (opened_file),a
    ld (seen_image),a
    ld (dir_left),a
    ld (result),a
    ld (bulk_active),a
    ld (bulk_backend),a
    ld hl,decode_time
    ld de,decode_time+1
    ld (hl),0
    ld bc,11
    ldir
    out (0f4h),a
    ld a,(101)
    cp 025h
    jp c,live_error
    call live_save
    ld a,1
    ld (display_saved),a
if IMAGE_HDMI
    ld a,050h
    call pv_read
    cp 2
    jp nc,live_error
    ld a,051h
    call pv_read
    cp 2
    jp nc,live_error
    ld a,052h
    call pv_read
    cp 7
    jp nc,live_error
endif
    call disk_cart
    ld hl,hello
    ld de,0b1f8h
    ld bc,8
    ldir
    ld bc,0
hello_wait:
    ld a,(0b100h)
    cp 0c7h
    jr z,hello_ready
    dec bc
    ld a,b
    or c
    jr nz,hello_wait
    jp live_error
hello_ready:
    ld hl,0b128h
    ld de,yield_magic
    ld b,4
hello_yield:
    ld a,(de)
    cp (hl)
    jp nz,live_error
    inc hl
    inc de
    djnz hello_yield
    ld a,(0b111h)
    ld (request),a
    ld hl,compiled_sp
    ld (0b116h),hl
    ld a,IMAGE_FORMAT
    ld (0b118h),a
    xor a
    ld (0b119h),a
    ld a,192
    ld (0b11ah),a
    ld a,11
    call command
    jp c,live_error
    ld hl,0b180h
    ld de,0b181h
    ld (hl),0
    ld bc,63
    ldir
    ld hl,64
    ld (0b114h),hl
    ld a,12
    call command
    jp c,live_error
    ld a,5
    call packet_op
    jp c,live_error
    ld hl,0b130h
    ld de,jpeg_magic
    ld b,4
check_service:
    ld a,(de)
    cp (hl)
    jp nz,live_error
    inc hl
    inc de
    djnz check_service
open_directory:
    call disk_home
    ; A selected literal filename needs no second directory enumeration.
    ld a,(control)
    cp 2
    jr z,single_literal_check
    cp 3
    jr nz,open_directory_channel
single_literal_check:
    ld hl,directory+2
    ld a,(hl)
    or a
    jr z,open_directory_channel
single_literal_scan:
    ld a,(hl)
    or a
    jr z,single_literal_open
    cp '*'
    jr z,open_directory_channel
    cp '?'
    jr z,open_directory_channel
    inc hl
    jr single_literal_scan
single_literal_open:
    ld hl,directory+2
    ld de,filename
    call str_copy
    jp open_jpeg_name
open_directory_channel:
    ld hl,directory
    ld de,mode_r
    ld a,201
    call f_open
    jp c,disk_error
    ld a,1
    ld (opened_dir),a
next_name:
    ld hl,filename
    ld (name_ptr),hl
    xor a
    ld (name_length),a
name_loop:
    call dir_byte
    jp c,disk_error
    ld a,b
    or a
    jr z,directory_end
    ld a,c
    cp 13
    jr z,have_name
    ld hl,name_length
    inc (hl)
    ld a,(hl)
    cp 191
    jp nc,disk_error
    ld hl,(name_ptr)
    ld (hl),c
    inc hl
    ld (name_ptr),hl
    jr name_loop
have_name:
    ld hl,(name_ptr)
    ld (hl),0
    ld a,(name_length)
    or a
    jr z,next_name
    dec hl
    ld a,(hl)
    cp '/'
    jr z,next_name
open_jpeg_name:
    call disk_cart
    ld hl,settings
    ld de,08004h
    ld bc,4
    ldir
    ld hl,4
    ld (08002h),hl
    ld hl,8
    ld (0b114h),hl
    ld a,1
    ld (08001h),a
    ld a,29
    call command
    jp c,live_error
    call disk_home
    ld a,(channel_only)
    or a
    jr nz,open_channel_fallback
    call bulk_open
    jr c,open_channel_fallback
    ld a,1
    ld (bulk_backend),a
    jr read_jpeg
open_channel_fallback:
    call bulk_abort
    jp c,disk_error
    call tpi_reset
    jp c,disk_error
    xor a
    ld (bulk_backend),a
    ld hl,filename
    ld de,mode_rb
    ld a,202
    call f_open
    jp c,disk_error
    ld a,1
    ld (opened_file),a
read_jpeg:
    call space
    jp z,live_done
    call disk_home
    ld a,(bulk_backend)
    or a
    jr z,read_channel_chunk
    call bulk_read
    jr read_chunk_ready
read_channel_chunk:
    ld a,202
    ld b,255
    ld hl,JPEG_BUFFER
    call f_read
read_chunk_ready:
    jp c,disk_error
    ld (chunk_bytes),bc
    call disk_cart
    ld hl,JPEG_BUFFER
    ld de,08004h
    ld bc,(chunk_bytes)
    ld a,b
    or c
    jr z,empty_chunk
    ldir
empty_chunk:
    ld hl,(chunk_bytes)
    ld (08002h),hl
    ld de,4
    add hl,de
    ld (0b114h),hl
    ld a,2
    ld (08001h),a
    ld a,29
    call command
    jp c,live_error
    ld a,(0b134h)
    or a
    jp nz,jpeg_error
    ld a,(0b135h)
    cp 1
    jr z,read_jpeg
    cp 2
    jp nz,live_error
    call disk_home
    ld a,(bulk_backend)
    or a
    jr z,close_channel_file
    call bulk_drain
    jp c,disk_error
    jr jpeg_file_closed
close_channel_file:
    ld a,202
    call f_close
    jp c,disk_error
    xor a
    ld (opened_file),a
jpeg_file_closed:
    call disk_cart
    ld a,3
    call packet_op
    jp c,live_error
    ld a,(0b134h)
    or a
    jp nz,jpeg_error
    ; Conversion has finished while the previous photograph remains visible.
    ld hl,0b138h
    ld de,decode_time
    ld bc,8
    ldir
    ld a,9
    call packet_op
    jp c,live_error
    ld hl,0b138h
    ld de,prepare_time
    ld bc,4
    ldir
wait_deadline:
    ld a,(seen_image)
    or a
    jr z,show_image
    call space
    jp z,live_done
    ld a,(control)
    cp 1
    jr z,show_image
    ld a,6
    call packet_op
    jp c,live_error
    ld a,(0b13ah)
    or a
    jr nz,show_image
    ld hl,(0b138h)
    ld de,8000
    or a
    sbc hl,de
    jr c,wait_deadline
show_image:
    ld a,(seen_image)
    or a
    call z,live_activate
if IMAGE_HDMI
    ld e,0
    ld a,053h
    call pv_write
    ld a,(write_page)
    ld e,a
    ld a,051h
    call pv_write
    xor a
    ld (band_index),a
next_band:
    ld a,(band_index)
    ld (08004h),a
    ld hl,compiled_sp
    ld (08005h),hl
    ld hl,3
    ld (08002h),hl
    ld hl,7
    ld (0b114h),hl
    ld a,8
    ld (08001h),a
    ld a,29
    call command
    jp c,live_error
else
    ld a,4
    call packet_op
    jp c,live_error
endif
    xor a
    call packet_op
    jp c,live_error
    ld a,3
    call command
    jp c,live_error
if IMAGE_HDMI
    ld a,(band_index)
    ld b,0
band_segment:
    inc b
    sub 3
    jr nc,band_segment
    ld e,b
    ld a,052h
    call pv_write
else
if IMAGE_ULA
    call upload_palette
endif
endif
    ld (compiled_sp),sp
if IMAGE_HDMI
    jp 08000h
else
    ld a,033h
    out (0f4h),a
    jp 0
endif
compiled_sp: dw 0
compiled_return:
    ld a,030h
    out (0f4h),a
if IMAGE_HDMI
    ld hl,band_index
    inc (hl)
    ld a,(hl)
    cp 18
    jp nz,next_band
    call wait_sync
    jp c,live_error
    ld a,(write_page)
    ld e,a
    ld a,050h
    call pv_write
    call wait_sync
    jp c,live_error
    ld a,(write_page)
    xor 1
    ld (write_page),a
endif
    ld a,7
    call packet_op
    jp c,live_error
    ld a,1
    ld (seen_image),a
    ld a,(control)
    cp 2
    jp z,single_key
    cp 3
    jp z,single_key
    call disk_home
    jp next_name
directory_end:
    ld a,201
    call f_close
    jp c,disk_error
    xor a
    ld (opened_dir),a
    ld a,(seen_image)
    or a
    jp z,disk_error
    jp open_directory
single_key:
    xor a
    in a,(0feh)
    and 31
    cp 31
    jr nz,single_key
    ld a,(control)
    cp 3
    jp z,single_timed
key_loop:
    xor a
    in a,(0feh)
    and 31
    cp 31
    jr z,key_loop
    jr live_done
single_timed:
    xor a
    in a,(0feh)
    and 31
    cp 31
    jr nz,live_done
    ld a,6
    call packet_op
    jp c,live_error
    ld hl,(0b13ah)
    ld de,(single_delay_ms+2)
    or a
    sbc hl,de
    jr c,single_timed
    jr nz,live_done
    ld hl,(0b138h)
    ld de,(single_delay_ms)
    or a
    sbc hl,de
    jr c,single_timed
live_done:
    xor a
    jr live_exit
disk_error:
    ld a,20
    jr live_exit
live_error:
    ld a,21
    jr live_exit
jpeg_error:
    add a,128
live_exit:
    ld (result),a
    call disk_home
    call bulk_abort
    ld a,(opened_file)
    or a
    jr z,close_dir
    ld a,202
    call f_close
close_dir:
    ld a,(opened_dir)
    or a
    jr z,close_ready
    ld a,201
    call f_close
close_ready:
    ld a,(display_saved)
    or a
    jp nz,live_restore
    call release_cart
    ld sp,(caller_sp)
    ld bc,21
    ei
    ret
disk_home:
    ld a,01fh
    out (0fdh),a
    ld a,0a5h
    out (0fch),a
    defs 8,0
    xor a
    out (0f4h),a
    ret
disk_cart:
    ld a,01fh
    out (0fdh),a
    xor a
    out (0fch),a
    defs 8,0
    ld a,030h
    out (0f4h),a
    ret
release_cart:
    ld a,01fh
    out (0fdh),a
    xor a
    out (0fch),a
    defs 8,0
    out (0f4h),a
    ret
dir_byte:
    ld a,(dir_left)
    or a
    jr nz,dir_take
    ld a,201
    ld b,255
    ld hl,dir_buffer
    call f_read
    ret c
    ld a,c
    or a
    ret z ; B=0 signals EOF
    ld (dir_left),a
    ld hl,dir_buffer
    ld (dir_ptr),hl
dir_take:
    ld hl,(dir_ptr)
    ld c,(hl)
    inc hl
    ld (dir_ptr),hl
    ld hl,dir_left
    dec (hl)
    ld b,1
    or a
    ret
hello: db 'MBSTART!'
yield_magic: db 'YLD1'
jpeg_magic: db 'JPG1'
settings: db IMAGE_COLOUR,60,70,60
directory: db 'd:*.jpg',0
    defs 186
request: db 0
last_pc_error: db 0
opened_dir: db 0
opened_file: db 0
display_saved: db 0
seen_image: db 0
dir_left: db 0
dir_ptr: dw 0
name_ptr: dw 0
name_length: db 0
chunk_bytes: dw 0
bulk_backend: db 0
channel_only: db 0
decode_time: defs 4
convert_time: defs 4
prepare_time: defs 4
band_index: db 0
filename: defs 192
dir_buffer: defs 255
file_buffer: defs 255

single_delay_ms: db 040h,01fh,0,0
