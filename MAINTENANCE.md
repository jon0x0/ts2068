# Maintaining the TS2068 hub

## The Crown 3D / PicoVideo

Browser 2.4 replaces profiles 17/18 halftoning with clear solid-colour ECM
palette adaptation and a red damage border. The ECM preset now uses full
256x192 profile 17; 128-wide profile 18 remains the faster alternative.
Review actual native pixels;
4x4 averaged RGB error alone hides unacceptable checkerboard noise. Retain
legal shared-BRIGHT 8x1 endpoint pairs and PUSH/preview parity.

Browser 2.3 also returns focus to the canvas after selecting a preset. Keep
Space routed to door opening when switching back to play; retain native
keyboard activation for buttons while the game is paused.

Browser 2.3 adds ECM colour-mixture fitting: profile 17 (256x192 Sierra Lite)
and profile 18 (128x192 balanced ordered dithering). The native ECM preset uses
18; old 12/13 flat/fast modes remain available. Do not claim extra physical
colours: these are native legal 8x1 pairs and spatial mixtures. Run colour
review, all 19 mode/renderer references, moving/PUSH cycles and preset tests.
The colour quality regression compares identical source frames with 4x4
averaged weighted RGB error. There are 576 targets / 1728 reserve scenarios.

Browser 2.2 adds four one-click play/architecture presets. Default browser and
all hardware simulations use the actual C renderer compiled O3/LTO to WASM.
ARM interpretation remains verification-only. Hardware pacing retains 30 Hz
game ticks, with one-shot commands/drag deltas applied once per render update.
Cart-only native targets use real native PUSH compilation and bounded Z80
execution into HOME display RAM; preview pixels come from that transferred RAM.
native-push-report.json contains measured M33 sender cycles/instruction counts;
hardware-presets.json records explicit fetch-wait and handshake assumptions.
504 configurations / 1512 reserve cases distinguish dual offload from Cart
rendering. Never apply the local-PicoVideo scanout budget to Cart-only targets.
Run test_crown_push.js, test_crown_compiled.js, test_crown_presets.js and
test_crown_preset_worker.js. The renderer M33 ELF and moving-cycle hash remain
unchanged; the isolated sender benchmark has its own ELF identity.

Browser 2.1 adds 17 renderable profiles, including native ECM/ECM_ULA+ full,
128x192 two-pixel blocks and ULA+ 64x192 attribute-only blocks. Native frame
payloads stay on PicoVideo; only compact scene deltas cross the Cart link.
Hardware configuration data contains 459 configurations / 1377 reserve cases.
Moving FPS is primary and comes from 1224 exact-image native/WASM/M33 frames.
Keep setup/warm-up excluded, check every moving geometry-cache result is zero,
and bind moving-report.json plus sector-report.json to the final ARM ELF hash.
Native arena totals include DOOM MIT fitting tables/cache and RGB332 source,
not just bitmap bytes. Source lives in modules/crown-native; scanout is shared
in firmware/graphics/pv_ecm.c. Regenerate with make_crown_moving_fixtures.py,
test_crown_moving.js and report_crown_configurations.py. No board FPS is claimed.

Browser release 2.3 is at `accelerator/picovideo/crown/`; its parent contains
browser/source ZIPs, checksums and quest/pixel-parity evidence. Development
remains in the PicoVideoHDMI workspace. Build with `tools/build_crown_web.py`
and `tools/build_crown_arm_wasm.sh`; stage only allowlisted files with
`tools/stage_crown_pages.py`, then run `tools/check_crown_pages.py`.
The source ZIP includes the exact Goship picoem dependency snapshot.

Version 1.9 adds 11 target video profiles (IDs 0–10), including 128x96 INDEX8/
INDEX4 and 160x100 or 128x96 worlds with sharp 320x200 overlays. Selection uses
the fixture configuration entry point and resets video/link resources, never
the game coordinator. It is not yet a physical profile-negotiation message.
Run make_crown_web_fixtures.py, make_crown_mode_fixtures.py, build_crown_web.py,
test_crown_modes.js and report_crown_performance.py, then rebuild static docs
before staging. PERFORMANCE.md and mode-report.json distinguish instruction
budgets at 150/252/300 MHz from hardware measurements. Keep the 60 Hz HDMI
refresh cost separate from browser RGBA readback. The packed-palette RGB888
scanout optimization uses the shared firmware kernel with PV_SCANOUT_FAST.

