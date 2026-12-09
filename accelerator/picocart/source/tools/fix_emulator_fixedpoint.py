from pathlib import Path
p=Path('third_party/picoem/crates/rp2350-emu/src/core/execute_fpu.rs');s=p.read_text();a=s.index('            (0b1010, 0) => {');b=s.index('            (0b1100, 0) => {',a)
s=s[:a]+'''            (0b1010 | 0b1011, _) => {
                // VCVT.F32.{S,U}{16,32} Sd,Sd,#fbits. Immediate bits
                // replace Sm; the source is the destination register.
                let width=if hw1&0x80!=0 {32u32}else{16};
                let immediate=(((hw1&15) as u32)<<1)|((hw1>>5)&1) as u32;
                if immediate>=width {self.pending_fault=Some(super::Fault::UsageFault);return 0;}
                let raw=self.regs.s[sd].to_bits();
                let signed=hw0&1==0;
                let integer=if signed {if width==16 {raw as i16 as f64}else{raw as i32 as f64}}
                            else if width==16 {raw as u16 as f64}else{raw as f64};
                let exact=integer*2f64.powi(-((width-immediate) as i32));
                let mut rounded=exact as f32;
                let approximate=rounded as f64;
                match fpscr_rmode(self.regs.fpscr){
                    1 if approximate<exact=>rounded=rounded.next_up(),
                    2 if approximate>exact=>rounded=rounded.next_down(),
                    3 if exact>=0.0&&approximate>exact=>rounded=rounded.next_down(),
                    3 if exact<0.0&&approximate<exact=>rounded=rounded.next_up(),
                    _=>{}
                }
                if rounded as f64!=exact {self.regs.fpscr|=FPSCR_IXC;}
                self.regs.s[sd]=rounded;1
            }
''' +s[b:];p.write_text(s)
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text();i=s.rfind('\n}');s=s[:i]+'''
 #[test]
 fn compiler_fixed_point_float_conversion(){
  for (hw0,hw1,raw,expected) in [(0xeefau16,0x7aefu16,(-5i32) as u32,-2.5f32),(0xeefb,0x7aef,5,2.5),(0xeefa,0x7a44,0xff80,-0.5),(0xeefb,0x7a44,128,0.5)]{
   let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();emu.bus.atomics.set_halted(1);emu.core_mut(0).enable_coprocessor(10);
   emu.load_image(0x20080000,&[hw0 as u8,(hw0>>8) as u8,hw1 as u8,(hw1>>8) as u8,0xfe,0xe7]);
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.primask=1;c.regs.s[15]=f32::from_bits(raw);}
   for _ in 0..20{if emu.core(0).regs.r[15]==0x20080004{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.s[15],expected);
  }
 }
''' +s[i:];p.write_text(s)
