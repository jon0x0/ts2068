# VU-3D-PicoCartAccel v0.14

This release adds standard ECM as a separate mode, including on machines
without ULA+. It retains the fix for white/glitched shading when a colour is changed on the newer
CPU Fast runtime, adds detected PicoVideo Mode 9, and gives camera distance and
magnification small steps once per keypress. Holding the cursor keys still
rotates continuously.

Replace **both** `VU-3D-PicoCartAccel.dck` and `VU-3D-PicoCartAccel.apc`.
Use your existing general-purpose PicoCart firmware. Mode 9 uses the raw-frame
publication supported by **CPU Fast runtime v2.10**; no VU-3D renderer is added
to that firmware. The earlier v2.1 runtime remains usable for ECM and native
highres. The release does not bundle an older UF2 or require a reflash if you
already use a compatible current runtime.

Mode 9 additionally requires compatible PicoVideo HDMI / OpenSpand HDMI video
firmware, or a VGA PicoVideo build implementing Mode 9. The video board and
PicoCart have separate firmware. Detection uses reversible register readback,
not a firmware version string. Unsupported Mode 9 falls back to the supported ECM variant. Without ULA+,
the isolated viewer offers standard ECM and native highres; the original
Picture view also retains normal-display Gouraud.

## From the editor to the red shaded view

1. Load/display the model, then press **P** for Picture.
2. The original **S**, **A**, **R** sequence selects Shade, Above, Right lighting
   and enters the enhanced viewer when supported. Alternatively press **G**
   from Picture, then **S** for surfaces.
3. Press **C** twice for gray → green → **red**. **I**, then **0–7**, selects
   any original Spectrum tint; Q cancels the tint prompt.
4. Press **B** to toggle Gouraud. **GOU1** is smooth vertex lighting;
   **GOU0** is flat lighting. This changes the old enhanced-viewer V binding.
5. Press **V** to cycle **ECM STD → ECM ULA+ → 512×192 highres → Mode 9 → ECM STD**, including
   only supported modes. Entry starts in ECM ULA+ if available, otherwise ECM STD. **H** remains an ECM/native-highres shortcut.
6. Hold **5/6/7/8** to rotate left/down/up/right. CAPS SHIFT gives finer
   rotation. **M/R** magnify/reduce; **N/F** move near/far. Those four camera
   keys move by 4 units per press, or 1 with CAPS SHIFT, and wait for release.
7. **Q** returns to Picture; Q again returns to the editor.

Use **W** for wireframe, **Y** for hidden lines, **S** for surfaces and **A**
for line antialiasing. Colour changes stay in Mode 9 while it is selected.
Both highres modes retain native 64-column help and live numeric text.

Keys remain context-sensitive: in the original Picture screen, **V selects
Gouraud**, C opens its original colour prompts, H selects hidden lines and S
opens the original light prompts. **V cycles video modes only in the enhanced
viewer**; B controls Gouraud there.

## Standard ECM versus ECM ULA+

**ECM STD** is native 256×192 Extended Colour Mode, with ULA+ disabled.
It uses ordinary ink/paper attributes per 8×1 cell. Shading and Gouraud
lighting are represented by dithering in the selected standard ink on black.
Gray, green and red choices remain on C, and I selects an arbitrary tint.
FLASH and BRIGHT are clear in its viewport attributes.

**ECM ULA+** is a separate entry. It uses palette ramps with four gray or
eight colour levels, plus dithering. Standard ECM and native 512×192 highres
work on an original TS2068; ULA+ ECM and Mode 9 are optional detected additions.
The 32-column header explicitly identifies ECM STD or ECM ULA+. Both 512-pixel
modes retain 64-column text. The plain-mode path issues no ULA+ register writes
on a machine without that hardware.

## Colour refresh fix

The old viewer initialized DF2 attributes to C7 for white help text when a
palette/video mode changed. Newer firmware retains the bitmap/attribute delta
history across ordinary display configuration calls. Its next PUSH stream
could skip bytes that matched its old frame, leaving C7 in the actual screen
instead. This produces white areas and mixed old/new patterns while the help
text remains intact, matching the reported hardware photograph.

