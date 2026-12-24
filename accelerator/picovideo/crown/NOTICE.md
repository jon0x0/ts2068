# Attribution and third-party code

The Crown original game and room data: ©1983 Games To Learn By, Inc.; written
by Brian Walker. Original notices remain in the title and recovered sources.
This adaptation does not claim ownership of that material.

New renderer and game adaptation code: MIT, see LICENSE. New creature/weapon
art was generated for this project, inspired by shaded Amiga dungeon art;
no Dungeon Master graphics were extracted. Actual prompts and reference roles
are included in the source archive.

The animated title is reused from the previous Crown cartridge conversion,
with its original title/author notices. See assets/crown/title-provenance.md
in the source archive.

The small recessed red 3D edition tag was generated for this adaptation. The
original gold Crown lettering is preserved. The current 320x200 title is
compiled from the existing full-colour source poses and a shared 256-entry palette.

PicoVideo resident graphics C sources are the same sources used by this
project's accelerator. The source includes its upstream provenance notices.

RP2350 CPU instruction emulation uses picoem (0x4D44), the existing
Goship2000 expanded-memory snapshot: https://github.com/0x4D44/picoem.
Dual MIT/Apache-2.0 licenses and Rust dependency notices are under vendor/licenses.
No boot ROM image is needed or redistributed by this player.

Python execution uses Pyodide 0.27.7, https://github.com/pyodide/pyodide,
Mozilla Public License 2.0. Bundled CPython/standard-library terms and Pyodide's
license are under vendor/pyodide. The unchanged pinned core distribution is
downloaded from its official GitHub release; see the source fetch script.

Emscripten compiler support is used in the WebAssembly build; its MIT/UIUC
and other third-party notices accompany the compiler distribution at
https://github.com/emscripten-core/emscripten/blob/3.1.74/LICENSE.
