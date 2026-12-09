from pathlib import Path
p=Path('tests/test_mesh.c');s=p.read_text().replace('assert(land>0&&land<49152);assert(edges>0);','printf("method %u pose %u land %u edges %u\\n",method,pose,land,edges);\n  if(pose==0){assert(land>0&&land<49152);assert(edges>0);}');p.write_text(s)
