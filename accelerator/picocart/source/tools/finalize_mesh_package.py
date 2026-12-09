from pathlib import Path
p=Path('tools/package_mesh_fast.py');lines=p.read_text().splitlines();p.write_text('\n'.join(line for line in lines if not line.startswith("p=Path('README.md');"))+'\n')
