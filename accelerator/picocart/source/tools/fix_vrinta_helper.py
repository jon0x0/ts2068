from pathlib import Path
p=Path('third_party/picoem/crates/rp2350-emu/src/core/execute_fpu.rs');s=p.read_text().replace('        0b100 => val.round(),\n','',1);i=s.index('fn fpu_vrint(val:');j=s.index('    let rounded = match rmode {',i);s=s[:j]+s[j:].replace('    let rounded = match rmode {','    let rounded = match rmode {\n        0b100 => val.round(),',1);p.write_text(s)
