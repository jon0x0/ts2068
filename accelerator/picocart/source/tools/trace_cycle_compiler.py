from pathlib import Path
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text();s=s.replace('  let previous_pc=emu.core(0).regs.r[15];','''  let previous_pc=emu.core(0).regs.r[15];
  if function=="present_frame"&&sym.get("memcpy")==Some(&previous_pc){eprintln!("memcpy args {:08x?}",&emu.core(0).regs.r[..3]);}''',1)
s=s.replace('  let present=call(&mut emu,&symbols,"present_frame",&[],30_000_000)?;', '''  let mut diagnostic=read_ram(&mut emu,palette,64);diagnostic.extend(read_ram(&mut emu,frame,12288));
  fs::write(format!("{root}/build/cycle-render-only.ecm"),diagnostic).map_err(|e|e.to_string())?;
  let present=call(&mut emu,&symbols,"present_frame",&[],30_000_000)?;''',1);p.write_text(s)