Version 2.0 adds renderer IDs 0–2, profile 11 (240x150 hybrid), visibility/cache
and lossless fast sprite sampling. Dense sword/hand copies add 30,720 ROM bytes.
Run test_crown_sectors.py and test_crown_sectors.js, then report_crown_sectors.py.
SECTORS.md and renderer-benchmarks.json must match the current ARM ELF hash.
Live browser FPS is separate from projected hardware FPS; candidate presets
use optimized scanout, 300 MHz and 20% CPU reserve. Projection controls
never change a physical clock. test_scanout_lut.c checks crop/rotation modes.

Version 1.8 uses the intro's single rigid sword for forehand, backhand and thrust
attacks, attached to four gauntlet poses. Run compile_crown_combat.py when changing
its art, and preview_crown_combat.py for the native motion review. The 127-word
scene packet packs attack age in bits 0–7, style in bits 8–9 and confirmed melee
contact in bit 10 of field 17. Preserve the original hit roll at tick 10; recovery
ends at tick 35, or 37 on contact. Keep both rendering builds in step and run the
13-scene pixel/split tests plus the command-driven full quests.

The browser runs the full local game coordinator with either resident C/WASM
or actual Cortex-M33 graphics instruction emulation. It does not boot the
paired hardware UF2s or execute the original TS2068 cartridge. Preserve that
scope statement; the physical cartridge port and board acceptance remain
separate. The original cartridge player stays at its existing URL. The hub
card belongs to `scripts/build_site.py`. Never publish runtime checkpoints,
personal browser saves or an entire development build directory.

Version 1.1 adds two title-inspired dragon fire-breath poses. The roster has
102 poses, with variable per-species frame counts; update the compiler,
ground anchors, renderer checksums and both web binaries together. Keep
the bright fire colours reserved in the shared dragon INDEX4 palette.

Version 1.2 adds pointer drag navigation, second-finger buttons and a full-screen
player that includes action/item buttons and touch-operable inventory/help.
The Fullscreen API has a full-window CSS fallback. Keep pointer sources
independent of keyboard state, and clear captured input on release/cancel,
lost capture, blur, pause and display-mode changes. Run test_crown_touch.js
alongside the existing game/audio checks when changing these controls.

Version 1.3 replaces held screen steering with direct same-direction scenery
dragging, adds a low-gain analogue D-pad on the left with a persistent on/off
toggle, and places action buttons on the right in full screen. The C scene
state now has 125 integers, including view tilt at index 123 and the fine
heading (1/256 of an original angle unit) at index 124; update both
rendering builds together. Existing saves default to a level horizon. The
sword/gauntlet source is sword-intro-v3.png, based on the title hero.

Version 1.4 keeps the dungeon's existing 320x200 INDEX8 mode and upgrades the
title to the same dimensions/256-colour format. compile_crown_title.py compiles
the eight unchanged full-colour source frames and the small recessed reddish
3D tag against one shared palette. Keep the original gold Crown lettering;
place the tag above and slightly right of the WN. The new GIF and reduced-motion PNG replace the
older ECM title/overlay in the browser. Keep source hashes, format metadata,
author credits and the title compiler in the source release.

## PicoCart video converter

The experimental TAP-controlled v0.3 converter is at
`accelerator/picocart/video-converter/`. Development remains in megabank under
`web/picocart-video/`. Run `tools/stage_browser_video_pages.py` there to stage
the allowlisted static assets and restore its parent navigation link after
regenerating the accelerator article. Run `tools/check_browser_video_pages.py`
before publishing. The source/service ZIPs and publication hash manifest must
match the static engines/templates. The browser uses vendored single-thread
FFmpeg and TinyH264 WebAssembly; GitHub Pages needs no special headers.
Never publish user MP4s or BTTF3/Star Wars sample bundles. Keep all hardware
timing/coexistence claims explicitly experimental. Each output is a TAP folder;
all clips share one non-autostart PicoCart Video Services DCK/APC pair.
Launcher v0.2.1 separates `tpi:cd /FOLDER` from filename-only tape mounts;
TSPico LOAD_TPI does not resolve absolute filenames. Keep that regression
covered with the actual firmware handler and the already-in-directory case.
Runtime/launcher v0.2.2 adds explicit physical bus park/resume for SRAM
windows. PicoCart's hardware buffer is not gated by /BE, so the original
exclusive-memory model was insufficient. Keep the YLD1 capability check,
address-echo I/O marker decoding and physical gate tests together. Earlier
video UF2 builds need replacement; the shared DCK/APC remains unchanged.

