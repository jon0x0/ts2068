from pathlib import Path
p=Path('third_party/picoem/crates/rp2350-emu/src/core/execute_fpu.rs');s=p.read_text();needle='    fn fpu_v8m_dp(&mut self, hw0: u16, hw1: u16) -> u32 {';s=s.replace(needle,needle+'''
        // VRINTM.F32: compiler-emitted floorf(), fixed rounding toward -inf.
        if (hw0 & 0xffbf) == 0xfebb && (hw1 & 0x0fd0) == 0x0a40 {
            let sd=vfp_sd(hw0,hw1);let sm=vfp_sm(hw1);
            let (value,flags)=fpu_vrint(self.regs.s[sm],0b10,self.regs.fpscr,false);
            self.regs.s[sd]=value;self.regs.fpscr|=flags;return 1;
        }
''',1);s=s.replace('// CP10 = single-precision, CP11 = double-precision (not present on RP2350).','// CP10 = F32 arithmetic; CP11 supports D-pair loads/stores, not F64 arithmetic.');p.write_text(s)
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text().replace('\\"quantum\\":64','\\"quantum\\":1');i=s.rfind('\n}');s=s[:i]+'''
 #[test]
 fn compiler_vrintm_floors_both_signs(){
  let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();
  emu.bus.atomics.set_halted(1);emu.core_mut(0).enable_coprocessor(10);
  emu.load_image(0x20080000,&[0xfb,0xfe,0x67,0x7a,0xfe,0xe7]);
  for (input,expected) in [(2.75f32,2.0f32),(-2.25,-3.0),(-0.0,-0.0),(f32::INFINITY,f32::INFINITY)]{
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.s[15]=input;c.regs.primask=1;}
   for _ in 0..10{if emu.core(0).regs.r[15]==0x20080004{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.s[15].to_bits(),expected.to_bits());
  }
 }
''' +s[i:];p.write_text(s)
