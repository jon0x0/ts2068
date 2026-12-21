"""Generate non-cryptographic frontend-copy checks for the cartridge bootstrap."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[1]
def sums(data):
    a=b=0
    for byte in data:a=(a+byte)&255;b=(b+a)&255
    return a,b
def main():
    name='loader' if '--loader' in sys.argv else 'client'
    data=(ROOT/f'build/doom/doom-{name}.bin').read_bytes()
    a,b=sums(data)
    out=ROOT/f'build/doom/generated/{name}-check.inc';out.parent.mkdir(parents=True,exist_ok=True)
    out.write_text(f'{name}_size equ {len(data)}\n{name}_check0 equ 0{a:02x}h\n{name}_check1 equ 0{b:02x}h\n',encoding='ascii')
    print(f'{name} copy check: {len(data)} bytes, sums {a:02x}/{b:02x}')
if __name__=='__main__':main()
