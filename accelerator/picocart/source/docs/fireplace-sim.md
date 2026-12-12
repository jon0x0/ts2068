# Fireplace Sim v0.9

Pixel fire for TS2068, RP2350 PicoCart runtime v2.1 and compatible ULA+ ECM video.
The fire simulation is original. The original-castle scene contains a digitization of the user-supplied photograph; the generated castle and other artwork are procedural.

## v0.9 update — menu auto-hide fix (12 December 2026)

The refreshed v0.9 files clear the complete menu strip, including the rightmost
scene-name character, when it hides. The ARM module reserves all 32 columns of
scanlines 176–190, and the Z80 client explicitly clears their bitmap and colour
planes on the hide transition. Steady hidden frames do not repeat that clear.
Replace both DCK and APC, or use the refreshed TAP. Runtime v2.1 needs no reflash.
Native rendering and actual Z80 execution verify the clearing; confirmation on
physical hardware is still pending. The release remains v0.9.

## Installation

Copy Fireplace Sim.dck and Fireplace Sim.apc together to PICOCART and launch the DCK.
Replace BOTH files for this release. No new UF2 is required. The TAP alternative
uploads the accelerator and runs the matching Fire-specific Z80 client.
Physical-board operation and sustained frame rate remain unverified.

## Controls

| Key | Command |
| --- | --- |
| Q | Select the previous parameter (wraps) |
| A | Select the next parameter (wraps) |
| O | Decrease the selected value, or choose the previous scene |
| P | Increase the selected value, or choose the next scene |
| Space | Stoke the fire and throw embers without revealing the controls |
| S | Cycle Sound off → Ember pops → Crackle + pops → Off |
| H | Exit the cartridge client and return to BASIC standby |

Tap Q/A to choose a parameter. Hold O/P for numeric changes; tap and release
O/P for each scene change. The six bars are Draft, Fuel, Air, Turbulence,
Speed and Scene. The selected label, value and bars hide after three seconds.
Native joystick directions/fire provide the same operations. H applies to
the cartridge client, not the ARM/Z80 browser simulator.

### Parameters

| Parameter | Range / options |
| --- | --- |
| Draft | −2.00 to +2.00 |
| Fuel | 0.00 to 2.00 |
| Air / burn rate | 0.00 to 2.00 |
| Turbulence | 0.00 to 8.00 |
| Dynamics speed | 0.50× to 4.00× |
| Scene | Standard → Original castle → Generated castle → Stone with snow → Festive |
The bars follow this order. Q/A selects a parameter and O/P adjusts it;
select Scene and tap O/P to cycle surrounds. Dynamics speed changes fire
behavior rather than display fps; snow keeps its own timebase.

SCENE cycles Standard -> Original-image castle -> Generated castle -> Stone fireplace with snow -> Festive -> Standard. Standard (decorations off) is the startup default. Tap P/O to cycle forward/backward; holding does not repeat.
Stone has a textured gray surround and a wider snowy window. Festive has a
fine-pixel garland, rounded mirrored stockings, a tree, gifts and a snow window.

Defaults: draft +0.50, fuel 1.00, air 1.00, turbulence 4.00 and SPEED 2.00. SPEED ranges from 0.50 to 4.00. It changes the physical timestep and source timing,
not display fps or the number of simulation steps. Snow keeps its own timebase.
S cycles Sound off -> Ember pops -> Crackle + pops -> Off. Sound starts off.
AY channel C supplies self-terminating noise-envelope pops; crackle adds a soft,
irregular noise bed on B. AY registers and joystick I/O direction restore on exit.
The border is black.

The six bars are ordered Draft, Fuel, Air, Turbulence, Speed and Scene; the
selected bar is marked. Draft starts selected. Values range from −2 to +2 for
draft, 0–2 for fuel/air, 0–8 for turbulence and 0.5–4× for speed. Q/A selection
and O/P adjustments reveal the label, current value and bars for three seconds.
S shows the sound-mode message for about 2.5 seconds. Space does not reveal it.
H is a cartridge-client exit, not a browser simulator command.

