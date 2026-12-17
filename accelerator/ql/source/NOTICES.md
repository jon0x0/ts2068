# Components and attribution

Public QL snapshot: the download contains the ready-to-use tested DCK/APC pair.
The DCK embeds the 49,152-byte Sinclair QL JS ROM from
https://www.sinclairql.net/djw/qlrom/jsrom.zip (SHA-256
fc6a683e44570d7e4a144580729e25ff4b3bd293a9eff5313cfdae11520d5efc).
Original archive and usage notice: https://www.sinclairql.net/djw/qlrom/index.html.
The archive describes European permission and requests permission for download/use
in North America. The ROM remains subject to its own terms, not the emulator's license.
QL sound parameter/frequency research also used the MIT-licensed esp32ql project:
https://github.com/rlucencic/esp32ql/blob/main/components/ql/beep.c . The local Z80
AY implementation uses an independently generated period table; it does not
include that project's PCM synthesizer.

- Runtime and bootstrap: TS-2068 Megabank team, MIT (`runtime/LICENSE`).
- PicoCart firmware adaptation and board definition: David Anderson, MIT
  (`runtime/firmware/picocart/LICENSE`, `runtime/boards/LICENSE`). The original
  firmware reference is commit e25c4146df871aa9be79bdbd3b580916ed001b53 of
  `timex-sinclair-projects/2068PicoCart`.
- Pico SDK and linked SDK components: Raspberry Pi and their respective
  authors. SDK BSD notice is in `runtime/PICO-SDK-LICENSE.txt`; dependencies
  such as TinyUSB and FatFs retain their upstream source notices. SDK revision
  and build tools are recorded in `DEPENDENCIES.json` and the evidence.
  Additional notices are in `runtime/TINYUSB-LICENSE.txt`,
  `runtime/FATFS-LICENSE.txt`, `runtime/NEWLIB-LICENSE.txt` and
  `runtime/GCC-RUNTIME-LICENSE.txt`.
- rocket68 CPU: Hassan Abedi, MIT, pinned source/notice under
  `third_party/rocket68/`.
- Experimental generated 68000 core: ajtaji, MIT, source blob identities and
  notice under `third_party/ajtaji68k/`. The GNU C output adapter and QL/ABI-2
  integration are local additions; upstream Thumb-2 fast paths are not yet
  included in the executable prototype.
- QL display-decoder formulas, IPC keyboard protocol, QLAY microdrive records and ZX8301 RAM-bus slot model: Josef Jelinek, MIT notice under
  `third_party/qlrun/LICENSE`. The QL cartridge is built from the user-supplied
  ROM at `build/js.rom`; no standalone QL ROM file is included.
- picoem: MIT OR Apache-2.0, notices under `third_party/picoem/`. The bundled
  subset contains picoem-common and rp2350-emu plus the tested local FPU and
  Thumb-32 fixes. Its minimal workspace manifest is a packaging adaptation.
- RP2350 boot ROM: Raspberry Pi, BSD-3-Clause notice in
  `third_party/picoem/BOOTROM-NOTICE.txt`. This is the microcontroller's boot
  ROM for instruction tests, not a guest-computer ROM.
- VU-3D native renderer test: project-native C renderer, with public-domain
  WU-3D pattern material; see `runtime/tests/fixtures/v2.1/source/WU3D-LICENSE.txt`.
  Original Psion/Timex VU-3D program bytes are not included.
- TSRun Z80 engine: Josef Jelinek, external test dependency only; it is not
  included in this archive. Its tested source identity is in `DEPENDENCIES.json`.

The diagnostic client and its geometric bitmap font are project source. No
commercial arcade graphics, music, speech or console ROM files are included.
The QL DCK embeds the JS ROM required by its bootstrap. Third-party
licences remain separate from the runtime licence.
