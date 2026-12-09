from pathlib import Path
p=Path('tools/build_algorithm.sh');s=p.read_text().replace('output_prefix=$2','output_prefix=$2\ncapabilities=${3:-1}').replace('--target megabank --output','--target megabank --requires "$capabilities" --output').replace('--target picocart --output','--target picocart --requires "$capabilities" --output');p.write_text(s,newline='\n')
p=Path('tools/build_accelerators.sh');s=p.read_text().replace('modules/flight.c build/terrain\n','modules/flight.c build/terrain 3\n');p.write_text(s,newline='\n')