For the combined ARM/Z80 simulator's browser buttons, arrow-key mappings,
gamepad support and timing readouts, see [keyboard and browser interface](accelerator-simulator.md#keyboard-and-browser-interface).

## Desktop preview

Build with wsl bash tools/build_fire.sh. Fresh trees need the standard loader
build first (tools/build_loaders.sh and the existing Pasmo toolchain).
Run python tools/fire_preview.py and open http://127.0.0.1:8070/.
Windows uses build/fire-preview.exe when available, otherwise a WSL helper.
The preview runs the same C source and decodes actual ECM pixels. Its synthetic
audio approximates the AY effects. Audio starts only after clicking Sound or S.
Desktop timing does not predict RP2350 timing.

The page provides Draft, Fuel, Air, Turbulence and Dynamics speed sliders;
Scene cycles the five surrounds; Stoke / Space triggers an ember burst;
Pause / Resume freezes or resumes the simulation; Sound / S cycles the three
sound modes. Space and S are the desktop keyboard shortcuts. Q/A/O/P and
arrow keys are not connected on this page; use its sliders and buttons instead.
The page controls stay visible while the in-picture overlay hides. The combined
ARM/Z80 simulator on port 8069 uses the cartridge-style keys and bars, plus
Start / Stop, and does not synthesize AY sound.

## Rendering and simulation

An 80x64 heat/fuel/velocity field uses fixed 30 Hz integration, bilinear
semi-Lagrangian advection, buoyancy, bounded vorticity confinement and evolving
eddies. Interpolation weights are shared across all four advected fields.
The model omits pressure projection and chemically accurate smoke/combustion.

The plain fire is reconstructed into a 192x168 region of the 256x192 bitmap.
The stone scene maps it into a 144x126 opening. The two castle scenes use their own traced/rounded openings. Heat is quantized once per grid
cell; output reconstruction uses integer interpolation. Top/side fades avoid
hard simulation-window cutoffs. ECM retains two endpoints per 8x1 cell; stable
bitmap dithering provides finer spatial coverage without more transfer bytes.

Decorative palette slots 5-7 and 12-15 are excluded from heat fitting. Scene
changes publish their palette with their frame. Decorations fit the intended
colour of each individual pixel instead of recolouring all shapes in a cell.
Entry 8 is true black, used by BORDER 0 and invisible event metadata.

Snow has 32 independent particles with randomized positions, fall speeds, depth
and wind drift. Its RNG is separate from the fire. Flakes keep constant
brightness: near flakes occupy two pixels, distant flakes one. A fixed black
and white window palette avoids temporal colour-fit flicker.

## Interface and checks

Absolute input packet: F1, draft (0-200, centre 100), fuel (0-200), air (0-200),
turbulence (0-200), pause (0/1), scene (0 Standard / 1 Original / 2 Generated / 3 Stone / 4 Festive), speed percent low byte, optional high byte. The 9-byte form supports 50-400; the legacy 8-byte form remains accepted. Zero speed preserves the current speed. Key bits 0-4 retain the standard
controls; bit 5 carries S. Invisible bitmap offset 6141 carries overlay visibility; offsets 6142/6143 carry sound mode
and ember sequence, consumed by the Z80 only after drawing their frame.

Tests cover deterministic replay, bounded numerical state, extreme controls,
fuel extinction, speed scaling, scene order/default, fine stone bitmap detail,
random snow, snow independence from fire speed and fixed snow palette. ASan and
UBSan pass (the WSL sanitizer executable uses -no-pie to avoid startup faults).
ARM instruction tests execute all scenes and verify exact Z80 display copies.
Z80/AY tests check keyboard, pop decay, crackle muting and register restoration.
Real-ROM tests cover cartridge startup and return to BASIC.

The runtime remains pipelined rather than video-synchronized. Optional scenes
add rendering cost. Integration is bounded to 120 ms per request; sufficiently
slow requests can slow simulated time. Hardware timing/bus testing is pending.

The photo compiler is tools/digitize_castle.py; it reads references/castle-fireplace-original.png and emits modules/castle_photo.inc. The opening trace is included in the module. The full-resolution pixels live in modules/castle_photo.ecm and the DCK cartridge image, and are checked by a test hash. No invented stone texture replaces those pixels. The size-optimized module keeps the simulation step explicitly optimized at O2.

The original photo now uses true neutral ULA+ gray entries 0x00, 0x6D, 0xB6 and 0xFF (0, 109, 182, 255). Stable error diffusion retains intermediate luminance in the digitized stone. The preview expands blue 00/01/10/11 to 3-bit 0/3/5/7, matching the ULA+ specification, rather than treating it as a linear two-bit channel. Native palette assertions and a decoded-photo RGB check confirm neutral gray. Specification: https://sinclair.wiki.zxnet.co.uk/wiki/ULAplus#GRB_palette_entries

## Native-resolution cartridge photo storage

Version 0.8 removes the 128x88 enlargement. The photo compiler fits the original 256x176 luminance samples into real ECM bitmap/attribute bytes, using a stable one-pixel dither and neutral ULA+ grays. The generated castle remains a separate option.

The DCK embeds the 12288-byte photo in ROM spans 8C00-B0FF and B400-BEFF, preserving the mailbox and MBPC signature. At cartridge startup the Z80 copies it to HOME RAM 8000-AFFF. Selecting the original castle briefly drains the render pipeline, transfers 256 bounded 48-byte input packets, publishes the completed photo frame, and resumes pipelining. Native code reuses its existing frame buffer and caches the walls; the photo is not stored in accelerator module RAM. The TAP loads the same background after ECM workspace preparation.

The native desktop helper reads the identical ECM asset and supplies the same packet sequence. Tests cover exact ROM-to-HOME copying, every Z80 upload packet, palette refresh, pipeline restart, native frame CRC, and exact ARM-generated Z80 output. Physical hardware performance remains unmeasured.

The original-photo castle now has a smooth native-pixel elliptical arch and straight vertical jambs. Partial edge cells retain the original stone bitmap outside the opening, avoiding eight-pixel steps as the flames animate.
