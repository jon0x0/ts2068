"""Rebuild/check the bundled generic DCK from its included Pasmo sources."""
import os,re,subprocess,hashlib
from pathlib import Path
root=Path(__file__).resolve().parents[1]
pasmo=os.environ.get('PASMO','pasmo')
def assemble(source,name):
    subprocess.run([pasmo,str(root/source),str(root/f'build/{name}.bin'),str(root/f'build/{name}.sym')],cwd=root,check=True)
assemble('runtime/bootstrap/picocart_client.asm','picocart-client')
symbols=(root/'build/picocart-client.sym').read_text()
entry=int(re.search(r'cart_entry\s+EQU\s+0?([0-9A-F]+)H',symbols)[1],16)
length=(root/'build/picocart-client.bin').stat().st_size
(root/'build/picocart-client.inc').write_text(f'cart_entry EQU {entry}\nclient_length EQU {length}\n')
assemble('runtime/bootstrap/picocart_cart.asm','picocart-cart')
body=(root/'build/picocart-cart.bin').read_bytes();assert len(body)==16384
image=bytes([0,0,0,0,0,2,3,0,0])+body
assert image==(root/'runtime/bootstrap/COPROC.DCK').read_bytes()
(root/'build/rebuilt-COPROC.DCK').write_bytes(image)
print('PASS: generic bootstrap reproduces bundled COPROC.DCK',hashlib.sha256(image).hexdigest())
