from pathlib import Path
p=Path('third_party/picoem/crates/rp2350-emu/src/core/execute_fpu.rs');s=p.read_text();s=s.replace('        if coproc == 11 {\n            // Double-precision not present on RP2350','''        if coproc == 11 && (hw0 & 0xfe00) != 0xec00 {
            // F64 arithmetic is absent. D-register load/store aliases are
            // nevertheless legal: D0..D15 alias pairs of S0..S31.''',1)
s=s.replace('        let sd = vfp_sd(hw0, hw1);\n        let imm8 = (hw1 & 0xFF) as u32;', '''        let double_alias = ((hw1 >> 8) & 0xf) == 11;
        let sd = if double_alias {
            ((((hw0 >> 6) & 1) as usize * 16) + ((hw1 >> 12) & 15) as usize) * 2
        } else { vfp_sd(hw0, hw1) };
        let imm8 = (hw1 & 0xFF) as u32;
        if double_alias && (sd >= 32 || (!(p == 1 && w == 0) && (imm8 & 1 != 0 || sd + imm8 as usize > 32))) {
            return self.thumb32_undefined(hw0, hw1, bus);
        }''',1)
needle='''            if l != 0 {
                // VLDR.32''';assert needle in s
s=s.replace(needle,'''            if double_alias {
                if l != 0 {
                    self.regs.s[sd] = f32::from_bits(self.bus_read32(addr,bus));
                    self.regs.s[sd+1] = f32::from_bits(self.bus_read32(addr.wrapping_add(4),bus));
                    return 3;
                }
                self.bus_write32(addr,self.regs.s[sd].to_bits(),bus);
                self.bus_write32(addr.wrapping_add(4),self.regs.s[sd+1].to_bits(),bus);
                return 2;
            }
            if l != 0 {
                // VLDR.32''',1);p.write_text(s)
