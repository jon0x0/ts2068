"""Generate a 68000-only candidate without editing the pinned upstream files.

Fold only explicit CPU-model comparisons. Unsupported later-family opcodes
still take the core's existing 68000 illegal-instruction paths.
"""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
source = root / 'third_party/rocket68'
destination = root / 'build/rocket68-68000'
pattern = re.compile(r'cpu->model\s*(==|!=|>=|<=|<|>)\s*(M68K_MODEL_68000|M68K_MODEL_68010)')

def fold(match):
    rhs = 0 if match[2] == 'M68K_MODEL_68000' else 1
    return str(int({'==':0==rhs, '!=':0!=rhs, '>=':0>=rhs,
                    '<=':0<=rhs, '<':0<rhs, '>':0>rhs}[match[1]]))

count = 0
for path in [source / 'include/m68k.h', *(source / 'src/m68k').glob('*.[ch]')]:
    text = path.read_text()
    text, n = pattern.subn(fold, text)
    count += n
    # ABI-2 allocations guarantee 16-byte alignment, not cache-line alignment.
    text = text.replace('_Alignas(64)', '_Alignas(8)')
    out = destination / path.relative_to(source)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(text)
print(f'Generated 68000-only candidate: folded {count} model comparisons')
