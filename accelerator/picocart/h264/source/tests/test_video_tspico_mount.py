"""Exercise LOAD_TPI from the actual local TSPico firmware, not our wire mock."""
import ast,types
from pathlib import Path
source=Path('../TS2068_TSPicoAnalysis/tmp/tspico-firmware-latest/src/TS/tspico.py')
tree=ast.parse(source.read_text(encoding='utf-8'))
functions=[n for n in tree.body if isinstance(n,ast.FunctionDef) and n.name in ['ResolveIndexName','LOAD_TPI']]
assert len(functions)==2
mounted=[]
ns={'TSP':types.SimpleNamespace(cur_path='/sd/TAP/STARWARS'),'files':['START.TAP','PV00.TAP','PV01.TAP'],
 'catalog':types.SimpleNamespace(has_wild=lambda s:'*' in s or '?' in s),
 'LISTING_CHECK':lambda:None,'MOUNT_FILE':lambda name:mounted.append(name) or True,'LOG':lambda *a:None,
 '_1_OK':1,'_2_R_Tape_load':2,'_3_F_Invalid_file':3,'_4_Q_Parameter':4}
exec(compile(ast.Module(body=functions,type_ignores=[]),str(source),'exec'),ns)
assert ns['LOAD_TPI']('/STARWARS/PV00.TAP')[2]==3
assert mounted==[]
assert ns['LOAD_TPI']('PV00.TAP')[2]==1
assert mounted==['/sd/TAP/STARWARS/PV00.TAP']
print('Actual TSPico LOAD_TPI: rejects absolute mount name; accepts basename in video directory: PASS')
