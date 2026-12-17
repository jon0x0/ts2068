# Experimental SID-guided AY synthesis

Boot `C64AY.DCK` with its matching `C64AY.APC`. The normal C64 pair still
starts with DAC playback; C64V7 starts muted. All three pairs share the same
ARM module and can switch audio at runtime. Hold Caps Shift + Symbol Shift
and tap S to cycle DAC -> AY -> mute -> DAC. Release the chord between taps.

Copy the included `C64/AYTEST.PRG` into the card's `/C64` directory. At BASIC
READY in directory mode, type `LOAD "AYTEST.PRG",8,1` then `RUN`. If a D64
is mounted, use E in the disk menu to return to directory mode first.
It loops an original triangle/saw/pulse/
noise phrase with gate releases. Switch between AY and DAC while it runs.
No C64 ROM or commercial recording is included.

## What this prototype does

The method follows speech2ay's autonomous AY-generator playback model, but
does not port its offline NumPy FFT, autocorrelation or least-squares search.
SID already supplies each voice's pitch. `src/frodo/sid_ay.inc` uses those
pitches, the actual renderer envelopes, master volume and waveform settings
to synthesize three AY tone channels. Saw and triangle use approximate
fundamental-strength compensation; pulse gain depends on duty cycle and
zero/full-width pulses are silent. AY volumes use the existing nonlinear
amplitude table. The strongest active noise voice sets the shared noise
period. Noise pitch is a coarse approximation.

The output is currently one snapshot per emulated PAL frame (50.125 Hz),
not the proposed 100-Hz fitter. It has no independent wall-clock audio
scheduler: a slow guest frame lengthens the AY hold interval. The generators
continue between snapshots, removing the Z80 DAC delay loop. Pitch is stable
between updates, while envelope/rhythm timing still follows emulator speed.
SID PCM rendering continues internally, retaining its state and readbacks
and allowing immediate return to DAC. It has not been optimized away.
The alternate DAC path now removes DC and boosts quiet PCM before its AY
volume quantizer; default AY synthesis is unaffected. See
[sprite and PCM changes](SPRITES_AND_PCM.md).

The prototype does not reproduce SID filters, resonance, oscillator sync,
ring modulation, arbitrary combined waveforms or volume-register sampled
speech. Three independent SID noise generators become one AY noise source.
This is an approximation for audition, not an accuracy replacement for DAC.

## Transport and state

Audio PUSH shape 25 input byte 3 selects 0=mute, 1=DAC, 2=AY. AY response
at HOME E000 has count/tag 0x800E followed by 14 register bytes at E002.
This tag cannot be mistaken for the maximum 512-sample DAC block. The client
writes R0-R12, clears R7 bit 6 for joystick input, preserves bit 7, and leaves
R13 (envelope restart) and R14/R15 (joystick ports) untouched. The mapper sets
R13=255 as the speech2ay skip convention, but the current player always skips
it. Mode changes clear staged audio and mute all channels before changing
playback type; exit restores the saved AY state.

This snapshot interface is deliberately separate from a future SID transport
to PicoVideo. A future board-side SID backend should accept ordered raw SID
register writes with C64-cycle timestamps plus reset/clock information. AY
snapshots are already lossy and are not a substitute for that event stream.
No future PicoVideo audio protocol is implemented or assumed here.

## Build and validation

Run the normal WSL `bash tools/build.sh`, then `python3 tools/build_ay.py`
and `python3 tools/build_ay_test.py`. Install the supplied `/C64/C64CORE.DAT`
alongside the chosen DCK/APC pair. The small bootstrap reads and validates
that matching companion runtime. The host LZ4 high-compression encoder
(`liblz4.so.1`, Debian/Ubuntu package `liblz4-1`) is optional; the standard
lossless LZ4 decoder and firmware limits remain unchanged. See CRT_SUPPORT.md.

Native sanitizer tests exercise real emulated SID writes: pitch conversion,
master silence, pulse width, noise routing, TEST silence, release completion
and the tagged register PUSH payload. Full cartridge tests check audio-mode
cycling, joystick-bit preservation, no envelope retriggers, host restoration,
mode switching, BASIC boot and PRINT 2+2.

The full BASIC benchmark models 4.190 guest seconds in 4.131 seconds with AY
playback (101.4% real time); the final BASIC-idle sample is 95.7%. These use
150-MHz ARM and 3.528-MHz Z80 clocks and exclude electrical contention. BASIC
is silent, so this measures transport cost, not subjective sound quality.
The separate AYTEST cartridge run checks nonzero AY tone and noise output.
Physical-board sound quality and game performance remain to be auditioned.
