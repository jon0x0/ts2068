"""Create the small original bitmap font and pair diagnostic DCKs with APCs."""
from pathlib import Path
import argparse,hashlib,json,shutil
root=Path(__file__).resolve().parents[1]
glyphs={
'A':'0E11111F111111','B':'1E11111E11111E','C':'0E11101010110E','D':'1E11111111111E',
'E':'1F10101E10101F','F':'1F10101E101010','G':'0E11101711110F','H':'1111111F111111',
'I':'0E04040404040E','J':'0702020212120C','K':'11121418141211','L':'1010101010101F',
'M':'111B1515111111','N':'11191513111111','O':'0E11111111110E','P':'1E11111E101010',
'Q':'0E11111115120D','R':'1E11111E141211','S':'0F10100E01011E','T':'1F040404040404',
'U':'1111111111110E','V':'11111111110A04','W':'11111115151B11','X':'11110A040A1111',
'Y':'11110A04040404','Z':'1F01020408101F',
'0':'0E11131519110E','1':'040C040404040E','2':'0E11010204081F','3':'1E01010601011E',
'4':'02060A121F0202','5':'1F10101E01011E','6':'0E10101E11110E','7':'1F010204080808',
'8':'0E11110E11110E','9':'0E11110F01010E',':':'00040400040400','.':'00000000000C0C',
'-':'0000001F000000','/':'01020204080810',' ':'00000000000000'}
def font():
    data=bytearray(128*8)
    for character,rows in glyphs.items():
        bits=bytes.fromhex(rows);assert len(bits)==7
        data[ord(character)*8:ord(character)*8+8]=bytes([0])+bytes(v<<2 for v in bits)
    (root/'build/diagnostic-font.bin').write_bytes(data)
def pair():
    body=(root/'build/diagnostic-cart.bin').read_bytes();assert len(body)==16384
    client=(root/'build/diagnostic-client.bin').read_bytes();assert len(client)<0x1800
    dck=bytes([0,0,0,0,0,2,3,0,0])+body
    output=root/'build/diagnostics';output.mkdir(exist_ok=True)
    manifest={}
    for name,apc in [('MEMTEST','memory-probe-v2.3.apc'),('RSCHECK','resource-probe-v2.2.apc')]:
        (output/f'{name}.DCK').write_bytes(dck)
        shutil.copy2(root/'build'/apc,output/f'{name}.APC')
        for extension in ('DCK','APC'):
            path=output/f'{name}.{extension}'
            manifest[path.name]={'bytes':path.stat().st_size,'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}
    (output/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print('Built MEMTEST and RSCHECK DCK/APC pairs')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('operation',choices=['font','pair']);a=p.parse_args()
    (root/'build').mkdir(exist_ok=True)
    font() if a.operation=='font' else pair()
