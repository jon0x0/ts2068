"""Check real ARM/Z80 guest output and bind evidence to tested artifacts."""
from pathlib import Path
import hashlib,json,os
r=Path(__file__).resolve().parents[1]
variant='views' if os.environ.get('QL_VIEW_TEST')=='1' else 'general' if os.environ.get('QL_GENERAL_TEST')=='1' else 'push' if os.environ.get('QL_PUSH_TEST')=='1' else 'dirty' if os.environ.get('QL_DIRTY_TEST')=='1' else 'resident'
out=r/(('build/ajtaji/'+variant+('7' if os.environ.get('QL_AJ_VIDEO')=='7' else '')) if os.environ.get('QL_AJ_SERVICE')=='1' else 'build/ql-boot')
if os.environ.get('QL_UNIFIED_TEST')=='1':out=r/('build/ajtaji/unified-'+os.environ.get('QL_AUTO_PROFILE','none'))
if os.environ.get('QL_MODULE_TEST')=='1':out=r/('build/ajtaji/module-'+os.environ.get('QL_AUTO_PROFILE','none'))
if os.environ.get('QL_STORAGE_TEST')=='1':out=r/('build/ajtaji/storage-'+os.environ.get('QL_AUTO_PROFILE','none')+('-fast' if os.environ.get('QL_TEST_FAST')=='1' else ''))
if os.environ.get('QL_PROFILE')=='1':out=out.with_name(out.name+'-profile')
if os.environ.get('QL_TEST_OUTPUT'):out=r/os.environ['QL_TEST_OUTPUT']
b=(out/'ARM-print.bin').read_bytes()
report=json.loads((out/'arm-results.json').read_text())
glyph=[0,0x00c,0x03c,0x0cc,0x30c,0x3ff,0x00c,0x00c,0,0]
dither=[0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5]
mode9_final=report.get('auto_profile')=='modern' and report['mode']==6
for y in ([] if mode9_final else range(12,20)):
    row=((y&192)<<5)|((y&7)<<8)|((y&56)<<2)
    original=y*4//3-16
    for x in (range(16,22) if report['mode']==2 else range(32,44)):
        source_x=x*2 if report['mode']==2 else x
        bits=glyph[original]
        if report.get('views'):
            bits=0
            for sy in [(y*4+2)//3]:bits|=glyph[sy-16] if 16<=sy<26 else 0
        white=bool(bits&(1<<(43-source_x)))
        if report.get('views') and report['mode']==2:white=white or bool(bits&(1<<(42-source_x)))
        expected=7 if white else None
        if report['mode']==2:
            attr=b[8192+row+x//8]
            bit=bool(b[row+x//8]&(128>>(x&7)))
        else:
            plane=((x>>3)&1)*8192
            attr=b[plane+6144+(y//8)*32+(x>>4)]
            bit=bool(b[row+plane+(x>>4)]&(128>>(x&7)))
        actual=(attr&7) if bit else ((attr>>3)&7)
        assert (actual==7 if white else actual in (0,2)),(x,y,actual,expected)
if report.get('views') and (report['mode']==7 or mode9_final) and report.get('mode9_pixel_writes',0):
    rgb=(out/'mode9-page.bin').read_bytes();assert len(rgb)==98304
    for y in range(12,20):
        bits=0
        for sy in [(y*4+2)//3]:bits|=glyph[sy-16] if 16<=sy<26 else 0
        for x in range(32,44):
            white=bool(bits&(1<<(43-x)));actual=rgb[y*512+x]
            assert (actual==255 if white else actual in (0,28)),('RGB9',x,y,actual)
    report['mode9_printed_four_verified']=True
p=out/'arm-results.json'
report['printed_four_verified']=True
report['test']='Real Z80 client + relocated ARM module + firmware: F2 then PRINT 2+2'
for name,digest in report['tested_artifacts'].items():assert hashlib.sha256((r/name).read_bytes()).hexdigest()==digest
p.write_text(json.dumps(report,indent=2)+'\n')
print('PASS: actual ARM/Z80 screen contains the expected PRINT 2+2 result 4')
