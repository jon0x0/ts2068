from pathlib import Path
p=Path('host/flight.asm');s=p.read_text().replace('ld bc,0\nwait_loop:', 'ld bc,0\n    ld hl,16\nwait_loop:').replace('jr nz,wait_loop\nwait_error:', 'jr nz,wait_loop\n    dec hl\n    ld a,h\n    or l\n    jr nz,wait_loop\nwait_error:');p.write_text(s)
