from pathlib import Path
p=Path('third_party/picoem/crates/rp2350-emu/src/core/execute_thumb32.rs');s=p.read_text();i=s.index('// TBB/TBH:');j=s.index('            let base = self.regs.r[rn];',i);s=s[:j]+s[j:].replace('            let base = self.regs.r[rn];','            let base = if rn==15 {self.read_pc()} else {self.regs.r[rn]};',1);p.write_text(s)
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text();i=s.rfind('\n}');s=s[:i]+'''
 #[test]
 fn table_branch_uses_architectural_pc_even_when_halfword_aligned(){
  let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();emu.bus.atomics.set_halted(1);
  emu.load_image(0x20080000,&[1,0x20,0xdf,0xe8,0,0xf0,3,5,0,0xbf,0,0xbf,11,0x21,0xfe,0xe7,22,0x21,0xfe,0xe7]);
  for _ in 0..2{
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.primask=1;c.regs.r[1]=0;}
   for _ in 0..40{if emu.core(0).regs.r[15]==0x20080012{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.r[1],22);
  }
 }
''' +s[i:];p.write_text(s)
