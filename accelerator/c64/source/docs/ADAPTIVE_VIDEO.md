# Automatic C64 multicolor presentation

Auto starts in PicoVideo mode 7 for the BASIC screen. After each emulated
frame, it checks the VIC-II multicolor and display-enable registers and
the actual 320x200 framebuffer, including sprite and raster effects.

Four consecutive frames with paired horizontal pixels and at most four
colors switch to PicoVideo mode 3: 256x192, packed 2bpp, with four global
GGGRRRBB palette entries selected from the C64 palette. A fifth color or
fine horizontal detail immediately returns to mode 7. The check includes
all 200 source rows, so changing Fit/Viewport does not alter eligibility.
Smart Fit first trims eight uniform background rows from the top/bottom
when available, preferring four at each edge. BASIC therefore uses intact
glyph rows instead of losing one inside the header digits. If there are
not enough blank edge rows, full-frame resampling remains in use. Manual
Viewport remains an explicit 192-line crop. The physical PicoVideo border
and its 192-line active timing are unchanged. Horizontal 320-to-512 scaling
still repeats pixels unevenly; a native 320x200 mode would need new video
firmware for pixel-exact presentation.
Palette matching uses the existing C64 RGB values quantized to the VGA
hardware's three green, three red and two blue bits. This approximates
the analog C64 colors; it does not add shades the hardware cannot output.
The border follows VIC $D020 through the custom ULA+ border entry in both
modes. Original host palettes are restored on exit.

PicoVideo quad color provides four colors across the whole screen. C64
multicolor text/bitmap modes can choose different colors in each cell and
therefore use more than four colors across a screen. Setting VIC $D016's
multicolor bit alone is not sufficient to select quad color. Mixed hires
characters or sprites also require care. The framebuffer checks avoid
forcing these scenes into a single four-color palette.

Caps Shift + Symbol Shift + M selects a manual mode and disables following
the guest. Manual mode 3 still selects the four most frequent colors and
maps additional C64 colors to their nearest selected color. Caps Shift +
Symbol Shift + A returns to Auto. C64V7 remains a forced-mode-7 diagnostic.
The joystick default remains right socket to C64 port 2.

Mode-3 conversion now builds a 16-entry color mapping once per frame rather
than calculating RGB distances for every output pixel. Selected palette
entries use a stable C64 index order, so frequency changes alone do not
reassign pixel indices. The existing dirty PUSH compiler transfers changed
words in the two linear 6144-byte planes. Mode 7 also needs its 1536-byte
attribute planes; actual transfer time depends on which words changed.
Neither a mode-3 speedup nor physical display transitions are hardware
measurements yet.

Native sanitizer tests verify VIC eligibility, each packed pixel and
GGGRRRBB palette entry for a four-color scene, index stability, and fallback
for a fifth color, fine detail and non-multicolor display. The assembled
Z80 test verifies the four-frame entry delay, immediate exit, manual/Auto
controls, quad and border writes, and no-PicoVideo fallback. The complete
ARM/Z80 model checks modes 7/3/9/2/6 and exact host palette/AY restoration.

Install the matching DCK, APC and /C64/C64CORE.DAT together. This changes
the emulator/client only and requires no PicoVideo firmware modification.
