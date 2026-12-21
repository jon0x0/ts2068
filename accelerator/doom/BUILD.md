# Build the PicoCart DOOM release

This source snapshot contains the PicoCart adaptation and the unmodified
rp2040-doom engine at 29a453c980918a03e40fc8b69b024e7a3bdb5dc2.
The original engine copyright and GPL-2.0 notices remain in place.
The PicoCart DOOM adaptation is distributed under GPL-2.0-or-later.
Game data remains the separately copyrighted DOOM shareware data, not GPL code.

Install ARM GNU GCC/G++, Python 3, CMake 3.19+, make and Pasmo on Linux/WSL.
Use the following upstream dependency revisions (retain their licenses):

```sh
git clone https://github.com/raspberrypi/pico-sdk.git pico-sdk
git -C pico-sdk checkout a1438dff1d38bd9c65dbd693f0e5db4b9ae91779
git -C pico-sdk submodule update --init
git clone https://github.com/raspberrypi/pico-extras.git third_party/pico-extras
git -C third_party/pico-extras checkout 52fd7a786ce47c989afeaee67e0c6aebee56ed2d
CMAKE=cmake PASMO=pasmo bash tools/build_doom_firmware.sh 252
CMAKE=cmake PASMO=pasmo bash tools/build_doom_firmware.sh 300
```

Optional boot-recovery checks use a C compiler with sanitizers and Node.js.
The Z80 harness additionally expects josef-jelinek/TSRun at revision
3cfca24b184ebe6106f8e88f9edd94a660dfc68d in third_party/TSRun:

```sh
git clone https://github.com/josef-jelinek/TSRun.git third_party/TSRun
git -C third_party/TSRun checkout 3cfca24b184ebe6106f8e88f9edd94a660dfc68d
node tests/test_doom_bootstrap.cjs
bash tools/test_doom_power.sh
```

These inject modeled copy faults and check power-gate logic; physical
cold-start qualification remains necessary.

The precomputed shareware WHX asset, harmonic sound bank and generated sound
header are included, so rebuilding does not require a WAD or audio encoder.
To regenerate the sound bank, obtain the original DOOM 1.9 shareware DOOM1.WAD
(MD5 f0cefca49926d00903cf57551d901abe) in build/doom and use
tools/prepare_doom_audio.py with NumPy and the speech2ay project in a sibling
directory: https://github.com/jon0x0/speech2ay . The included bank is the exact
one used in both released images.

Outputs are build/doom/picocart-doom-252mhz-experimental.uf2 and the 300mhz
equivalent. The target is RP2354B PicoCart with 2 MiB internal flash.
This firmware replaces normal cartridge storage; back up and restore separately.

Upstream engine: https://github.com/kilograham/rp2040-doom
Original engine: id Software; Chocolate Doom contributors; RP2040 port by
kilograham and contributors. Hardware: timex-sinclair-projects/2068PicoCart.
Harmonic synthesis: speech2ay. See docs/doom-picocart.md for controls and limits.