The viewer now explicitly ends that cached stream before rebuilding a cleared
plane on a current runtime. Normal rotation continues using delta transfers.
It also owns/restores supported mirrored-write and memory-window registers so
an earlier video application cannot redirect its display writes.

The compatibility harness uses the current general-purpose bitmap compiler
unchanged and checks both display planes against the rendered output after
each update. Native, ARM-runtime and Z80 integration evidence is included.
The hardware photograph established the reported failure; the new build still
needs a physical-board confirmation of its fix and Mode 9 output.

## Mode 9 shading and transfers

Mode 9 stores **512×192 independently coloured GGGRRRBB pixels**, using the
video board's 256-colour space. The renderer samples all 512 columns and uses
perspective-correct Gouraud lighting with fixed spatial channel dithering.
It is no longer restricted to two palette endpoints in an ECM 8×1 cell.
This does not mean 256 shades of gray or 256 shades of pure red: red/green have
3 bits each and blue has 2; dithering smooths the steps between them.

Each completed snapshot is sent to the hidden video page. On HDMI, positively
detected memory-window support permits generated PUSH strips into the HOME
ROM window. Otherwise generated pixel-port writes use E0–E3. Both routes
cross the TS2068 bus; neither is DMA from the PicoCart to the video board.
The page is selected for display only after all packets are finished.

Per-page hashes of 16×2 tiles avoid uploading unchanged areas. The image stays
frozen across continuation packets, including its native 64-column chrome.
The existing module memory allowance is retained by sharing the normal depth
allocation with a full direct-colour frame, a 32-row depth band and two pages
of tile hashes. The APC is 10,064 bytes with 197,072 bytes of module RAM.

Pixel-port writes can also reach the Timex's even-port border/beeper decoder;
the client restores FE after the transfer. The HDMI memory-window route avoids
that pixel-port traffic. Physical bus timing, scanout latency and sustained
frame rates remain unmeasured. Mode 9 quality and transfer cost differ from
ECM; it should not be assumed to be the fastest mode.

## Memory and compatibility

The original model ends at C832. The isolated viewer begins at C900 and is
bounded below DB00. Its source is kept in DOCK EC00, separately from the
bootstrap bridge and all generated output streams. The original HOME
6000–77FF workspace is saved in writable DOCK 4000–57FF during enhanced views.

| HOME region | Use |
| --- | --- |
| C900–DAFF | Viewer code/data, with a build bound below DB00 |
| DB00–DBFF | Compact numeric-footer stage |
| DC00–DCFF | Original formatter's footer template |
| DD00–DD3F | Saved palette |
| DF90 downward | Private viewer stack, below original DFA7 globals |

Footer formatting redirects the glyph writer into the compact stage before
publishing complete rows. It never constructs ordinary-width digits directly
in the visible highres display. Q restores the saved workspace, palette,
display selection, pages, window, mirror and selector state.

The original cartridge is not modified. Its required SHA-256 remains
`a0610cab84f05ae3dcbbc70c4134bdd5d2caf83ff0270f3c73071a7f15e6826c`.
Original VU-3D remains Psion/Timex software; its cartridge conversion is by
Jon Becker. The new renderer/bridges retain project licensing, with WU-3D
tables and all original rights/notices preserved.

Build with `bash tools/build_vu3d_accel.sh --test` in the existing WSL/Pasmo/
Arm GCC environment. The original finished cartridge must be available at
`../cartridges/VU-3D.dck`. The release includes the changed source, tests,
validated pair and captured outputs. Earlier design notes are retained in
`VU-3D-PicoCartAccel-history.md` and describe their historical bindings.

The integration harness expects TSRun at `../TSRun`. The native compatibility
fixture is an unchanged copy of the CPU Fast bitmap compiler; it is included
under `build/vu3d-current-compiled.inc` in the source snapshot. Actual ARM
integration additionally uses the adjacent QLEmu2068 CPU Fast runtime runner.
