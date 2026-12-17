from pathlib import Path
import hashlib,json
root=Path(__file__).resolve().parents[1]
manifest=json.loads((root/'release-manifest.json').read_text())
pairs={'firmware/PicoCart_Runtime_2.3_Experimental.uf2':'build/picocart-runtime-v2.3-experimental.uf2'}
for name in ('MEMTEST','RSCHECK'):
    for extension in ('DCK','APC'):pairs[f'cartridges/{name}.{extension}']=f'build/diagnostics/{name}.{extension}'
pairs['build/ql-probe-v2.2.apc']='build/ql-probe-v2.2.apc'
result={'passed':True,'checked':'installable firmware and modules rebuilt from extracted source',
        'elf_debug_paths_compared':False,'artifacts':{}}
for expected,rebuilt in pairs.items():
    digest=hashlib.sha256((root/rebuilt).read_bytes()).hexdigest()
    assert digest==manifest['files'][expected]['sha256'],f'reproduction mismatch: {expected}'
    result['artifacts'][expected]=digest
(root/'build/reproduction-results.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
