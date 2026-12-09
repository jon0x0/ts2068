from pathlib import Path
p=Path('tests/test_runtime.c');s=p.read_text().replace('i<257','i<CP_PROGRAM_MAX+1');p.write_text(s)
p=Path('emulator/runtime.c');s=p.read_text().replace('putchar(cp_read(0x28+i));fflush(stdout);','putchar(cp_read(0x28+i));\n  fflush(stdout);');p.write_text(s)