v0.3 replaces the shared service once, while retaining the v0.2.2 UF2. It adds
256x96 doubled-scanline and native 256x192 intra-only profiles, four-bank palette
training, BT.601 normalization, SRAM looping and real-clock load estimates/pacing.
Original v0.2.2 playback is user-confirmed on hardware; new quality profiles have
software validation only. Preserve the old service ZIP for historical downloads.
Keep first-scanline publication, intra-only reference allocation, decoder rewind,
clock-wrap/ETA, Python/browser byte parity and old-size compatibility tests.

PicoCart Video v0.4 adds optional HDMI mode 9 (fixed 256-colour GRB332) while
keeping ECM and the existing UF2/ABI. Update the shared DCK/APC once. PVC2 selects
RGB output; 18 module-generated PUSH bands use ordinary raw publication and the
HOME ROM capture window. Keep VSYNC page-flip waits, register/stack restoration,
ECM/HDMI cache switching and the extra Python/browser template parity tests.
The new SWHDMI/BTHDMI samples are local only and must not enter this repository.

## ZXDesk2068

The normal and 512x192 demos, TAP downloads and source archive live under
`ZXDesk2068/`. Development remains in the ZXDesk2068 workspace. Its
`scripts/publish_site.py --hub PATH_TO_HUB --tsrun PATH_TO_TSRUN` stages an
explicit source snapshot and the pinned, unmodified emulator. Rebuild and run
both port tests before staging; see `ZXDesk2068/docs/PUBLICATION.md`.
The emulator is isolated from other projects. Preserve its provenance manifest
and regenerate download checksums when updating artifacts. The Applications
card is owned by `scripts/build_site.py`; regenerate the root index after edits.

## TSPico Spectrum 128 personalities

The 2026-10-27 development snapshot is published under `personalities/tpzx128/`
and `personalities/tpzx128sd/`. Each includes the current helper/firmware source,
matching runtime ROM/TAP assets, procedure, technical description, build guide,
status, and package ZIP. Development remains in Spectrum128_PicoCartridge.
The source duplication is intentional: the current common helper loads shared
definitions and builds both handoff TAPs. Do not evolve the two copies separately.

When updating, capture a coherent source snapshot, rebuild/compare its generated
artifacts, run the supplied tests, and update STATUS.json for those exact hashes.
Keep physical results separate from functional-model results. Regenerate package
checksums and ZIPs after documentation changes. Do not publish local serial jobs,
logs, installed desktop dependencies, or unmodified input ROMs. Regenerate this
hub using scripts/build_site.py after changing its personality cards.

## CP/M 2.2 release

Imported under `CPM_2.2_2068/` with tag `cpm22-v0.1.0`. The project Pages entry
and browser player live there. Source development remains in the original
CPM_2.2_2068 workspace; `tools/publish_site.py --hub PATH_TO_HUB` stages subsequent
source/docs/download updates. Install Markdown==3.9 for the site generator.
The hub's scripts/build_site.py owns its Applications entry; regenerate the hub
after changes. Do not replace the shared Sinistar TSRun snapshot: the CP/M player
references that existing runtime and ROMs, tested for CP/M's banking/sector I/O.
The release tag includes CP/M 2.2 explicitly to leave room for 3.x releases.

## Existing projects and URLs

Keep Berzerk, TSWriter, the AI skill, the existing demos, speech2ay and
TSVideoCodec in their current repositories. The root README links to them.
Do not rename those repositories or move their Pages entry points merely to
add them to this directory. Berzerk's root URL and
`personalizations/berzerk/` path remain owned by `jon0x0/berzerk_ts2068`.

