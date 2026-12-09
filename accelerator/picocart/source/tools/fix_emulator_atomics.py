from pathlib import Path
p=Path('third_party/picoem/crates/rp2350-emu/src/core/execute_thumb32.rs');s=p.read_text();i=s.index('        // TBB/TBH:');s=s[:i]+'''        // ARMv8-M load-acquire / store-release, non-exclusive forms.
        // Unlike LDRD, the second register field is the fixed 0xF tag.
        let acquire=(hw0&0xfff0)==0xe8d0;let release=(hw0&0xfff0)==0xe8c0;
        let kind=hw1&0x0fff;
        if (acquire||release)&&matches!(kind,0x0f8f|0x0f9f|0x0faf){
            let rn=(hw0&15) as usize;let rt=((hw1>>12)&15) as usize;let address=self.regs.r[rn];
            if rt==15||rn==15{return self.thumb32_undefined(hw0,hw1,bus);}
            if acquire{
                self.regs.r[rt]=match kind{0x0f8f=>self.bus_read8(address,bus) as u32,0x0f9f=>self.bus_read16(address,bus) as u32,_=>self.bus_read32(address,bus)};return 2;
            }
            match kind{0x0f8f=>self.bus_write8(address,self.regs.r[rt] as u8,bus),0x0f9f=>self.bus_write16(address,self.regs.r[rt] as u16,bus),_=>self.bus_write32(address,self.regs.r[rt],bus)};return 1;
        }

''' +s[i:];p.write_text(s)
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text();i=s.rfind('\n}');s=s[:i]+'''
 #[test]
 fn mailbox_acquire_release_preserves_pc_and_transfer_width(){
  for (kind,expected) in [(0x8fu8,0xaabbcc44u32),(0x9f,0xaabb3344),(0xaf,0x11223344)]{
   let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();emu.bus.atomics.set_halted(1);
   // STL{B,H,word} r3,[r2]; LDA{B,H,word} r4,[r2]; B .
   emu.load_image(0x20080000,&[0xc2,0xe8,kind,0x3f,0xd2,0xe8,kind,0x4f,0xfe,0xe7]);emu.poke(0x20080100,0xaabbccdd);
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.primask=1;c.regs.r[2]=0x20080100;c.regs.r[3]=0x11223344;}
   for _ in 0..30{if emu.core(0).regs.r[15]==0x20080008{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).regs.r[15],0x20080008);assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.peek(0x20080100),expected);
   assert_eq!(emu.core(0).regs.r[4],match kind{0x8f=>0x44,0x9f=>0x3344,_=>0x11223344});
  }
 }
''' +s[i:];p.write_text(s)
