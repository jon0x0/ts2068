# Fireplace Sim 256 v0.9 — OpenSpand HDMI / PicoVideo

This separate cartridge adds PicoVideo mode 9. The original v0.9 ECM files are
unchanged. It works with the **[OpenSpand HDMI board](https://github.com/timex-sinclair-projects/openspand-smd) (the next PicoVideo
prototype)** using its 256-colour mode, and supports compatible VGA PicoVideo
mode-9 firmware. Native, ARM-runtime and Z80 bus-model checks pass. The timing
figures below are software-model estimates, not measured board frame rates.

[Download cartridge pair](https://jon0x0.github.io/ts2068/accelerator/picocart/downloads/Fireplace-Sim-256-Prototype.zip)
· [GitHub release](https://github.com/jon0x0/ts2068/releases/tag/fireplace-sim-256-v0.9)
· [Source package](https://jon0x0.github.io/ts2068/accelerator/picocart/downloads/Fireplace-Sim-256-Source.zip)
· [Original ECM version](https://github.com/jon0x0/ts2068/releases/tag/fireplace-sim-v0.9)

## Install

1. Use the RP2350 PicoCart with [CPU Fast runtime v2.10](https://jon0x0.github.io/ts2068/accelerator/ql/downloads/PicoCart_CPU_Fast_2.10_Experimental.uf2)
   or a compatible runtime supporting 32 KiB modules. The older v2.1 runtime
   cannot load this 20,552-byte module. The v2.10 UF2 payload matches the
   firmware used for the ARM-runtime checks.
2. Install suitable firmware on the video board: [VGA PicoVideo v4.7](https://github.com/timex-sinclair-projects/PicoVideo/releases/tag/v4.7),
   or a mode-9-capable [OpenSpand HDMI / PicoVideo HDMI build](https://github.com/timex-sinclair-projects/PicoVideoHDMI).
   PicoCart and PicoVideo have separate firmware; use each file on its intended board.
3. Copy **Fireplace Sim 256.dck** and **Fireplace Sim 256.apc** together into
   the root of the PicoCart's PICOCART USB drive. Launch the DCK. The photo is embedded;
   no separate artwork file is needed.
4. Compatible **HDMI boards start automatically in 256-colour mode**.
   **V** switches between ECM and 256-colour output. VGA starts in ECM;
   unsupported boards stay in ECM. Detection uses the HDMI memory-window or
   gamma-register readback, rather than a firmware version number.

## Controls

| Key | Action |
| --- | --- |
| V | Toggle ECM / detected mode-9 transfer path |
| Q / A | Previous / next parameter |
| O / P | Decrease / increase; tap to change scene |
| Space | Stoke and scatter embers without showing the menu |
| S | Cycle Sound off → Ember pops → Crackle + pops → Off |
| H | Exit to BASIC standby and restore video/audio registers |

The bars and selected value hide after three seconds. Sound messages hide
automatically. Sound starts off.

| Parameter | Range / options |
| --- | --- |
| Draft | −2 to +2 |
| Fuel | 0 to 2 |
| Air / burn rate | 0 to 2 |
| Turbulence | 0 to 8 |
| Dynamics speed | 0.5× to 4× |
| Scene | Standard → Original castle → Generated castle → Stone with snow → Festive |

## Pixels and bus performance

### Redesigned surrounds

The original castle photograph is digitized independently of the ECM asset,
with pixel-level near-neutral colour quantisation and a smooth crown/straight
jamb mask. Its packed layer lives in the cartridge and expands once when the
scene is selected. It retains the current 256-pixel logical width.

Generated stone has separate mortar, face and highlight shading; the snowy
stone scene adds wood grain and a night landscape through the window. Festive
adds shaded needles, velvet/knitted stocking colours, ivory cuffs, brass lights,
a wooden mantel and masonry hearth. Snow keeps fixed spatial colour dithering
and its independent particle motion. Surround shading stays static so it does
not require repeated full-background bus uploads.

The festive flame field and embers are fitted inside the rectangular opening
below the mantel (logical x=32–223, y=58–169), including in ECM fallback.

Mode 9 stores 512×192 pixels, one GGGRRRBB colour byte per pixel, with a
256-colour space. This renderer reconstructs a 256×192 logical picture and
doubles pixels horizontally to preserve the normal aspect ratio. Each logical
pixel has its own colour; ECM's shared endpoints in an 8×1 group do not apply.
The thermal ramp uses ordered per-channel dithering. This does not mean 256
distinct brightness levels or 256 simultaneous flame colours.

Every update still crosses the **TS2068 bus**. There is no direct transfer from
the PicoCart ARM CPU to PicoVideo. The common VGA-compatible route writes
pixel ports. A second route uses the optional HDMI memory window only when
register readback indicates support; that also transfers over the bus.

The renderer retains 32-bit hashes of 16×2 logical tiles, emits only changed tiles,
and freezes each snapshot across bounded packets. On a compatible runtime it
computes the next packet on ARM while the Z80 draws the current packet.

| Transfer route | Modelled steady-scene rate |
| --- | --- |
| Common pixel ports | About 6.5 fps |
| Optional memory window | About 8.7 fps |

These estimates replay the actual ARM-generated packets with 150 MHz ARM and
3.528 MHz Z80 instruction models. They include rendering, mailbox publishing
and pixel transfers with overlap. They exclude background setup, client polling
and staging instructions, physical contention and scanout timing. They are
**not measured board frame rates**. Changing dynamics speed changes simulation
time, not the bus bandwidth.

The speed update improves the port-path model by about 20% (previously about
5.4 fps), and the optional window path by about 4% (previously about 8.4 fps).
It preserves pixel resolution and thermal colours. An exact integer thermal
ramp frees RAM for finer dirty tracking; common port colours use cached Z80
registers, redundant high-address writes are omitted, and packet capacity is
reserved for the actual tile size. All 30 native scene/phase/path images match
the previous renderer byte for byte. The standard fire model benchmark uses
five port packets per sampled snapshot instead of seven. Results vary by scene
and controls, and do not establish physical-board frame rates.

Startup and scene changes clear/upload a full background and can pause for
roughly 0.6 seconds or longer. Steady updates modify the displayed page and
can tear. The original stable ECM cartridge remains the faster ECM option;
the fallback in this prototype uses serial frame copying.

PicoVideo pixel ports E0/E2 also reach the TS2068's even-port decoder. Pixel
uploads can therefore produce beeper/MIC noise even with AY sound off. The
client restores FE to black after transfers; the optional memory-window path
avoids the continuous pixel-port writes.

## Build and verification

Run `bash tools/build_fire_mode9.sh` under the existing WSL ARM/Pasmo toolchain.
The module occupies 212,640 bytes of the 212,992-byte module RAM allowance.
The runtime's 2 KiB stack canary passed the ARM mailbox test.

Checks include 30 independent colour-oracle fixtures across both transfer
paths and all five scenes, execution of generated Z80 packets, actual client
register/stack/mapping restoration, menu clearing, paused mode switching,
full-ROM cartridge boot/exit, and the real relocated module in runtime v2.10.
The standard fire regression also passed. Performance evidence is in
`fire-mode9-performance.json`; the scene preview decodes native fixtures whose
pixels are checked against Z80 bus replay, not a hardware capture. The existing browser ECM viewer
does not yet decode this new packet format.
