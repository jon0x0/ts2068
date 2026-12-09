from pathlib import Path
p=Path('tests/compare_fit.c');s=p.read_text();s=s.replace('terrain_render(frame,i%2?2:1);','terrain_render(frame,argc>2?2:1);');p.write_text(s)
