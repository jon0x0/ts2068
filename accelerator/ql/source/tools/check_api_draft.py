"""Check agreed Williams storage budgets and design fixture consistency."""
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
data=json.loads((root/'docs/williams-modes-draft.json').read_text())
assert data['palette_entries']==16
assert data['format']=='INDEX4_MSB_FIRST'
for mode in data['modes']:
    stride=(mode['canvas_width']+1)//2
    assert mode['minimum_stride_bytes']==stride
    assert mode['page_bytes']==stride*mode['canvas_height']==38912
    assert mode['two_pages_bytes']==2*mode['page_bytes']==77824
    assert mode['visible_width']<=mode['canvas_width']
    assert mode['visible_height']<=mode['canvas_height']
    assert mode['visible_width']*mode['visible_height']//2==35040
    assert 'mode_id' not in mode and 'ports' not in mode
print('PASS: agreed Williams canvas, visible area, 16-colour packing and page budgets')
