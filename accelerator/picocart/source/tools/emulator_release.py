from pathlib import Path
p=Path('tools/build_emulator.sh');p.write_text(p.read_text(),newline='\n')
p=Path('README.md');s=p.read_text().replace('The emulator is currently served', 'For a newly extracted release, first run `wsl bash tools/build_emulator.sh` (host C compiler only; no Pico SDK required). The emulator is currently served');p.write_text(s)
p=Path('tools/release_accelerators.py');s=p.read_text().replace("'build_algorithm.sh',","'build_algorithm.sh','build_emulator.sh',");s=s.replace("for p in (ROOT/'host').glob('*.asm'):","for p in (ROOT/'emulator').glob('*'):\n if p.is_file():add(p.relative_to(ROOT).as_posix())\nfor p in (ROOT/'host').glob('*.asm'):");p.write_text(s)
