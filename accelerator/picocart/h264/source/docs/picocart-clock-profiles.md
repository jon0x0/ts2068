# PicoCart clock and cartridge-server profiles, v0.3

Clock-dependent server behaviour must be selected with the build profile. The
old OC200 v0.1 scaled a software delay loop; it also changed register allocation
and read/release timing. It has a reported menu-boot regression and is superseded
as a test candidate by this implementation. The user has confirmed that the
revised 200 and 252 MHz firmware works on their PicoCart. The 300 MHz profile
has also been reported working on this PicoCart; broader hardware qualification remains separate.

| Build | Core target | Flash divider / clock | Cartridge server |
|---|---|---|---|
| 150 MHz | 1.10 V default | 2 / 75 MHz | Original 150 MHz kernel |
| 200 MHz | 1.15 V | 4 / 50 MHz | Strobe-qualified read/write kernel |
| 252 MHz | 1.20 V | 4 / 63 MHz | Strobe-qualified read/write kernel |
| 300 MHz | 1.20 V initial trial | 6 / 50 MHz | Strobe-qualified read/write kernel |

```sh
bash tools/build_picocart_clock.sh 150
bash tools/build_picocart_clock.sh 200
bash tools/build_picocart_clock.sh 252
bash tools/build_picocart_clock.sh 300
```

Each profile has its own build directory and UF2 under
`build/picocart-clock-profiles/<MHz>/`. The compiler architecture flags are left
to the SDK. Clock selection is a main-source definition; flash timing belongs
to the boot-stage target. Unsupported clocks and conflicting global compiler
overrides are rejected. The old OC200 build script now selects the 200 profile.

The overclock kernel rechecks the request/address before read output and checks
the strobe again before enabling data. It releases output promptly on /RD,
/MREQ or /ROSCS ending; an arbitrary read-hold delay would be inappropriate
because /RD also changes the external data-buffer direction.

For writes, it keeps sampling while /WR, /MREQ and /ROSCS are active, then commits
the last active sample. It discards the first inactive sample, which may already
be floating behind the disabled buffer. This removes the fixed CPU-loop sampling
point. The RAM policy and mailbox API remain the same; writes commit at the end
of the strobe. Video park/resume markers and the existing accelerator ABI remain.

The default build is now 300 MHz / 1.20 V with the strobed server. MENU only
selects the cartridge menu; holding it at cold boot no longer selects 150 MHz.
The original 150 MHz kernel and an explicit 150 MHz build remain available for
clock-setup failure recovery and BOOTSEL reflashing. Stock recovery also restores
its own flash divider. A verified pre-update firmware-only UF2 and full flash
backup are saved under `build/picocart-fast-default/rollback`.

Clock setup runs before the physical cartridge buffer and bus core are enabled.
Failed/unexpected clock setup restores 150 MHz before using the stock kernel.
USB serial reports the selected build, configured clock, voltage and server.

GPIO waveform tests execute actual ARM server instructions at each clock, sweeping
phase, write-data arrival, strobe termination and short reads. These tests improve
coverage over USB tests but do not model all board propagation, metastability,
power ramp or CPU overclock stability. Compiles and model checks are not a claim
of hardware qualification. Repeated physical menu boots are the next test.

The overclock tests require all 256 strobe cases to pass. For the original
150 MHz server and clock-failure fallbacks, the test instead compares against the original
stock ELF: identical stress outcomes and no worse read response/release. The
late-data/instant-disconnect stress intentionally exceeds the original server's
sampling contract, so its retained failure counts are not a hardware failure
rate. Link placement can slightly improve the unchanged kernel's timing.

Validation commands (run after building the three profiles):

```sh
python tests/test_picocart_clock_profiles.py
python tests/test_picocart_profile_config.py
python tests/test_video_bus_gate.py
python tests/test_picocart_bus_profiles.py
python tools/check_picocart_profile_abi.py
```

The GPIO harness requires `bash tools/build_picocart_bus_trace.sh` first and the
original reference ELF in `build/video-runtime/build/picocart/`. Firmware build
and runtime dependencies are the same as the accompanying base-source snapshot.
The package includes this ELF/BIN pair in `SOURCE/stock-reference/` for restoring
that reference directory. Overlay `SOURCE/modified-runtime/` onto the extracted
base source's `build/video-runtime/` and place the supplied tools/tests in the
workspace root before rebuilding.

The known working video v0.2.2 150 MHz UF2 remains the recovery baseline.
The 200 and 252 MHz revisions have user-confirmed operation; the 300 MHz profile
must pass cold boots and sustained demo/video playback on the actual board.

For hardware qualification, test the revised 300 MHz UF2 with repeated
power-off/cold-start cycles at the TS2068, checking both the menu and Video
Services. Then verify both ECM and HDMI playback. Holding MENU must select the
original server at 150 MHz. Retain the recovery UF2 for BOOTSEL restoration.
No changes to the SD-card TAPs or the shared DCK/APC pair are needed.
