import json,subprocess,struct,sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
result=subprocess.run([sys.argv[1] if len(sys.argv)>1 else str(root/'build/mbemu')],input=b'0 16 1\n',stdout=subprocess.PIPE,check=True)
assert len(result.stdout)==12368,'Rebuild with tools/build_emulator.sh'
work=list(struct.unpack_from('<III',result.stdout,12356))
profile={'description':'Approximate PicoCart/RP2350 calibration from user hardware photo, 2026-12-08; initial 128x96 scene used as workload reference. Not cycle accurate.',
 'stage_ms':[1168,474,60],'reference_work':work,'transfer_ms':85,
 'copy_tstates':258038,'cpu_hz':3500000}
(root/'emulator/timing_profile.json').write_text(json.dumps(profile,indent=2)+'\n')
print(profile)