Add new public projects to the relevant table. Unpublished local work should
be identified as such instead of receiving a speculative URL.

## Sinistar source import

The initial import is Sinistar commit `d957358`, under
`arcade-ports/sinistar/`. The commit is an ancestor of the hub's initial
commit, preserving the complete prior history. The original development
checkout has not moved and remains the development source for now.

Last synchronized source commit: `a6b4dcf`. This includes both static browser
players, full keyboard instructions and the isolated Berzerk virtual D-pad
runtime. Fullscreen hides the D-pad player's guide and restores it on exit.
Upper-right controls include Fast mode, Bounce and emulator Pause/Resume.
The source cartridge is unchanged.

For subsequent imports, commit and verify changes in that development checkout
first. Apply the committed diff since the last imported revision with the
`arcade-ports/sinistar/` prefix in this repository, review it, and record
the new source commit here. Treat changes to the source `.gitmodules` separately:
the hub owns submodule registration at its root. Do not develop independently
in both copies without merging those changes back.

The imported files retain their original relative layout. The browser player
at `arcade-ports/sinistar/play/` bundles unmodified TSRun commit `41dbe3e` and
requires only a static web server; it can be hosted beneath a project URL.
Existing public players and emulator checkouts remain independent.

For the older development viewer and the default native test setup, a
compatible TSRun checkout at the hub root supplies the local emulator
dependency. The development server maps `/tsrun/` to that checkout. Use the
new `play/` package for static hosting instead.

For a fresh development checkout, initialize submodules (the original-source
submodule is pinned by the root `.gitmodules`) and place the existing compatible
TSRun checkout at `TSRun/` beside `arcade-ports/`. This local dependency is ignored
by Git. Follow the [Sinistar build instructions](arcade-ports/sinistar/README.md).

## Preparation checks

The source checkpoint passed a cartridge rebuild, frontend, playable lifecycle,
render stress, gameplay features, voices, AY editor and assembly/clipping tests.
The clipping harness was updated to prevent its frozen victory fixtures from
timing out into score entry. It completed 1,772 cases. The rendering stress
test completed 18,000 refreshes with no late raster writes or ROM writes.

Cartridge SHA-256:
`e16a68ead32e6aeed388f1ceb33f62061c45cff4680a89437df12c38e2500617`.

The public repository is `jon0x0/ts2068`. GitHub Pages serves the main branch
root at https://jon0x0.github.io/ts2068/. Run `python scripts/build_site.py`
after updating the hub or cartridge catalog, then commit and push to publish.
The D-pad and newer TSRun demos keep separate emulator snapshots.

## The Crown release preparation

The release is staged under `ts2068-cartridges/remastered/TheCrown/`, with
`TheCrown.dck`, the physical `TheCrown.bin`, checksums, provenance, emulator
reports, title/cassette images, the complete recovery post and a custom
static TSRun player. Hub entries are maintained in `scripts/build_site.py`
and the cartridge catalog README. Run the generator before publication.

The player uses an unmodified copy of the hub's existing DPad TSRun
snapshot; revision and file hashes are recorded in `play/tsrun-version.json`.
The Crown adapter and controls are separate files. They drive actual player 1
joystick contacts and keyboard commands; the cartridge itself reads the AY
port and supports diagonal movement. Physical hardware testing is pending.

The expected DCK SHA-256 is
`481a5ada28700ce312b5b8388008195701a523da671f7a0fefe7f835a31540cd`.
Publication is a normal reviewed commit and push of this prepared tree to
main; GitHub Pages then serves the new release and player paths.


## 512K video / TSPico

Published under demos/512kvideo. Development remains in TS2068_TSPicoAnalysis.
Keep the original SW512 and Colour Detail 2 SC512 packages distinct, together
with their source, conversion tool, target-cadence MP4 previews and exact
validation reports. Put all 33 TAP files directly in /TAP/; the supplied
players will not find samples elsewhere. The player replaces all 512 KiB SRAM.
Document model fps separately from physical reports. Native TSRun does not
currently emulate this TSPico setup; MP4 previews are not emulator sessions.
The converter and standalone player builder in source/tools are portable;
their release rebuild and full re-encode were checked against generated assets.
Regenerate SHA256SUMS.txt and the source ZIP after changing the source/docs.
The hub card is owned by scripts/build_site.py; rerun it before publishing.


