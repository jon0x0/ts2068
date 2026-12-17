"""Compare fixed ROM startup work, binding CPU state and screen to timing."""
import os, sys, struct, hashlib, json
from mailbox_driver import Firmware, root

firmware, label = sys.argv[1:3]
os.environ['QL_RUNTIME_FIRMWARE'] = str(root / firmware)
fw = Firmware(root / 'build/ajtaji/storage/QL2068.APC')
try:
    def packet(op, data=b'', publish=True):
        return fw.packet(bytes([0, op]) + data, publish)
    rom = (root / 'build/js.rom').read_bytes()
    packet(1, publish=False)
    for at in range(0, len(rom), 56):
        part = rom[at:at+56]
        packet(2, struct.pack('<HB', at, len(part)) + bytes(3) + part, False)
    packet(3, publish=False)
    elapsed = 0
    prompt = (root/'build/ql-smartfit.rgb').read_bytes()[148*512:164*512]
    assert len(prompt)==8192
    for i in range(800):
        before = fw.cycles
        packet(4, bytes([0, 16]), False)
        elapsed += fw.cycles-before
        if i % 10 == 9 and packet(6, bytes([64,144,0]))[64:8256] == prompt:
            print(label, 'boot prompt visible after batches', i+1, flush=True)
            break
        if i % 200 == 199:
            print(label, 'boot batches', i+1, flush=True)
    else:
        raise AssertionError("Boot prompt did not appear")
    state = packet(0)
    screen = bytearray()
    for y in range(0, 256, 16):
        screen += packet(6, bytes([max(0, y-176), min(y, 176), 0]))[64:8256]
    report = dict(label=label, arm_cycles=elapsed, modeled_seconds=elapsed/150000000,
                  guest_pc=int.from_bytes(state[8:12], 'little'),
                  guest_steps=int.from_bytes(state[16:20], 'little'),
                  guest_clocks=int.from_bytes(packet(12)[64:68], 'little'),
                  screen_sha256=hashlib.sha256(screen).hexdigest(),
                  batches=i+1, method='Reset to verified F1/F2 prompt, polled every 10 batches; excludes ROM upload, Z80 and screen presentation',
                  tested_artifacts={p:hashlib.sha256((root/p).read_bytes()).hexdigest()
                                    for p in [firmware+'.elf', 'build/ajtaji/storage/QL2068.APC']})
    (root / ('build/cpu-fast/boot-'+label+'.json')).write_text(json.dumps(report, indent=2)+'\n')
    print(report, flush=True)
finally:
    fw.close()
