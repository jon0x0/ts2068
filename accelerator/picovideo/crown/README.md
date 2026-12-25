# The Crown 3D — browser release 2.8.2

Release 2.8.2 pins active choices at the top of the right-hand fullscreen rail.
Equipment decisions read Y · Equip / N · Leave, and a newly appearing prompt
returns the rail to its top without resetting scrolling every animation frame.
The choice buttons stay in place during animation so a touch press is not
interrupted by UI refreshes. All regular gameplay and session controls remain
available. The equipment
reveal still precedes the Y/N prompt; selecting Y applies the normal exchange.


Release 2.8.1 updates fullscreen controls: the view occupies the full available
height with no header, footer, metrics or status strip above/below it. The D-pad
is on the left and follows the height of the side-by-side A/F attack row. The
remaining gameplay controls sit below A/F; non-gameplay controls are grouped at
the upper right. The right rail scrolls on compact displays and Game & display
starts collapsed on short screens. A Keyboard guide button opens a modal guide,
pauses play while reading, and restores the prior pause state when closed.


The bare app URL defaults to optimized browser play: O3/LTO WebAssembly,
sector renderer 2, 320×200 INDEX8 and hardware pacing off. Hardware presets
remain deliberate alternatives; the initial worker also uses renderer 2.

Release 2.8 ECM speed update: the native ECM preset selects 128×192 ordered texture
(profile 13), retaining cave exposure and dark gray floor detail without Sierra
error propagation. Profile 12 runs the same converter at full width. Pair fitting
uses the actual indexed palette RGB, with a stable 4×4 threshold pattern; HUD and
covered map pixels are skipped. No extra framebuffer or control RAM is added.
Sierra remains available in profiles 17/18. Hardware FPS tables include the new
moving instruction costs and native PUSH-transfer budget.

Release 2.8 ECM colour update: profiles 12/13 and 17/18 now use the earlier study's
material-separated ramps throughout the dungeon, rather than only in caves.
Cool stone, dark neutral walking surfaces with gray texture, a separate roof ramp and brown timber
prevent the warm source art collapsing to yellow/red/black. Water has blue
body colours, cyan crests and pale glints. Contrast 1.35 / saturation 3.2 and
room-stable cave exposure remain; this is a cached indexed approximation of
the study, not its host-side median-cut image quantizer. Fast ordered shading
and optional Sierra Lite share the colour preparation. Native ECM still has
its standard colours and legal two-colour 8x1 strips. The compact map remains.
Cave glove remapping and palette invalidation also preserve equipment changes.

Release 2.7 publishes the compiled ARM instruction backend, current native ECM
options, supplied bow animation, equipment-driven glove progression and delayed
treasure-name reveal. See the linked implementation article for the exact
emulation boundary and remaining work toward paired hardware.

Sword and bow hands share a brown leather glove identity and colour palette.
Starting Armor +0 gives leather gloves; Armor +1/+2 adds thin steel hand/wrist
plates; Armor +3 or better uses a brighter articulated-steel finish. Leather
finger pads and joints remain free for archery. Glove appearance is derived
from equipped Armor, so saves restore it and exchanging weapons cannot change
it. The bow retains the supplied Archery-Flex poses with renderer-drawn plates.

Treasure names remain hidden while the chest opens and the hand lifts its
contents. Identification appears at the visible close-up (animation age 75),
including the Crown celebration. Nearby chests use a generic label. Equipment
exchange choices appear after the incoming item is visible; skipping the
animation does not reveal its name.

The graphics execution menu now includes actual ARM instruction compilation,
both directly and through the split PicoCart → PicoVideo link. Thumb basic
blocks from the current ARM ELF are compiled to WebAssembly, with exact guest
registers, RAM, pixels and modeled cycle totals checked against the interpreter.
All 19 video modes and all three renderer algorithms pass. This is separate
from the existing fast C-source renderer and preserves the selected graphics.