The 512K video control revision 2 uses Space/Enter for menu, Q to restore Flash
and restart normal ROM/BASIC startup, and X for statistics. Requests during
loading are latched and acted on only after the transaction drains. Preserve
these controls in generated players and keep the loading-screen instructions
in sync. The video samples did not change; existing sample files can be reused.


## SCLD Display Lab

The curated gallery lives under `demos/SCLD/`. Its twelve experiment families
contain eighteen distinct cartridge variants; related image/dither/instruction
variants share one entry. The browser runs actual native Z80 cartridges in the
unmodified TSRun core pinned by `player/tsrun-version.json`. The custom Canvas
player intentionally has no CRT shader, upstream desk UI, ROM picker or
iframes. Keep this emulator snapshot isolated from the other projects.

`catalog.json` owns the list, descriptions and cartridge/TAP links. After edits,
run `node demos/SCLD/tools/check-gallery.mjs` and
`python3 demos/SCLD/tools/package.py`, then `python3 scripts/build_site.py`.
The first command boots all cartridges and exercises available Space image
comparisons; the second refreshes download archives and SHA-256 checksums.

The source snapshots retain original project layouts and recorded validations.
Dynamic ECM's extra-color result is specific to the tested emulator raster;
physical attribute latching/contention are not established. Preserve that
distinction in the gallery. The Pico TAP is a separate hardware-test download,
not a cartridge the gallery can run. It overwrites SRAM slots 2–15.

Pages already serves the main branch root. Publishing this prepared directory
and the generated hub update makes the gallery available at
https://jon0x0.github.io/ts2068/demos/SCLD/. No new Pages workflow is required.

## VU-3D cartridge conversion

Published under `ts2068-cartridges/conversions/VU3D/`. Preserve the final G4M cartridge, raw ROM and EPROM image with their checksums. The player has its own pinned TSRun snapshot and links to Josef Jelinek’s separate WU-3D recreation. Hub entry is owned by `scripts/build_site.py`; catalog entry by the cartridge README. See the release validation notes before making compatibility claims.


## R-Type Remastered r160

