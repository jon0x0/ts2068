from pathlib import Path
rows=[]
for quality in (1,2):
 for i in range(45):rows.append(f'{0 if i<15 else 2 if i<30 else 8} 33 {quality}\n')
Path('build/benchmark-scenarios.txt').write_text(''.join(rows))
p=Path('firmware/CMakeLists.txt');s=p.read_text().replace('pico_generate_pio_header', 'option(MB_ENABLE_AA "Enable optional skyline supersampling" OFF)\nif(MB_ENABLE_AA)\n    target_compile_definitions(megabank PRIVATE CP_ENABLE_AA)\nendif()\npico_generate_pio_header',1);p.write_text(s)
p=Path('emulator/index.html');s=p.read_text().replace('<span id="stats">Ready</span>', '<span id="stats">Ready · fast mode, anti-aliasing off</span>').replace(' · target 30 fps`',' · AA off · target 30 fps`');p.write_text(s)
