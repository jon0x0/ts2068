from pathlib import Path
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text();s=s.replace(' let before=emu.core_cycles(0);',' let before=emu.core_cycles(0);let mut tail=std::collections::VecDeque::new();let mut after_copy=false;',1)
s=s.replace('  emu.step().map_err', '''  if function=="present_frame"{
   if sym.get("memcpy").map(|v|v&!1)==Some(previous_pc){after_copy=true;}
   if after_copy {if tail.len()==48{tail.pop_front();}tail.push_back((previous_pc,emu.peek(previous_pc),emu.core(0).regs.r));}
  }
  emu.step().map_err''',1)
s=s.replace('eprintln!("fault regs {:08x?}, saved_return {:08x}",core.regs.r,emu.peek(0x20080ffc));','eprintln!("fault regs {:08x?}, saved_return {:08x}",core.regs.r,emu.peek(0x20080ffc));for (pc,op,r) in &tail {eprintln!("{pc:08x} {op:08x} r0={:08x} r1={:08x} r2={:08x} sp={:08x} lr={:08x}",r[0],r[1],r[2],r[13],r[14]);}',1);p.write_text(s)
