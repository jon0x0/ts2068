from pathlib import Path
p=Path('firmware/picocart/coproc'+'essor_cart.c');s=p.read_text().replace('needs_module,detach;','needs_module,detach,store_seen;').replace('static uint32_t pending_hash,applied_hash,cart_hash;', 'static uint32_t cart_hash,store_hash;').replace('static unsigned pending_length,applied_length;', 'static unsigned store_length;').replace('applied_hash=0;applied_length=0;', 'store_seen=false;');s=s.replace('if(r==1){pending=hash!=applied_hash||length!=applied_length;pending_hash=hash;pending_length=length;}\n  else pending=false;', 'if(r==1){if(!store_seen||hash!=store_hash||length!=store_length)pending=true;store_seen=true;store_hash=hash;store_length=length;}\n  else{pending=false;store_seen=false;}');s=s.replace('applied_hash=pending_hash;applied_length=pending_length;generation++;needs_module=false;', 'generation++;needs_module=false;');p.write_text(s)
p=Path('tests/test_picocart.c');s=p.read_text().replace(' bind_cart("NOFILE.DCK");', ''' ref[6]=2;n=wrap(container,"APC1",ref,sizeof ref,1,binding);file("ONE.APC",container,n);bind_cart("ONE.DCK");
 ref[6]=1;n=wrap(container,"APC1",ref,sizeof ref,1,0);assert(command(1)==0);memcpy(image+0x8000,container,n);image[0xb114]=n;image[0xb115]=0;assert(command(5)==0);assert(command(2)==0);generation=image[0xb105];
 pc_store_request();pc_poll();assert(command(3)==2);assert(image[0xb105]==generation); // unchanged file does not replace explicit host upload
 bind_cart("NOFILE.DCK");''');p.write_text(s)
for p in Path('tools').glob('*.py'):
 s=p.read_text();updated=s.replace('APV1','APV1').replace('.apv','.apv')
 if updated!=s:p.write_text(updated)
