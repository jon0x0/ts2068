"""Split full-cartridge modeled time into CPU, display and other work."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
results = {}
for mode, folder in [('normal', 'storage-legacy-profile'), ('fast', 'storage-legacy-fast-profile')]:
    r = json.loads((root/'build/ajtaji'/folder/'arm-results.json').read_text())
    assert r['printed_four_verified']
    p, t = r['profile'], r['timing']
    assert sum(p['arm'].values()) == int(t['arm_cycles'])
    assert sum(p['z80'].values()) == t['z80_tstates']
    seconds = {phase: p['arm'].get(phase, 0)/150000000 + p['z80'].get(phase, 0)/3528000
               for phase in ['startup', 'input', 'cpu', 'display']}
    total = sum(seconds.values())
    assert abs(total-t['modeled_serial_seconds']) < 1e-9
    guest = t['guest_seconds']
    no_display = total-seconds['display']
    results[mode] = dict(
        guest_seconds=guest, phases_seconds=seconds,
        display_arm_seconds=p['arm']['display']/150000000,
        display_z80_seconds=p['z80']['display']/3528000,
        generated_push_seconds=p['push_tstates']/3528000,
        page_publication_arm_seconds=p['commands'].get('26:-', 0)/150000000,
        presentations=p['presentations'], push_pages=p['push_pages'],
        generated_code_bytes=p['push_code_bytes'], screen_bytes=r['display']['screen_bytes_written'],
        total_seconds=total, total_speed=guest/total,
        no_display_seconds=no_display, no_display_speed=guest/no_display,
        display_share_percent=100*seconds['display']/total,
        display_extra_time_percent=100*seconds['display']/no_display,
        average_display_ms=1000*seconds['display']/p['presentations'],
        method='Model at ARM 150 MHz + Z80 3.528 MHz; includes executed PUSH and mailbox work; excludes physical bus waits. No-display value subtracts measured display phase, not a separately paced headless run.',
        artifacts=r['tested_artifacts'])
print(json.dumps(results, indent=2))
(root/'build/ql-display-profile.json').write_text(json.dumps(results, indent=2)+'\n')
