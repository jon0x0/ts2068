from pathlib import Path
p=Path('third_party/picoem/crates/rp2350-emu/src/core/execute_fpu.rs');s=p.read_text().replace('(hw0 & 0xffbf) == 0xfebb','(hw0 & 0xffbc) == 0xfeb8').replace('let (value,flags)=fpu_vrint(self.regs.s[sm],0b10,self.regs.fpscr,false);','let mode=match hw0&3 {0=>4,1=>0,2=>1,_=>2};\n            let (value,flags)=fpu_vrint(self.regs.s[sm],mode,self.regs.fpscr,false);').replace('        0b00 => val.round_ties_even(),','        0b100 => val.round(),\n        0b00 => val.round_ties_even(),',1)
a=s.index('            (0b1110, 0) => {');b=s.index('            _ => {',a)
s=s[:a]+'''            (0b1110 | 0b1111, _) => {
                // VCVT.{S,U}32.F32 Sd,Sd,#fbits (round toward zero).
                // The 16-bit destination variant remains unsupported.
                let immediate=(((hw1&15) as u32)<<1)|((hw1>>5)&1) as u32;
                if hw1&0x80==0 || immediate>=32 {self.pending_fault=Some(super::Fault::UsageFault);return 0;}
                let mut flags=0;let value=ftz_input_value(self.regs.fpscr,&mut flags,self.regs.s[sd]);
                let scaled=(value as f64)*2f64.powi((32-immediate) as i32);
                let rounded=scaled.trunc();let signed=hw0&1==0;
                let (lo,hi)=if signed {(-2147483648.0,2147483647.0)}else{(0.0,4294967295.0)};
                let result=if rounded.is_nan(){flags|=FPSCR_IOC;0}
                  else if rounded<lo {flags|=FPSCR_IOC;if signed {i32::MIN as u32}else{0}}
                  else if rounded>hi {flags|=FPSCR_IOC;if signed {i32::MAX as u32}else{u32::MAX}}
                  else {if rounded!=scaled{flags|=FPSCR_IXC;}if signed {rounded as i32 as u32}else{rounded as u32}};
                self.regs.fpscr|=flags;self.regs.s[sd]=f32::from_bits(result);1
            }
''' +s[b:];p.write_text(s)
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text();i=s.rfind('\n}');s=s[:i]+'''
 #[test]
 fn compiler_vrint_variants_and_float_to_fixed(){
  for (hw0,hw1,input,expected) in [(0xfef9u16,0x7a67u16,-2.5f32,(-2.0f32).to_bits()),(0xfef8,0x7a67,-2.5,(-3.0f32).to_bits()),(0xfefa,0x7a67,-2.5,(-2.0f32).to_bits()),(0xfeff,0x7aed,2.125,68),(0xfefe,0x7aed,-2.125,(-68i32) as u32)]{
   let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();emu.bus.atomics.set_halted(1);emu.core_mut(0).enable_coprocessor(10);
   emu.load_image(0x20080000,&[hw0 as u8,(hw0>>8) as u8,hw1 as u8,(hw1>>8) as u8,0xfe,0xe7]);
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.primask=1;c.regs.s[15]=input;}
   for _ in 0..20{if emu.core(0).regs.r[15]==0x20080004{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.s[15].to_bits(),expected);
  }
 }
''' +s[i:];# correct assembler opcode high for EEFF/EEFE conversions
s=s.replace('(0xfeff,0x7aed','(0xeeff,0x7aed').replace('(0xfefe,0x7aed','(0xeefe,0x7aed');p.write_text(s)