On this computer, browser worker tests continuously turning the entry-room
view measured 10.92 FPS for compiled ARM at 240×150 hybrid (11.63 with the split
link), versus 4.95 for the interpreter. At 128×192 native ECM, the corresponding
rates were 19.04 / 19.40 / 9.41 FPS. Each measurement uses three warm-up frames
and twelve measured frames, Python game logic and pixel readback, with equal
large CPU chunks and no hardware/animation-frame pacing. Small differences
between direct and split results reflect test order and browser optimisation;
they are not evidence of a split hardware speedup. These are short local
browser measurements, not whole-game minima or physical board measurements.

See `ARM-COMPILER.md`, `arm-aot-benchmarks.json` and `arm-benchmark.html`.
Use `?preset=dual&engine=split-aot&pace=0` to try compiled ARM split rendering.
Normal play uses animation-frame scheduling, so inactive/hidden tabs can run
at about 1 FPS despite faster CPU rendering. The benchmark avoids that cap.
The compiler improves host emulation speed; hardware cycle estimates do not
receive a performance credit from it.

The current bow uses the three user-supplied Archery-Flex frames: partial draw,
full draw and release. The original PNGs are preserved; sprite compilation uses
exact white as transparent and 160x90 cells so the thin arrow shaft and string
remain visible. Placement preserves their full-width 16:9 framing. The flying
arrow starts on the camera axis, removing its former sideways offset.

Release 2.6 restores the native ECM speed preset to inexpensive endpoint
fitting at 256x192 (profile 12), with 128x192 available in profile 13. Both
keep the chosen boosted natural palette and stable cave visibility lighting.
Sierra quality stays in profiles 17/18. A compact 16x12 nearby map replaces
the oversized full-room inset. Blank HUD rows and covered map pixels are
excluded from the Sierra pass; 128-wide source generation runs once per
logical pixel. These changes are measured rather than credited as a guessed
speedup. The fast preset trades smooth intermediate shades for speed.

Release 2.5 trials the chosen Sierra Lite 1.35 contrast / 3.2 saturation look
in playable standard ECM profiles 17 and 18. Cave terrain gets separate
wall/floor/ceiling exposure, calibrated once per room to avoid brightness
pumping. Original indexed colours feed cached native tables, without a host
image quantizer or RGB332 source conversion. Cave terrain has eight ink steps
per material/distance/plane; creature and weapon colours keep their own slots.
The full 32x22 map and text are written separately into legal native ECM bytes.
Bright damage borders preserve scene visibility. This is a local play trial.

Release 2.4 replaces the noisy standard ECM halftone conversion with a
solid-colour palette designed for readability. Profiles 17 (256×192, native ECM preset) and 18
(128×192, faster option) use blue/cyan/white tones for neutral stone and
steel, retain saturated creature/treasure hues, and fit legal two-colour 8×1
strips without artificial dithering. A red damage border preserves the scene
when hit. This deliberately recolours neutral artwork: it does not reproduce
its RGB greys or add physical colours. The old flat/fast options remain.

The previous 4×4 averaged RGB error metric failed to detect overwhelming
black/white texture. Acceptance now includes native-scale visual reviews of
entry, lake, creature, weapon and hit scenes, and a high-frequency alternation
regression check. Nineteen profiles retain 576 targets / 1728 reserve cases.

Preset changes return keyboard focus to the dungeon, so Space opens doors immediately after selecting a play preset.

Release 2.2 adds four presets: regular full-detail browser play; compiled
dual-hardware simulation with a 240×150, 256-colour hybrid; PicoCart + ULA+;
and PicoCart + native ECM. The native presets use 128×192 for balanced detail.
64×192 ULA+ remains available for more speed. Every preset preserves the quest.

The default is compiled WebAssembly browser play without a hardware frame cap.
Hardware presets pace browser output to the estimated moving rate while game
logic retains its 30 Hz tick rate. Full ARM execution is a separate, slower
verification option; the normal presets do not interpret ARM instructions.
The browser renderer is compiled with O3/LTO; the M33 render/cycle fixture is
unchanged, and 306 optimized browser reference frames match exactly.

