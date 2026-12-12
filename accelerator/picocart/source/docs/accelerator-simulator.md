# ARM+TS2068 AI in-browser development emulator

The ARM+TS2068 AI in-browser development emulator is a local tool for developing and reviewing ABI-2 applications without a connected PicoCart. Its browser window displays the result of executing the deployed Cortex-M33 module and runtime compiler in picoem, followed by the actual generated Z80 drawing instructions in TSRun. A Python server connects the two workers and supplies the 256×192 ULA+ ECM image to a browser or an AI tool's browser window.

| Component | Work performed |
| --- | --- |
| picoem RP2350 worker | Load the supplied firmware ELF/BIN, activate and relocate the APC, run INIT/RUN, and execute the shared PUSH compiler |
| TSRun Z80 worker | Execute the reusable HOME copy routine and generated DOCK instructions, verify return/SP/mapping, and compare both display planes byte-for-byte |
| Pipeline clock | Combine ARM instruction cycles at 150 MHz and Z80 T-states at 3.528 MHz with explicit prepare/draw overlap |
| Local browser UI | Show pixels, accept controls, and distinguish model frame rate from host display speed |

This is a function-level accelerator and display integration harness. It does not boot the complete dual-core PicoCart board or the TS2068 ROM. It does not model all bus/XIP/display contention, USB servicing or AY audio, and it is not an unrestricted cartridge emulator. The separate full-ROM and Fire client tests cover cartridge boot, the photo uploader, keyboard scanning, AY register writes and return to BASIC. The castle photo fixture in this harness uses the same bounded input service, but is driven by the host rather than the Fire Z80 upload loop. Do not present the browser session as evidence that those additional paths ran.

## Install the simulator

Download and extract `picocart-arm-ts2068-simulator-v0.1.zip` from the accelerator page. It includes source and the tested firmware ELF/BIN, generic client BIN/SYM, and unbound Terrain, Pattern and Fireplace Sim APC fixtures. These are development fixtures; the matching DCK/APC downloads are the hardware packages. No firmware installation or physical board is needed to run the simulator.

Use Linux, or Linux/WSL for the Rust worker on Windows. Requirements: Python 3.9+, Git, Node.js 18+, Rust/Cargo 1.88+ and a host C/linker toolchain. Dependencies are fetched from their upstream repositories; Cargo uses the included lockfile. The setup script pins picoem to `8e20a82e64ef0a416e21af20edd964138ecd41be`, applies `emulator/picoem-firmware-support.patch`, and pins TSRun to `3cfca24b184ebe6106f8e88f9edd94a660dfc68d`. It preserves existing modified checkouts. Dependency licenses remain upstream; Timex ROMs are not redistributed by this simulator archive.

From the extracted root on Linux/WSL:

```sh
python3 tools/setup_simulator.py
bash tools/build_cycle_runner.sh
python3 emulator/simulator.py --fire
```

Open `http://127.0.0.1:8069/` and click Start. For Terrain Flight, omit `--fire`. To serve from Windows with the worker built in WSL:

```text
python emulator/simulator.py --wsl --fire --node "C:\path\to\node.exe"
```

The server binds only to localhost. The browser must connect to that running server: GitHub Pages hosts downloads and documentation, not the native ARM worker. An AI tool can open the same local URL, operate the controls and capture screenshots. No Remote Desktop service is required.

## Keyboard and browser interface

Click **Start** before using the keyboard. Letter commands work in either case. **Stop** stops new frame requests and clears keyboard input; Start resumes the existing simulation. Switching away from the window releases keyboard input. There is no reset button: restart the local server for a fresh simulation. H-to-BASIC belongs to the cartridge client and is not a command in this browser harness.

### Fireplace Sim keyboard

| Key | Action |
| --- | --- |
| Q | Select the previous parameter; wraps from Draft to Scene |
| A | Select the next parameter; wraps from Scene to Draft |
| O / Left Arrow | Decrease the selected value; select the previous scene |
| P / Right Arrow | Increase the selected value; select the next scene |
| Up Arrow | Same as A: select the next parameter |
| Down Arrow | Same as Q: select the previous parameter |
| Space | Stoke the fire and throw embers, without showing the parameter interface |
| S | Cycle Sound off → Ember pops → Crackle + pops → Off; browser cycle mode shows the state but produces no AY audio |

Tap and release Q/A for each selection. Hold O/P to adjust numeric values continuously; scene and sound changes occur once per press. Arrow directions follow the shared joystick bit mapping, which is why Up selects the next parameter. The selected parameter starts at Draft.

| Parameter, in bar order | Default | Range or choices |
| --- | --- | --- |
| Draft | +0.50 | −2.00 to +2.00 |
| Fuel | 1.00 | 0.00 to 2.00 |
| Air / burn rate | 1.00 | 0.00 to 2.00 |
| Turbulence | 4.00 | 0.00 to 8.00 |
| Dynamics speed | 2.00× | 0.50× to 4.00×; changes simulation dynamics rather than display fps |
| Scene | Standard | Standard → Original castle → Generated castle → Stone with snow → Festive → Standard |

