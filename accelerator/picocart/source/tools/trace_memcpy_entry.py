from pathlib import Path
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text().replace('sym.get("memcpy")==Some(&previous_pc)','sym.get("memcpy").map(|v|v&!1)==Some(previous_pc)');s=s.replace('.step_quantum(64).build().map_err','.step_quantum(1).build().map_err',1);p.write_text(s)