[Project](R-Type/) - [Play with keyboard or Virtual DPad](https://jon0x0.github.io/ts2068/R-Type/play/) - [TSRun archive](R-Type/downloads/RType_TS2068_TSRun_r160.zip).
Spectrum conversion remastered in native TS2068 ECM with selected arcade art.
Development stays in cartridgeconversion/R-Type; R-Type/source is a publication
snapshot. The isolated unchanged Berzerk runtime is the one used by Sinistar
play-dpad; hashes/provenance are in R-Type/play/tsrun-version.json. Its custom
adapter handles native joystick bit7 and browser L+number cartridge switching.
Physical cartridges remain single-level. Keys are chosen in-game; suggested
O/P/Q/A/Space/Enter, double-B boss, M music, Shift-P pause. Preserve archive
and hardware/software validation distinctions. Hub categories and catalog
are maintained by scripts/build_site.py and ts2068-cartridges/README.md.

R-Type hardware download: downloads/RType_TS2068_TSPico_r145.zip is the preserved r145 disk archive, containing all20 TAP files in rtype/ and rtype/rt.tap as entry point. Keep it distinct from cartridge r160; do not relabel old disk bytes as r160. Its CRC, manifest and all TAP block checksums are verified in downloads/TSPico_r145_validation.json.

## PicoCart accelerator

Published under `accelerator/picocart/`. Development remains in the megabank
workspace. `tools/prepare_picocart_pages.py` creates the coherent publication
snapshot, native pairs, embedded-module TAP, firmware/source archives,
article HTML and hash manifest. `tools/check_picocart_pages.py` checks links,
anchors, package equality and all manifest/archive hashes. The article source
is `docs/picocart-acceleration-article.md`; build guide source is
`docs/picocart-source-build.md`. Do not evolve publication copies independently.

Runtime v2.1 is general purpose and unchanged from VU-3D v0.12. The three primary
examples are ABI-2 Terrain Flight, VU-3D and Fireplace Sim; Pattern/Detail are optional modules.
The Terrain TAP embeds its module, whereas VU-3D uses a custom DCK/APC pair.
PicoCart and Megabank adapters are implemented; APV/PicoVideo is reserved.
Keep emulator cycle estimates distinct from physical hardware measurements.
Preserve original VU-3D and upstream firmware rights/notices.

The source snapshot builds the PicoCart firmware independently using the
documented external SDK/compiler; the simulator archive now includes the ARM/Z80 harness and tested ELF/BIN/APC fixtures. External picoem and TSRun are fetched at pinned revisions by tools/setup_simulator.py; they are not vendored. Keep the local simulator separate from the desktop C preview and GitHub Pages static hosting. Record exact artifact hashes in manifest.json. The hub card
is owned by scripts/build_site.py; regenerate it after updates. Pages serves
main at /accelerator/picocart/ without another workflow or emulator snapshot.

Fireplace Sim v0.9 and simulator v0.1 were published 12 December 2026. Regenerate the source snapshot, download archives and hashes together. The article example prompt and AISkill_TS2068 accelerator skill document the same simulator workflow.

## QL emulator / PicoCart

Published under `accelerator/ql/`. Development remains in QLEmu2068. Its
`tools/publish_ql.py --hub PATH` stages an explicit source snapshot, current user
guide, ROM-free installation package, firmware, original test media and evidence.
Use Markdown 3.9 for the page generator. Runtime v2.10 is specific to this package;
do not replace the existing general v2.1 accelerator downloads.

The QL ROM and commercial microdrive images are excluded. The public template
has empty ROM regions; `make_cartridge.py` combines it with the user's own 48 KiB
ROM. Verify this round trip against the tested local DCK. Keep normal/fast full
ARM/Z80 evidence bound to the exact artifacts, and label model results separately
from physical QL/TS2068 measurements. Current source and build notes take precedence
over the archived experiment notes in the source tree. Regenerate the root hub
with scripts/build_site.py after changing its accelerator card.

## C64 emulator / PicoCart

Published under `accelerator/c64/`. Development remains in C64Emu2068. Run
`python tools/release.py`, then `python tools/publish_c64.py --hub PATH`
(with Markdown 3.9), and regenerate the hub with `scripts/build_site.py`.
The public article is `docs/C64_PUBLIC_GUIDE.md`; the opening Quickstart is
`docs/C64_QUICKSTART.md`. The publisher makes its runtime-only ZIP from the
matching full release and keeps firmware validation versions explicit. The release allowlist owns
the source snapshot; never copy private ROMs, games, FAT fixtures or the
whole development tree. Keep DCK/APC/C64CORE.DAT matched, regenerate checksums,
and distinguish historical model benchmarks from hardware measurements.
Menu selection is 6/7 and Enter; ROMs/media go directly in PICOCART /C64,
while boot DCK/APC pairs go at the drive root.

Fireplace PicoCart quickstart: `accelerator/picocart/QUICKSTART.md` and `quickstart.html` come from `docs/fireplace-picocart-quickstart.md`. Run `tools/publish_fire_quickstart.py --site <publication path>` to refresh the guide, ready-to-copy firmware/DCK/APC bundle and hashes without rebuilding applications. The current guide distinguishes Fireplace-tested v2.1 from newer QL v2.10; keep the latest-firmware link and compatibility wording current together.

## JPEG / H264 media projects — 19 December 2026

Current pages live under accelerator/picocart/{h264,jpeg,media-firmware}/.
JPEG v0.6 has MENU.TAP and JPGVIEW.TAP; H264 release v0.5 packages the current
v0.4 shared service with documentation and the common media firmware v0.3.
The firmware source branch is jon0x0/2068PicoCart feature/jpeg-h264-fast-default.
300 MHz remains enabled when MENU is held. Explicit 150 MHz recovery is provided.
The root Accelerators entries are owned by scripts/build_site.py; regenerate
index.html after changes. Preserve legacy project download URLs.

Brief Star Wars and BTTF3 still/GIF output previews were explicitly authorized
by Jon for this publication. They are not hardware recordings or measured fps.
Keep full input MP4s, original movies and local full-movie TAP bundles out of
public downloads. The JPEG demo package includes the 20 prepared sample JPEGs explicitly
authorized by Jon for publication. Keep their original artwork/photo rights
separate from the code license. Do not add unrelated personal image folders.
Never publish device flash backups, serial logs, private paths or installed SDKs.
Performance tables distinguish original hardware measurements, user-confirmed
operation, ARM/Z80 model results and 300 MHz projections.

## QL December 19 display and sound update

The standard QL downloads and the December 19 multi-demo compilation use the
same verified DCK/APC pair: QSound, CPU batching, tile-cached Mode 9, Mode 9
auto-selection when detected, and the right socket as default CTL1. Existing
compatible shared firmware remains supported. The multi-demo update replaces
only the QL pair; all other archived file contents are unchanged.

The separate QL write-span candidate includes its matched 300 MHz firmware,
complete source and rollback. It requires the appended resident service API;
do not substitute its APC into the standard bundle. It has passed functional
models but has not been flashed or hardware-benchmarked. Development remains
in QLEmu2068; tools/publish_ql_update.py stages the verified update.
Preserve previous download URLs, keep firmware profiles distinct, regenerate
source archives/manifests after edits, and keep commercial games out of QL packages.

## VU-3D accelerator v0.14 and multi-demo update

Published 20 December 2026 under accelerator/picocart. Development remains in
megabank. tools/publish_vu3d.py stages the scoped application source, matching
DCK/APC, v0.14/source ZIPs, vu3d.html, current controls and validated evidence.
It updates the general source ZIP without replacing its v2.1 firmware source.
The new dated multi-demo is curated from the latest published compilation,
replacing only the VU-3D pair. Keep both offered firmware binaries and all
other applications byte-identical; preserve historical archives and the QL
December 19 notice. Never snapshot private drive/media contents for this update.

V cycles ECM STD / ECM ULA+ / native highres / detected Mode 9 in the enhanced
viewer; B toggles Gouraud there. Original Picture V remains Gouraud. Normal
ECM works without ULA+; Mode 9 uses raw publication in CPU Fast v2.10. The
current application package includes no firmware downgrade. Physical tests
remain separate from the included ARM/Z80 and native-software checks.
tools/build_picocart_multidemo.py owns the dated snapshot builder. The source
article and guide, direct downloads, general source archive and nested/global
manifests must be updated together. scripts/build_site.py owns the hub card.

## PicoCart DOOM v0.1 and 252 MHz media firmware

DOOM is published at accelerator/doom, with 252 and 300 MHz dedicated UF2s,
complete engine/adaptation source, build guide and modeled display comparisons.
Development remains in megabank. tools/publish_doom.py stages it;
tools/check_doom_publication.py validates scoped links, ZIPs and hashes.
Both images embed the shareware episode and harmonic AY effects, occupy almost
all 2 MiB internal flash and replace normal cartridge firmware/storage. They
are not DCK/APC services. Back up and restore ordinary cartridge files separately.
The latest 300 MHz build is user-confirmed on hardware; the 252 MHz build has
native M33/Z80/gameplay/AY/door/pipeline validation. No hardware FPS is claimed.

The shared JPEG/H264 media v0.3 release now also offers a matching 252 MHz UF2,
retaining the exact existing 300 MHz and 150 MHz recovery images. Both app ZIPs,
the converter and firmware guide expose both clocks. Recommend trying 252 MHz
when 300 MHz is unstable, without claiming universal stability. The new 252 MHz
build passed SRAM/layout checks and actual ARM firmware tests with JPEG in all
three modes and H264 ECM/Mode 9. MENU does not lower the selected clock.
tools/build_picocart_fast_default.sh accepts 252 or 300; retain both profiles
when regenerating media pages and downloads. tools/publish_clock_downloads.py
records this migration from the December 19 publication. Avoid overwriting the
clock-choice notice with the original 300-only publication generator.
Corresponding source docs/evidence are on the PicoCart media branch and in the
source archive. Keep firmware-only media writes below 0x10080000 distinct from
DOOM's whole-flash image, and never publish personal cartridge backups.
