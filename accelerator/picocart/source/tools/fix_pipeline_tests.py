from pathlib import Path
p=Path('tests/test_picocart.c');s=p.read_text().replace(' puts("Pipelined immutable stream, explicit present, delta spans and compiled negotiation: PASS");',' puts("Pipelined immutable stream, explicit present, delta spans and compiled negotiation: PASS");\n unsigned before_hot=image[0xb105];').replace('assert(image[0xb105]==2);','assert(image[0xb105]==before_hot+1);');p.write_text(s)
p=Path('emulator/index.html');s=p.read_text(encoding='utf-8').replace('<option value="3">Triangle mesh', '<option value="4">20 fps target mesh — same display resolution</option><option value="3">Triangle mesh',1);p.write_text(s,encoding='utf-8')
p=Path('emulator/serve.py');s=p.read_text().replace('if quality!=3 else','if quality<3 else').replace("'0' if quality==3 else '1'","'0' if quality>=3 else '1'");p.write_text(s)
p=Path('tests/test_frame_loop.js');s=p.read_text().replace("payload.quality===3?","payload.quality>=3?");p.write_text(s)
