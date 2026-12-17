"""Generate a marked SRAM specialization; leave upstream sources untouched."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
out = ROOT / 'build/core'
out.mkdir(parents=True, exist_ok=True)
base = ROOT / 'third_party/chips'

def replace(s, a, b):
    assert s.count(a) == 1, a
    return s.replace(a, b)

s = (base / 'chips/m6569.h').read_text()
s = replace(s, '#define M6569_FRAMEBUFFER_WIDTH (M6569_HTOTAL * M6569_PIXELS_PER_TICK)', '#define M6569_FRAMEBUFFER_WIDTH (320)')
s = replace(s, '#define M6569_FRAMEBUFFER_HEIGHT (M6569_VTOTAL)', '#define M6569_FRAMEBUFFER_HEIGHT (200)')
s = replace(s, '#define M6569_FRAMEBUFFER_SIZE_BYTES (M6569_FRAMEBUFFER_WIDTH * M6569_FRAMEBUFFER_HEIGHT)', '#define M6569_FRAMEBUFFER_SIZE_BYTES (320 * 200 / 2)')
a = s.index('    //--- decode pixels into framebuffer')
b = s.index('    vic->rs.vc =', a)
s = s[:a] + '''    // C64Emu2068 alteration: active area only, packed C64 colour indices.
    // Debug raster visualization is deliberately unavailable in this build.
    if ((vic->crt.x >= vic->crt.vis_x0) && (vic->crt.x < vic->crt.vis_x1) &&
        (vic->crt.y >= vic->crt.vis_y0) && (vic->crt.y < vic->crt.vis_y1)) {
        uint8_t pixels[8];
        _m6569_decode_pixels(vic, g_data, pixels);
        size_t at = (vic->crt.y - vic->crt.vis_y0) * 160 + (vic->crt.x - vic->crt.vis_x0) * 4;
        for (unsigned i=0;i<4;i++) vic->crt.fb[at+i] = (pixels[i*2]&15) | ((pixels[i*2+1]&15)<<4);
    }
''' + s[b:]
(out / 'm6569.h').write_text('// Altered by C64Emu2068 tools/prepare_core.py\n' + s)
s = (base / 'systems/c64.h').read_text()
for a,b in [('_C64_SCREEN_WIDTH (392)', '_C64_SCREEN_WIDTH (320)'), ('_C64_SCREEN_HEIGHT (272)', '_C64_SCREEN_HEIGHT (200)'), ('_C64_SCREEN_X (64)', '_C64_SCREEN_X (96)'), ('_C64_SCREEN_Y (24)', '_C64_SCREEN_Y (60)'), ('C64_MAX_AUDIO_SAMPLES (1024)', 'C64_MAX_AUDIO_SAMPLES (128)'), ('alignas(64) uint8_t fb', 'alignas(8) uint8_t fb')]:
    s = replace(s,a,b)
# ROMs are read directly into sys before init. Preserve them across init.
s = replace(s, '    memset(sys, 0, sizeof(c64_t));', '''    memset(sys, 0, offsetof(c64_t, rom_char));
    memset((uint8_t*)sys + offsetof(c64_t, fb), 0, sizeof(*sys)-offsetof(c64_t, fb));''')
# The optional drive CPU and datassette are not part of this small build.
# Remove whole balanced if blocks, not chip emulation paths.
for marker in ['if (desc->c1530_enabled)', 'if (desc->c1541_enabled)', 'if (sys->c1530.valid)', 'if (sys->c1541.valid)']:
    while marker in s:
        a=s.index(marker); start=s.index('{',a); depth=1; end=start+1
        while depth:
            depth += (s[end]=='{')-(s[end]=='}'); end+=1
        s=s[:a]+s[end:]
s = s.replace('    c1530_t c1530;      // optional datassette', '')
s = s.replace('    c1541_t c1541;      // optional floppy drive', '')
# Remove unused media API and snapshot functions which refer to omitted state.
a=s.index('bool c64_insert_tape(' , s.index('#ifdef CHIPS_IMPL'))
b=s.index('chips_display_info_t c64_display_info(',a)
s=s[:a]+s[b:]
a=s.index('uint32_t c64_save_snapshot(',s.index('#ifdef CHIPS_IMPL'))
b=s.index('#endif', a)
s=s[:a]+s[b:]
(out / 'c64.h').write_text('// Altered by C64Emu2068 tools/prepare_core.py\n' + s)
