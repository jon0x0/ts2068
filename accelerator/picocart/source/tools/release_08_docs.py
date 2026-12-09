from pathlib import Path
import json,re
p=Path('README.md');s=p.read_text();a=json.loads(Path('build/addresses.json').read_text())
s=s.replace('POKE 49716,1',f"POKE {a['use_kempston']},1")
s=s.replace('copy_ticks` at 49710/49711',f"copy_ticks` at {a['copy_ticks']}/{a['copy_ticks']+1}")
s=s.replace('render_us` at 49712–49715',f"render_us` at {a['render_us']}–{a['render_us']+3}")
s=s.replace('The build uses', 'The build uses')
s += '\n## Current release\n\n`build/terrain-flight-demo-v0.8.zip` contains the two distinct device firmware images, PicoCart menu pairs, TSPico TAPs and the module-builder toolkit. Use [docs/accelerators.md](docs/accelerators.md) as the installation guide. Custom algorithm iteration only needs Python and an Arm GCC toolchain; prebuilt Z80 uploader/client templates are included. Rebuilding firmware additionally needs Pico SDK 2.2.0 with TinyUSB, a modern CMake, and Pasmo. Set PICO_SDK_PATH, CMAKE and PASMO for another machine. The Z80 execution tests use the adjacent TSRun checkout.\n'
p.write_text(s)
p=Path('docs/accelerators.md');s=p.read_text().replace('Outputs include `.elf`,', 'The optional third build-script argument is a numeric required-capability mask (default 1 for the ECM interface; the Terrain Flight Demo uses 3 to require the resident flight services too). Outputs include `.elf`,');p.write_text(s)
