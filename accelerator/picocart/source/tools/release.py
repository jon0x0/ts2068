from pathlib import Path
import hashlib,json,zipfile
B=Path('build');names=['megabank-flight.uf2','flight.tap','flight-reference.tap','flight-low.tap','flight.mbp','flight-reference.mbp','flight-low.mbp','addresses.json','terrain-preview.png','banked-preview.png','VALIDATION.txt','palette64.png','ridge-comparison.png','close-ridge.png','aa-comparison.png','optimization-benchmark.json']
manifest={n:{'bytes':(B/n).stat().st_size,'sha256':hashlib.sha256((B/n).read_bytes()).hexdigest()} for n in names}
(B/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
with zipfile.ZipFile(B/'megabank-flight-v0.7.zip','w',zipfile.ZIP_DEFLATED) as z:
 for n in names+['manifest.json']:z.write(B/n,n)
 for n in ['README.md','docs/protocol.md','docs/backends.md','LICENSE','NOTICE.txt']:z.write(n,n)
print('Release archive and SHA-256 manifest written')