Native Cart targets have a separate budget: Cart render/packing, measured PUSH
generation cycles and executed Z80 instruction counts, plus explicit bus-wait
and handshake assumptions. They do not subtract PicoVideo scanout from Cart.
Actual C-generated PUSH streams execute into modeled TS2068 display RAM;
the preview decodes that transferred memory. Four bands transfer full ECM,
or two attribute-only bands retain the 64-wide mode's fixed F0 bitmap. M33/WASM
sender programs, stack restoration, native memory and preview pixels match
across 135 frames. This is not electrical GPIO or a complete TS CPU boot.

The configuration table now has 504 target configurations / 1512 reserve cases.
See the source guide `docs/crown-presets.md` for budgets and reproduction.

Release 2.1 adds five renderable native Timex profiles: ECM 256×192 and
128×192, ECM_ULA+ 256×192 and 128×192, and ECM_ULA+ 64×192. Reduced modes
use the same original MIT-licensed cell-fitting routines as the DOOM port.
The 64×192 mode has a fixed F0 bitmap and an attribute-only update payload.
Native output is real interleaved bitmap/8×1 attributes, not a browser filter.
Colour quantization and coarse horizontal blocks trade detail for speed.

The [hardware configuration list](https://jon0x0.github.io/ts2068/accelerator/picovideo/crown/hardware-configurations.html)
contains 459 dual-hardware configurations plus 45 Cart-rendered native
configurations, or 1512 CPU-reserve scenarios.
Moving-camera FPS is primary. Eight moving frames per scene follow a short
walking-and-turning loop through entry, dock/water and close-dragon views,
after excluded initialization. Position and fine heading change every frame;
wall-cache hits are rejected. The estimate uses the slowest of those 24 frames,
plus 60 Hz scanout and the selected CPU reserve. Stationary and initialization
costs remain secondary. This is a sampled workload, not a full-game FPS bound.

Rules remain on the PicoCart host model; rendering, conversion and scanout run
on the PicoVideo CPU image. Native frames stay local: the projection does not
send 12 KiB pixel frames back through the TS2068 bus. Hardware integration still
requires resident packaging and native-frame ownership at the display boundary.
No physical-board FPS is claimed. Native arena totals include fitting tables,
cell cache, RGB332 source frame and two immutable bitmap/attribute output pages.

Reproduce: make_crown_web_fixtures.py, make_crown_mode_fixtures.py,
test_crown_sectors.py, make_crown_moving_fixtures.py, build_crown_web.py
--compile-only; then test_crown_modes.js, test_crown_sectors.js and
test_crown_moving.js. For v2.2, also run build_crown_push_bench.py,
make_crown_push_fixtures.py and test_crown_push.js before the full build.
Regenerate reports and run build_crown_web.py before staging.

The FPS display pairs measured **Browser actual** with **Hardware estimate**.
ARM execution emulates individual instructions and browser RGBA readback, so
its wall-clock speed can be substantially below the projected board rate.
For smoother play, choose the fast execution backend with the same video and
renderer settings. This runs the same C graphics code as WebAssembly; the
hardware estimate remains based on separate M33 cycle benchmarks, 60 Hz scanout
and the selected CPU reserve. Selecting MHz changes the estimate, not browser
execution speed. Hardware estimates are not measured board frame rates.

Release 2.0 adds three dungeon-renderer algorithms, a 240×150 world / sharp
320×200 overlay hybrid, a live browser FPS counter, and projected hardware FPS
for each renderer/profile using 150/252/300 MHz and a selectable scanout budget.
See [sector/FPS comparison](SECTORS.md). BSP-only and the combined fast mode
are reported separately; the latter culls hidden plane work and caches stationary
wall geometry, decodes creature rows once and directly samples dense sword/hand pixels.
The shared optimized RGB888 scanout is enabled by PV_SCANOUT_FAST in firmware.
Candidate presets use a 20% CPU reserve; detailed controls allow 10/20/30%.
The selected resolution, artwork, palette and rules are preserved.

Release 1.9 adds 11 renderer/framebuffer profiles: 320×200, 256×192, 240×150,
160×100 and 128×96, with INDEX8 and selected INDEX4 alternatives, plus two
low-resolution-world/full-resolution-overlay hybrids. Select these under
PicoVideo emulation; timing projections offer 150, 252 and 300 MHz. See
[hardware performance analysis](PERFORMANCE.md) for measured model budgets,
scanout costs, limits and physical acceptance work. The title stays 320×200.

Release 1.8 adds a wrist-attached rigid sword and four steel gauntlet poses.
A cycles forehand, backhand and thrust; F still fires the bow. The animation
has a raised wind-up, a fast cut/contact and a slower return to guard.
Confirmed melee damage holds the contact pose for two extra simulation ticks.
Misses do not receive this hold. Damage rolls and range checks are unchanged;
sword recovery now lasts 35 ticks (37 on contact), rather than 24.
The 127-word scene protocol packs style and contact into the existing attack
word, preserving split-mode compatibility. Source art and generation prompts
are saved under assets/crown/combat; compile with tools/compile_crown_combat.py.
Motion reference: Kubold’s FPP Melee Animset - Longsword Example Gameplay
(https://www.youtube.com/watch?v=fTzDqkPDlgI), visually reviewed muted.
No video frames or audio are included in the game.

Release 1.7.1 replaces independently drawn intro swords with one shared rigid
sword sprite. Every pose retains the same round gold pommel, grip, symmetric
gold crossguard and straight blade. Only the whole sword rotates/scales; the
compiler checks part visibility and alignment, the palette and loop seam.

Release 1.7 adds a modeled PicoCart-to-PicoVideo HDMI split using actual PVA1
register/queue/replay code, cached room geometry and scene deltas. Fast and
video-ARM modes expose modeled link bytes and isolate draw versus scanout cost.
Game logic remains host Python, not a completed PicoCart ARM port. A private
mapped framebuffer avoids local row uploads where the resident service supports
it; the compatible upload fallback remains available and is pixel-compared.
Release 1.6 added all 25 inspectable treasures, animated chest opening and a
gauntleted retrieval/put-away sequence in the shared C renderer. G picks up;
G, Space or the touch button skips/puts away. Combat and movement pause during
inspection. Inventory offers Examine buttons, or [ / ] selection and G.
The Crown has a larger, slower jewelled reveal with travelling highlights and
sparkles. Pickup is committed once; saving/loading keeps the acquired item
without replaying or duplicating it. Existing version-1 saves remain supported.
Open inter-level doors show stone steps: down toward higher level numbers,
up toward lower ones. The final vault remains a vault, not another descent.
Release 1.5 rendered the original beach, lake and bridge water at ground level,
with animated ripples, open sky and timber dock/bridge floors. Shoreline map
strokes retain original game collision without becoming full-height walls;
water outside the bridge's walking bounds remains visible. The first browser
frame also initializes the requested room before drawing.
Release 1.4.5 restored a travelling reflection across the original Crown
lettering, ending with a sparkle on the red 3D badge before each repeat.
The browser SVG overlay follows the 1.6-second title cycle without moving or
regenerating the source artwork; reduced-motion mode retains the still title.
Release 1.4.4 restored the original simple gold crossguard throughout the intro
and gives the pigman a round-ended pig snout in all four animation poses.
Release 1.4.3 corrected the fire-blast frame's upward framing drift.
Release 1.4.2 straightened the king's sword in the thrust and return poses;
release 1.4.1 restored it in both raised-shield intro poses.
The title remains eight frames at 5 fps, 320×200 with 256 shared colours.

A complete three-level quest using the archived 120-room Crown map, original
items and creature statistics, new animated art and the PicoVideo C renderer.
Original game: ©1983 Games To Learn By, Inc.; written by Brian Walker.

Open `index.html` through a static HTTP server, for example:

```
python -m http.server 8780 --directory build/crown-web
```

Visit `http://localhost:8780/`. The published player is at
`https://jon0x0.github.io/ts2068/accelerator/picovideo/crown/`.
Everything is served from that folder. There is no Python/PNG backend, CDN,
account, API key, telemetry or external game service. Each browser owns its
quest. A local HTTP server is needed for worker/WASM loading; `file://` does
not work. The initial uncompressed runtime download is about 15 MB, normally
smaller over compressed HTTP. The browser caches the static runtime files.

## Touchscreen and full screen

Drag directly on the view to pull the scenery with your finger. Horizontal
drag changes heading in the matching scenery direction; vertical drag adjusts
the view horizon within a small range. This never walks and has no inertia or
held turning: only new finger displacement changes the view. Mouse dragging
also works. Sensitivity is low and scales with the displayed picture size.
Heading keeps fractional input and interpolates the renderer's direction
vectors, so small drags do not wait for a whole original 64-step turn.

The left D-pad acts as a separate analogue joystick: push up/down to walk,
left/right to turn, or diagonally for both. Its wide 30% dead zone and reduced
movement/turning rates make small adjustments gentle. A second finger can
drag the view or use action buttons while holding the joystick. D-pad on/off
is saved as a browser preference. Turning it off clears held input immediately.
Keyboard and touch input remain independent.

Full screen expands the entire player, including movement, action, key/item
choices, Save/Resume, Pause, Sound and Exit full screen buttons. Action buttons
are on the right and the D-pad is on the left; the portrait layout keeps them
at the lower right/left. Disabling the D-pad gives that space back to the view. Inventory
and Help have a Return to game button. The view keeps its 8:5 proportions.
Safe-area padding accommodates phone notches. Where the browser does not
expose the Fullscreen API, the button expands the game to fill the browser
window instead. The exit button works in both modes; Escape also exits the
full-window fallback. Lifting/cancelling a finger, losing capture, pausing,
switching modes or leaving the window clears held touch controls.

## Playing

The animated title from the previous cartridge conversion leads into the
entry room, with the original gold Crown lettering and a small reddish inset
**3D** tag above and slightly right of the WN. The original animation
and author credits are retained. Recover the Crown on level three and return
to the world.

The dungeon already uses native 320x200 INDEX8 graphics. The title now also
uses a 320x200, 256-colour indexed animation, compiled from the existing full-
colour source poses rather than the old 256x192 Timex attribute conversion.
All eight poses use one shared palette to avoid palette flicker. Source geometry
is preserved with small dark side margins. Reduced-motion uses the matching
320x200 indexed still. The title is displayed by the browser; dungeon rendering
continues through the resident C or ARM instruction paths described below.

| Command | Action |
|---|---|
| Arrow left/right | Turn; a half-turn takes 16 simulation ticks |
| Arrow up/down | Walk forward/backward |
| Q/Z/O/P | Move north/south/west/east and face that direction |
| A / F | Slash with sword / fire bow |
| Space | Open an ordinary room door, then walk through |
| S / G / D | Search / grab nearby treasure / drink potion |
| U then K/J/F/T | Key / jumping ring / flame scroll / teleport gem |
| I / H / W | Inventory / help / wait; navigation returns to play |
| Y / N | Answer equipment and replay prompts |
| Escape | Pause / continue |

Enemies act once every 90 game ticks, regardless of command repeat. Arrival
gives the player a full response interval. Walls block melee in both directions;
surviving monsters cannot overlap arrival positions. Damage flashes red and
the bottom message identifies attacks from behind or either side. The inset
map retains a creature marker. Pausing, help, inventory and hidden tabs stop
the simulation. Fast firmware mode targets 30 simulation/render updates per
second; slow devices and instruction emulation slow the simulation rather
than applying a backlog of unseen monster attacks.

Save game stores a named checkpoint in this browser's local storage. A separate
30-second recovery checkpoint never replaces it. Resume saved prefers the
named checkpoint. Export/import moves a JSON checkpoint between devices or
between the local host viewer and the browser. Finish a sword/bow attack before
saving; invalid imports report an error without replacing the current quest.
New quest leaves the named save available. Private browsing or clearing site
data can remove browser saves, so export important progress.

## PicoVideo execution modes

**Resident firmware — fast:** the same row-sliced C renderer, resident graphics
resource allocator, double-buffered presentation, palette and RGB888 scanout
are compiled to WebAssembly. This is the default for ordinary play.

**RP2350 ARM instructions:** the established Goship picoem Cortex-M33 core,
compiled to WebAssembly, executes `picovideo-arm.elf`. The ELF links the same
renderer and actual resident graphics C sources. Assets reside in modeled
read-only flash; game graphics use the normal 192 KiB arena (128,000 bytes
for two 320x200 INDEX8 surfaces, down to 12,288 bytes for 128x96 INDEX4).
The ARM fixture runs up to eight 25-row module slices, retires the prior frame,
and calls the actual 640x480 scanout at the
logical pixel positions. The page displays modeled cycles, not hardware FPS.
Instruction execution is substantially slower than fast mode.

Game rules run locally in pinned Pyodide 0.27.7 in the same worker, using the
exact Python coordinator used by the host preview. They are not Z80 cartridge
code. This does not boot the paired production UF2s or emulate simultaneous
cores, GPIO, HSTX/DMA, USB, HDMI electrical timing or the TS2068/PicoCart bus.
The ELF is an emulator fixture, not a flashable firmware release. A physical
cartridge/paired-board port and physical acceptance remain separate work.

## Rebuilding and verification

Run under Linux/WSL with Python 3, ARM GCC, Emscripten 3.1.74, and Rust with
the `wasm32-unknown-unknown` target. Install Pillow for asset/capture checks
(`python3 -m pip install Pillow`). Set `EMSDK` to your Emscripten SDK.
`tools/build_crown_arm_wasm.sh` uses the existing workspace Rust installation
and copies the established Goship picoem source into `build/crown-picoem`.
The source archive includes that exact dependency snapshot and license files.

```
python3 tools/fetch_crown_web_vendor.py
python3 tools/compile_crown_title.py
bash tools/build_crown_arm_wasm.sh
python3 tools/build_crown_web.py
python3 tests/test_crown_game.py
python3 tests/test_viewer_encoding.py
node tests/test_crown_audio.js
node tests/test_crown_touch.js
python3 tools/make_crown_web_fixtures.py
node tests/test_crown_web.js
python3 tools/play_crown_quest.py 42 1 2 3 4 5 6 7 8 9
```

The renderer sanitizer also checks all 102 creature poses, the six sword poses,
scenery, overlays and buffer boundaries. The pixel-parity test compares native
C, resident WebAssembly and actual M33 instruction output byte-for-byte. The
command-driven acceptance bot uses a map-aware route planner but actual game
commands, live combat, unmodified dice, finite health/potions and real keys,
searches, loot and equipment. Ten seeds completed the Crown-and-return quest.
This establishes playable completion, not human difficulty or board timing.
All-room reachability is covered separately by `tools/audit_crown_routes.py`.

The title-inspired green dragon has an ochre underside, orange eyes and purple
spines, with six grounded poses including two fire-breath frames. Its source and actual saved generation prompt
are `assets/crown/monsters/dragon-title-v2.png` and its adjacent prompt file.
The original bronze design remains archived in `reptiles.png`.

Version 1.3 matches the player's sword and steel gauntlet to the intro knight,
using `assets/crown/sword-intro-v3.png` and its saved prompt. The six attack
poses and original sword damage rules remain. View tilt is included in new
saves; older snapshots load with a level horizon.

Version 1.1 adds a short flame jet and a larger plume in the dragon's attack
sequence. All 102 creature poses pass the native raster checks; the flame's
bright yellow/orange/red colours are reserved in the dragon's INDEX4 palette.
Damage rules are unchanged by these additional visual frames.
