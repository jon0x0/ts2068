from pathlib import Path
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text().replace('xPSR={:08x}, cycles={elapsed}",core.regs.r[15],core.regs.xpsr','xPSR={:08x}, CFSR={:08x}, BFAR={:08x}, cycles={elapsed}",core.regs.r[15],core.regs.xpsr,core.ppb.cfsr,core.ppb.bfar');p.write_text(s)
