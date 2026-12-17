# Mode-7 update coherence and alternate PCM sound

The default C64AY SID-guided AY synthesis is unchanged. Its mapper, pitch,
envelope and waveform compensation remain as before. The S shortcut still
cycles AY -> mute -> PCM/DAC -> AY.

## Sprite/color flashes

The former client sent an entire mode-7 bitmap before starting its
attribute transfer. A new colored sprite mask could therefore be shown
using the old blank cell's white paper color until a later PUSH job.
The renderer also allowed ink/paper roles to swap as coverage changed.

Mode-7 shape 17 now includes both bitmap and attributes. The compiler
groups four neighboring cells across both planes, never splitting their
changed bitmap words and attribute words between executable PUSH pages.
The Z80 no longer starts a separate attribute pass. Color pairs have a
stable C64-index ordering. Unchanged source character rows and words are
skipped; acknowledged history includes the matching attributes.

This removes long mailbox/ARM pauses with a mismatched mask and palette.
It is not a full-frame atomic swap: PicoVideo scans while the Z80 writes,
so raster tearing inside a page remains possible without video buffering.
Mode 7 still has two colors per tile; it does not become a full C64
multicolor framebuffer.

Native tests execute every generated page and assert each four-cell group
is wholly old or wholly new at every page boundary. They cover moving,
recoloring and erasing synthetic sprites. A private in-memory BASIC
branch jumps the Christmas demo to its Rudolph scene; 200 rendered frames
starting there pass the same checks. The supplied disk file is unmodified.

## Alternate PCM/DAC

The old one-channel logarithmic AY quantizer could turn a quiet waveform
into one constant volume code. For example, signed samples -72 and 328
(a +/-200 waveform around the renderer's 6581 bias) both became level 11.
That loses the tone, leaving mode/block transition clicks.

Only the alternate PCM path now applies a fixed-point DC blocker and 4x
gain (12 dB) before quantization, with bounded clipping. Silence remains
a steady DAC level rather than an idle dither tone. PCM playback explicitly
disables AY tone/noise gates while preserving joystick-port direction.
The default autonomous AY generator does not use this PCM conditioning.

Native tests verify quiet-tone variation, clipping and unchanged default
AY register snapshots. The ARM/Z80 test selects AY -> mute -> PCM using
the real keyboard shortcut, loads the original AYTEST.PRG and measures
steady volume-register transitions after startup, excluding initial pops.
This verifies a changing waveform, not physical analog sound quality.
PCM remains coarse and block-played, with gaps caused by graphics transfers.
Default AY playback remains the preferred mode.

Install the matching DCK/APC and C64/C64CORE.DAT together. No new PicoCart
or PicoVideo firmware is required for these emulator changes.
