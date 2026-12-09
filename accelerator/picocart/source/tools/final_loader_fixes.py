from pathlib import Path
p=Path('tools/algorithm.py');s=p.read_text().replace("(60,b'\\xfa r<>'+num(0)+b'\\xcb\\xe2'),(70,b'\\xef \"\"\\xaf')", "(60,b'\\xfa r\\xc9'+num(0)+b'\\xcb\\xe2'),(65,b'\\xfd '+num(49151)),(70,b'\\xef \"\"\\xaf')");p.write_text(s)
p=Path('tests/test_accelerator_packages.py');s=p.read_text().replace('assert len(blocks)==8 and cursor==len(tape)', "assert len(blocks)==8 and cursor==len(tape)\n assert b'\\xfa r\\xc9' in blocks[1] and b'49151' in blocks[1]");p.write_text(s)
p=Path('docs/protocol.md');s=p.read_text().replace('The supplied TS2068 host currently limits packages to the space below D000h, roughly 3.4 KB; the controller supports larger modules through another uploader.', 'The reusable uploader supports the full 16 KB limit using HOME 8000h–BFFFh for the source. The old bundled flight loader retains its smaller legacy buffer. Target envelopes add 32 bytes within the same 16 KB maximum.');s+='\n## Target-specific files and reusable loading\n\nCurrent accelerator files use `.apc`, `.amb` and reserved `.apv` families; see [accelerator-format.md](accelerator-format.md). The controller checks target, capability requirements and envelope checksum before activating a payload. The general `.amb` uploader streams the full file. Legacy raw `.mbp` uploads remain accepted. PicoCart has an additional mapped-memory transport and paired `.dck`/`.apc` storage workflow, described in [accelerators.md](accelerators.md).\n';p.write_text(s)
p=Path('docs/backends.md');s=p.read_text();a=s.index('Proposed backend:');b=s.index('## Three levels',a);s=s[:a]+'''The implemented backend is in `firmware/picocart/`. The stock menu selects an AROS `.dck`; core 0 validates its same-basename `.apc`, including target requirements and an optional cartridge-image fingerprint. A handshake establishes a mapped-memory mailbox and stable frame window. Core 1's normal read path is unchanged; its write policy can enable chunk 4 RAM after the bootstrap moves into HOME RAM. Rendering, validation and file I/O stay on core 0.

The Z80 executes its client and stack in C000h–DFFFh and copies from the DOCK window at 8000h–AFFFh into HOME display memory. READY and request/response sequence numbers transfer ownership. H from a menu-launched program enters BASIC standby; a fresh handshake reconnects the generic TSPico uploader. The module and display ABI remain shared with Megabank.

See [accelerators.md](accelerators.md) for installation and [accelerator-format.md](accelerator-format.md) for the format/mailbox. Frame timing, the documented EXROM coexistence behavior, Timex ROM startup, and USB responsiveness under load still require physical-board verification. The Z80 tests execute the actual uploader, joystick and cartridge-copy code, but not the complete ROM.

''' +s[b:];p.write_text(s)
p=Path('README.md');s=p.read_text().replace('# Megabank coprocessor flight laboratory v0.7','# Terrain Flight Demo v0.8');s=s.replace('A first working implementation for exploration, built against', 'An experimental accelerator framework and joystick-controlled terrain demo for Megabank and PicoCart, built against');a=s.index('## Hardware files');s=s[:a]+'''## Accelerator loading and joystick controls

See [the accelerator guide](docs/accelerators.md) for the current workflows. The v0.8 package includes:

- A general TSPico uploader for `.amb` (Megabank) and `.apc` (PicoCart), with upload-and-run TAPs for **Terrain Flight Demo** and a separate procedural pattern algorithm.
- A PicoCart firmware image that launches `Terrain Flight Demo.dck` with its paired `Terrain Flight Demo.apc` from the normal menu. `PATTERN.dck`/`.apc` is a second example.
- Native TS2068 joystick support on either port: left/right bank, forward pitches down, pull-back pitches up, fire adds throttle. Keyboard controls remain available; H returns to BASIC. The browser also accepts a USB gamepad.
- `.apv` as the reserved future PicoVideo accelerator file family, with no PicoVideo runtime supplied yet.

These are trusted ABI-1 routines, not arbitrary UF2 replacements. Both current controllers validate target headers and module checksums. Physical operation remains unverified; the real Z80 upload, joystick and menu-bootstrap instructions are exercised in software tests.

''' +s[a:];s=s.replace('Keyboard controls work without a joystick interface.', 'Native TS2068 joystick input is enabled by default for both ports; its AY direction bit is restored on exit. Keyboard controls also work without a joystick.');s=s.replace('Native TS2068 AY joystick and mouse adapters are future input backends, not claimed as tested.', 'Mouse input remains a future backend.');# Addresses are refreshed after final assembly below.
p.write_text(s)
