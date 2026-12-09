from pathlib import Path
p=Path('README.md');s=p.read_bytes();a=s.index(b'## Try the emulator first');b=s.index(b'## Accelerator loading',a)
s=s[:a]+b'''## Try the emulator first

The browser at http://127.0.0.1:8068 now defaults to **Execution-cycle model**. It executes the deployed ARM firmware graphics/compiler routines and the actual generated Z80 PUSH stream. Timing derives from CPU cycles at 150 MHz and 3.528 MHz with pipeline overlap; the screenshot-calibrated workload model is no longer used by the server. Desktop preview remains selectable. Hardware timing gaps (including contention and the full bus-serving core) remain; see docs/execution-cycles.txt.

On this workspace the server has been restarted. To rebuild/restart:

```
wsl bash tools/build_emulator.sh
wsl bash tools/build_cycle_runner.sh
python emulator/serve.py --wsl
```

Refresh the browser, click Start. O/P or left/right banks, Up Arrow pitches down, Down Arrow pitches up, Q/A pitch up/down and Space adds throttle. Modeled fps and actual host display fps are shown separately. Hardware measurements validate the model rather than setting its speed.

''' +s[b:];p.write_bytes(s)
p=Path('emulator/timing.py');s=p.read_text().replace('"""Work-calibrated estimate; not an ARM/Z80 cycle emulator."""','"""Historical calibration experiment. Not used by serve.py; see cycle_engine.py."""');p.write_text(s)
p=Path('tests/test_execution_cycles.py');s=p.read_text().replace(' for keys in [0,2]:',' frames=[]\n for keys in [0,2]:').replace('  print(timing,flush=True)','  frames.append(data)\n  print(timing,flush=True)').replace(" print('Actual ARM renderer/compiler", " assert frames[0][64:12352]!=frames[1][64:12352]\n print('Actual ARM renderer/compiler");p.write_text(s)
Path('emulator/picoem-revision.txt').write_text('8e20a82e64ef0a416e21af20edd964138ecd41be\n')
