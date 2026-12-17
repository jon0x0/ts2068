# Source notices

- The linked emulator is distributed under GPL v2 or later; see LICENSE.
  New platform adapters, packaging and tests use the same licence.
- ABI-2/ACX headers, Z80 presenter and display-client foundation, PUSH compiler,
  linker/packer and memory helpers: TS-2068 Megabank team, MIT. Adapted from
  the local QLEmu2068 project. Its MIT notice is retained in MIT-LICENSE.
- Keyboard utility and character-to-matrix mapping: Andre Weissflog and
  contributors, zlib/libpng licence, retained in third_party/chips. The old
  chips CPU/VIC/SID headers are reference material and are no longer linked.
- FRANK C64 / Frodo CPU, VIC-II, CIAs and SID renderer: Christian Bauer,
  Mikhail Matveev and contributors, GPL v2 or later. Required original
  source files and their notices are included. Platform adaptations are
  generated and explicitly marked; SID table dictionary packing is lossless.
  Commodore ROM headers are excluded from the release.
- PicoVideo: J. Burrell / Timex Sinclair Projects, MIT. Local reference
  checkout only; the interface documentation and renderer were consulted.
- Test harness only: existing QLEmu2068 RP2350/picoem runner (MIT or Apache
  2.0 components), firmware and TSRun Z80 engine. These external test
  dependencies are not redistributed in this package.

Commodore BASIC, KERNAL and character ROMs are not part of the emulator's
source licence and are not included in the distribution. Supply ROMs you
are entitled to use.
