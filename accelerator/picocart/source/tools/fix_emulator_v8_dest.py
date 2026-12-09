from pathlib import Path
p=Path('third_party/picoem/crates/rp2350-emu/src/core/execute_fpu.rs');s=p.read_text();s=s.replace('        // The 0xFE family encodes D at hw0[4].','        // D is hw0[6]; VSEL condition is hw0[5:4].');s=s.replace('        let d = ((hw0 >> 4) & 1) as usize;','        let d = ((hw0 >> 6) & 1) as usize;',1);s=s.replace('let cc = (hw0 >> 5) & 0x3;','let cc = (hw0 >> 4) & 0x3;',1);s=s.replace('} else if (hw0 >> 5) & 0x3 == 0 {','} else if (hw0 >> 4) & 0x3 == 0 {',1);p.write_text(s)
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text();i=s.rfind('\n}');s=s[:i]+'''
 #[test]
 fn compiler_maxnum_and_minnum_write_odd_destination(){
  let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();
  emu.bus.atomics.set_halted(1);emu.core_mut(0).enable_coprocessor(10);
  emu.load_image(0x20080000,&[0xc6,0xfe,0x27,0xda,0xc6,0xfe,0x67,0xea,0xfe,0xe7]);
  {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.primask=1;c.regs.s[12]=4.0;c.regs.s[15]=-2.0;c.regs.s[26]=99.0;}
  for _ in 0..20{if emu.core(0).regs.r[15]==0x20080008{break;}emu.step().unwrap();}
  assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.s[27],4.0);assert_eq!(emu.core(0).regs.s[29],-2.0);assert_eq!(emu.core(0).regs.s[26],99.0);
 }
 #[test]
 fn vsel_condition_bits_do_not_overlap_destination(){
  for (hw0,hw1,flags,dest) in [(0xfe01u16,0x0a02u16,1u32<<30,0usize),(0xfe51,0x0a02,1<<28,1),(0xfe61,0x1a02,(1<<31)|(1<<28),3),(0xfe71,0x2a02,0,5)]{
   let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();emu.bus.atomics.set_halted(1);emu.core_mut(0).enable_coprocessor(10);
   let code=[hw0 as u8,(hw0>>8) as u8,hw1 as u8,(hw1>>8) as u8,0xfe,0xe7];emu.load_image(0x20080000,&code);
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.xpsr=(1<<24)|flags;c.regs.primask=1;c.regs.s[2]=11.0;c.regs.s[4]=22.0;}
   for _ in 0..20{if emu.core(0).regs.r[15]==0x20080004{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.s[dest],11.0);
  }
 }
''' +s[i:];p.write_text(s)
