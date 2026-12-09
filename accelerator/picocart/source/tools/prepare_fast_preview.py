from pathlib import Path
s=Path('tools/mesh_preview.py').read_text().replace('[0,1,5,6]','[0,1,6]').replace("['ray','mesh']","['mesh','mesh-fast']").replace('4*420','3*420').replace("'build/mesh-comparison.png'","'build/mesh-fast-comparison.png'")
Path('tools/mesh_fast_preview.py').write_text(s)
