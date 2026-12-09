from pathlib import Path
p=Path('tools/build.sh');p.write_text(p.read_text(),newline='\n')
p=Path('tools/package.py');s=p.read_text().replace("patched=bytearray(code);i=", "assert symbols['module']+len(module)<0xd000, 'Module overlaps client workspace/stack'\n    patched=bytearray(code);i=");p.write_text(s)
