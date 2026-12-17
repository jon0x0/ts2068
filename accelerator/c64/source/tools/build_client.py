"""Assemble a C64 client from the shared QL display/transport interfaces."""
from pathlib import Path
from build_media_font import build_font
build_font()

colours=[(0,0,0),(255,255,255),(136,0,0),(170,255,238),(204,68,204),(0,204,85),(0,0,170),(238,238,119),(221,136,85),(102,68,0),(255,119,119),(51,51,51),(119,119,119),(170,255,102),(0,136,255),(187,187,187)]
palette=[]
for group in range(4):
    for role in range(2):
        high=(group>>1) if role==0 else (group&1)
        for i in range(8):
            r,g,b=colours[high*8+i];palette.append((g&224)|((r>>3)&28)|(b>>6))
Path('build/c64_palette.inc').write_text('c64_ula_palette: db '+','.join(map(str,palette))+'\n')
Path('build/c64_palette.bin').write_bytes(bytes(palette))

def rep(s,a,b):
    assert s.count(a)==1,a
    return s.replace(a,b)

s=Path('client/view_display.inc').read_text()
# C64 has 200 active rows: Fit or an eight-row vertical viewport range.
s=s.replace('ld a,64\n    jr view_set_top','ld a,8\n    jr view_set_top')
s=s.replace('cp 65','cp 9').replace('ld a,64\nview_set_top','ld a,8\nview_set_top')
s=s.replace('    ld a,25\n    call command','    ld a,28\n    call command')
s=s.replace('    call configure_push','    nop')
# Prefer the fast custom-palette mode. Pixel-port mode 9 remains manual.
a=s.index('view_auto:\n');b=s.index('view_cycle:\n',a)
s=s[:a]+'''view_auto:
    ld a,1
    ld (view_automatic),a
    xor a
    ld (quad_stable),a
    ld a,(mode7_available)
    or a
    ld a,7
    jr nz,view_auto_set
    ld a,2
view_auto_set:
    ld (view_backend),a
    jp view_apply
'''+s[b:]
a=s.index('view_cycle:\n');b=s.index('view_set_backend:\n',a)
s=s[:a]+'''view_cycle:
    xor a
    ld (view_automatic),a
    ld a,(view_backend)
    cp 2
    ld a,6
    jr z,view_set_backend
    ld a,(mode7_available)
    or a
    jr z,view_wrap
    ld a,(view_backend)
    cp 6
    ld a,7
    jr z,view_set_backend
    ld a,(view_backend)
    cp 7
    ld a,3
    jr z,view_set_backend
    ld a,(mode9_available)
    or a
    jr z,view_wrap
    ld a,(view_backend)
    cp 3
    ld a,9
    jr z,view_set_backend
view_wrap:
    ld a,2
'''+s[b:]
seq='    ld (0b181h),a\n    ld a,12\n    call command\n    ld a,9\n    call command\n    call draw_push'
assert s.count(seq)==2
s=s.replace(seq,'    call mp_render')
s=rep(s,'    ld a,17\nview_bitmap_op:','''    ld a,(view_backend)
    cp 3
    ld a,14
    jr z,view_bitmap_op
    ld a,17
view_bitmap_op:''')
# Mode 7 now commits attributes with its bitmap, inside each bounded page.
a=s.index('    ld a,(view_backend)\n    cp 7\n    jr nz,view_render_done',s.index('view_render:'))
b=s.index('view_render_done:',a)
s=s[:a]+'''    ld a,(view_backend)
    cp 3
    call z,quad_palette
'''+s[b:]
s+='''
quad_palette:
    ld a,044h
    ld e,0
    call pv_write
    ld a,047h
    ld bc,0bf3bh
    out (c),a
    ld b,0ffh
    ld hl,0b140h
    ld d,4
quad_palette_loop:
    ld a,(hl)
    out (c),a
    inc hl
    dec d
    jr nz,quad_palette_loop
    ret
'''
Path('build/view_display.inc').write_text(s)
main=Path('client/main.asm').read_text()
main+='\ninclude "build/view_display.inc"\ninclude "video/presenter_client.inc"\ninclude "video/module_presenter_client.inc"\n'
Path('client/client.asm').write_text(main)