The in-picture overlay shows the selected label/value and six bars, with the selected bar marked. Parameter controls reveal it for three seconds of simulation time after the last adjustment. S displays the sound-mode message for about 2.5 seconds. Space leaves the interface hidden. Snow has its own timebase, independent of the fire-speed setting.

### Terrain Flight keyboard

| Key | Action |
| --- | --- |
| O / Left Arrow | Bank and turn left |
| P / Right Arrow | Bank and turn right |
| Q / Down Arrow | Pitch up / climb |
| A / Up Arrow | Pitch down / descend |
| Space | Add throttle while held; releasing lets speed decrease |

A connected browser gamepad also supplies shared joystick input: left/right banks or adjusts, stick/D-pad up sends the same bit as Up Arrow, down sends Down Arrow, and buttons 0–7 stoke or add throttle. The first connected pad is used; browser/gamepad mappings may vary. A held pad control is read again when Start resumes.

### Visible browser controls

| Control or readout | Purpose |
| --- | --- |
| Start / Stop | Run or stop frame requests; this is the browser harness pause control |
| Module selector | Without `--module` or `--fire`: Terrain Fast (default, value 4), Terrain Detail (3), Pattern (1), or Terrain Fast compatibility selector (2). A change reloads the module when the next frame is requested. Hidden for `--fire`; with a custom APC the file remains fixed |
| Execution-cycle model | The simulator's only timing mode; native desktop preview is a separate application |
| Loaded | Identifies the configured APC, or Terrain Flight when using the stock selector |
| RP / compile / Z80 | Modeled ARM rendering, PUSH compilation and Z80 drawing time in milliseconds |
| Modeled fps / host fps | Estimated pipeline throughput versus how quickly the host actually presents frames |
| Pixel display | The 256×192 ECM bitmap and attributes decoded through the 64-entry ULA+ palette |

This simulator does not offer the desktop preview's sliders, scene button or audio synthesis. In its Fire mode, use the keyboard and in-picture bars. There is no browser H exit or separate module-reset key.

### Fireplace desktop preview and cartridge interface

The separate preview on port **8070** has five sliders (Draft, Fuel, Air, Turbulence and Dynamics speed), a **Scene** cycle button, **Stoke**, **Pause / Resume**, and **Sound**. Space stokes and S cycles sound; Q/A/O/P and arrow-key controls are not wired into that desktop page. Its sound uses a WebAudio approximation activated by a user click or key. Its displayed simulation time and desktop updates/s are not ARM timings. The sliders and buttons remain on the webpage even when the simulated in-picture overlay hides.

On the actual Fireplace Sim cartridge, use **Q/A**, **O/P**, **Space** and **S** as above, or a native TS2068 joystick. **H** leaves the cartridge client and returns to BASIC standby. AY sound is available there; sound defaults off. The browser Start/Stop buttons and desktop Pause button are host controls, not extra cartridge keyboard commands.

## Use your own module

```sh
python3 emulator/simulator.py --module build/my-module.apc
```

Use an unbound ABI-2 APC compatible with the supplied runtime and generic ECM graphics client. Hardware companions are bound to their DCK; build an unbound package before using this harness. Custom input packets or application-specific clients need a corresponding driver, not just a renamed file. The current UI sends standard key bits: O/P (1/2), Q/A (4/8), Space (16), S (32). A JSON POST to `/frame` accepts `keys` (0–255) and `quality` (1–4); the response is palette64 + bitmap6144 + attributes6144 + render-time-u32, with modeled timing in `X-Timing-*` headers. Without an explicit APC, quality 4/2 selects Terrain Fast, 3 Terrain Detail, and 1 Pattern.

For Fireplace Sim, Q/A selects one of six parameters and O/P adjusts it. Select the sixth parameter to cycle the five scenes. Space stokes without showing the controls. S changes the sound metadata, but this cycle browser does not synthesize AY sound. The separate desktop preview (`python tools/fire_preview.py`, port 8070) runs the same fire C source natively and approximates audio; it is useful for visual iteration and does not execute ARM or measure RP2350 performance.

## Validate and interpret results

`python3 tests/test_simulator_http.py` checks real ARM execution, Z80 display equality, HTTP controls, both stock applications and malformed requests. `tests/test_fire_cycles.py` exercises fire scenes and sound metadata; its development-workspace test runner uses Windows/WSL. Full TS2068 ROM boot and AY/client checks remain separate tests and require TSRun with the appropriate user-provided ROM environment.

Retain the first-frame fill cost separately from cached updates. The model distinguishes ARM rendering, PUSH compilation, Z80 drawing, pipeline frame period and host fps. Faster or slower host display speed does not change the modeled CPU clocks. Physical board tests are still required for sustained operation and real frame timing.

The ARM emulator is [picoem](https://github.com/0x4D44/picoem); the Z80 emulator is Josef Jelinek's [TSRun](https://github.com/josef-jelinek/TSRun). See the included patch and pinned revisions when reproducing or updating the harness.
