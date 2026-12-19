// Execute the real Z80 player with banked SRAM, TSPico TAP transport,
// command ownership and PUSH code produced by the actual C compiler.
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..'),dir=path.resolve(process.argv[2]||'build/picocart-video-smoke');
const scenario=process.argv[3]||'normal';
const ctx={};vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/TSRun/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80,irqZ80}',ctx);
const {createZ80,runZ80,irqZ80}=ctx.api,sy={};
for(const m of fs.readFileSync(path.join(dir,'player.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))sy[m[1]]=parseInt(m[2],16);
const manifest=JSON.parse(fs.readFileSync(path.join(dir,'manifest.json'))),hdmi=manifest.output_mode==='hdmi256';
const movie=fs.readFileSync(path.join(dir,'movie.pcv')),preview=fs.readFileSync(path.join(dir,hdmi?'preview.rgb':'preview.ecm')),pushes=fs.readFileSync(path.join(dir,hdmi?'bands.bin':'pushes.bin'));
const hdmiPages=[new Uint8Array(98304),new Uint8Array(98304)];let hdmiBand=0,hdmiWrites=0;
const generic=manifest.services==='PicoCart Video Services';let configured=false;
const looping=!!manifest.loop;
const ram=new Uint8Array(65536),cart=new Uint8Array(65536),sram=new Uint8Array(4194304),mb=new Uint8Array(256),pv=new Uint8Array(256);
ram.set(fs.readFileSync(path.join(dir,'player.bin')),0xc000);ram[101]=generic?0x26:0x25;
ram.set([0xfb,0xc9],0x38); // HOME IM1 during loading
for(let i=0x6000;i<0x8000;i++)ram[i]=(i*17+3)&255;
const saved=Buffer.from(ram.subarray(0x6000,0x8000));
mb[0x12]=0xa5;mb[0x13]=0x5a;mb[0x14]=65;mb[0x15]=64;mb[0x16]=4;for(let i=0;i<8;i++)mb[8+i]=i;
if(scenario==='busy-owner')mb[5]=65;
if(scenario==='no-board'){mb[0x12]=255;mb[0x13]=255;}
pv[0x51]=1;pv[0x53]=0x80;pv[0x43]=5;pv[0x52]=2;for(let i=0;i<64;i++)pv[i]=i;const savedPV=Buffer.from(pv);
if(scenario==='vga-space-stop')for(let i=0x50;i<=0x53;i++){pv[i]=255;savedPV[i]=255;}
let hsr=0,selMB=0,selPV=0,clock={tstates:0,stepAdded:0},cpu,frame=0,drawn=0,ack=0,packet=[],streamPos=32;
let phase='idle',pre=[],queue=[],body=[],tapePage=0,flag=0,mounts=[],bulk=0,display=false,failed=false,playStart=0,currentDirectory='/',directoryChanges=0;
let cartParked=false,parks=0,cartIOSelect=0,border=7;
let loadClockStart=null;
if(scenario==='already-in-directory')currentDirectory='/'+manifest.directory;
function physical(a){let c=a>>13,o=mb[c];return (hsr&(1<<c))&&o>=65&&o<129?((o-65)*8+mb[c+8])*8192+(a&8191):-1;}
function tapeOut(v){
 if(phase==='pre'){
  pre.push(v);if(pre.length!==10)return;
  assert.equal(pre.reduce((a,b)=>a^b,0),0);flag=pre[0];
  if(flag===66){assert.equal(pre[2],ram[101]);queue=[1];body=[];phase='command';return;}
  let data;
  if(flag===0){data=Buffer.alloc(17,32);data[0]=3;data.write(`PV${String(tapePage+(scenario==='wrong-order'?1:0)).padStart(4,'0')}`,1);data.writeUInt16LE(8192,11);data.writeUInt16LE(0x8000,13);}
  else {data=Buffer.alloc(8192);movie.copy(data,0,tapePage*8192,(tapePage+1)*8192);}
  assert.equal(pre[7]+256*pre[8],data.length);queue=[1,flag,...data,data.reduce((a,b)=>a^b,flag)^(scenario==='bad-crc'?1:0)];phase='echo';
 }else if(phase==='command'){
  body.push(v);if(body.length!==pre[7]+256*pre[8]+4)return;
  assert.equal(body.reduce((a,b)=>a^b,0),0);const name=Buffer.from(body.slice(3,-1)).toString();
  if(generic&&pre[1]===0){assert.equal(name,`tpi:cd /${manifest.directory}`);directoryChanges++;currentDirectory='/'+manifest.directory;queue=[0x81,scenario==='missing-directory'?3:1,...Buffer.from('Directory changed'),0];phase='tail';return;}
  assert.equal(pre[1],1);
  if(generic){assert.equal(currentDirectory,'/'+manifest.directory);assert(!name.slice(4).includes('/'),'LOAD_TPI only looks up a filename in the current listing');assert.equal(name,`tpi:PV${String(Math.floor(tapePage/(manifest.pages_per_part||8))).padStart(2,'0')}.TAP`);}
  else assert.equal(name,`tpi:/${manifest.directory}/PV${String(Math.floor(tapePage/(manifest.pages_per_part||8))).padStart(2,'0')}.TAP`);
  mounts.push(name);queue=[scenario==='missing-part'?3:1];phase='tail';
 }else if(phase==='echo'){assert.equal(v,flag);phase='crc';}
 else if(phase==='crc'){assert.equal(v,scenario==='bad-crc'?1:0);queue=[1];phase='tail';if(flag===255)tapePage++;}
 else assert.fail('TSPico phase '+phase);
}
function command(){
 const cmd=cart[0xb110],n=cart[0xb114]+256*cart[0xb115];
 assert.equal(cart[0xb111],(ack+1)&255);ack=cart[0xb111];
 if(cmd===29){
  assert(n>=4&&n<=4096);bulk++;let op=cart[0x8001],bytes=cart[0x8002]+256*cart[0x8003];
  if(generic)cart.set(Buffer.from(scenario==='wrong-service'?'VDS1':'VSV1'),0xb130);
  if(op===1){packet=[];configured=false;frame=0;streamPos=32;loadClockStart=null;}
  else if(op===2){assert.equal(n,bytes+4);packet.push(...cart.slice(0x8004,0x8004+bytes));}
  else if(op===4){
   assert(generic);const cfg=Buffer.from(packet);assert.equal(cfg.length,72);assert.equal(cfg.subarray(0,4).toString(),hdmi?'PVC2':'PVC1');assert.equal(cfg.readUInt16LE(4),manifest.width);assert.equal(cfg.readUInt16LE(6),manifest.height);assert.deepEqual(cfg.subarray(8),fs.readFileSync(path.join(dir,'palette.bin')));packet=[];configured=true;
  }
  else if(op===3){let len=movie.readUInt16LE(streamPos);streamPos+=2;assert.deepEqual(Buffer.from(packet),movie.subarray(streamPos,streamPos+len),`AU ${frame}`);streamPos+=len;packet=[];if(scenario==='decode-error')cart[0xb134]=1;}
  if(hdmi&&op===3)frame++;
  if(hdmi&&op===8){assert.equal(bytes,3);hdmiBand=cart[0x8004];assert(hdmiBand<18);assert.equal(cart[0x8005]+256*cart[0x8006],sy.compiled_sp);}
  if(generic){cart[0xb135]=configured?1:0;cart[0xb136]=manifest.width;cart[0xb137]=manifest.height;}
  if(op===6||op===7){if(loadClockStart===null)loadClockStart=clock.tstates;cart[0xb136]=84;cart[0xb137]=op===6?77:109;new DataView(cart.buffer).setUint32(0xb138,Math.floor((clock.tstates-loadClockStart)*(op===6?1:1000)/3528000),true);}
 }else if(cmd===12){assert.equal(n,64);assert(cart.subarray(0xb180,0xb1c0).every(v=>v===0));}
 else if(cmd===3){
  if(hdmi){const at=((frame-1)*18+hdmiBand)*12288;cart.set(pushes.subarray(at,at+12288),0x8000);}
  else{assert(frame<manifest.frames);const blob=pushes.subarray(frame*65536,(frame+1)*65536);
  cart.set(blob.subarray(0,0x4000),0);cart.set(blob.subarray(0x8000,0xb000),0x8000);
  cart.set(preview.subarray(0,64),0xb140);frame++;}
 }else assert.equal(cmd,11);
 cart[0xb102]=2;cart[0xb103]=0;cart[0xb104]=ack;
}
const bus={
 read(a){let p=physical(a);if(p>=0){if(generic)assert(cartParked,'PicoCart would also drive this DOCK SRAM read');return sram[p];}if(hsr&(1<<(a>>13))){assert(!cartParked,'cart read while parked');return cart[a];}return ram[a];},
 write(a,v){if(hdmi&&a<0x4000&&pv[0x52]>=1&&pv[0x52]<=6){assert.equal(hsr&(1<<(a>>13)),0,'HDMI destination must remain HOME');assert.equal(pv[0x53],0);hdmiPages[pv[0x51]][(pv[0x52]-1)*16384+a]=v;hdmiWrites++;}
  let p=physical(a);if(p>=0){if(generic)assert(cartParked,'PicoCart would also receive this DOCK SRAM write');sram[p]=v^(scenario==='sram-corrupt'&&p===63?1:0);return;}
  if(hsr&(1<<(a>>13))){cart[a]=v;
   if(a===0xb1ff&&Buffer.from(cart.subarray(0xb1f8,0xb200)).toString()==='MBSTART!'){cart[0xb100]=0xc7;if(scenario!=='no-extension')cart.set(Buffer.from('VID1'),0xb12c);if(generic&&scenario!=='no-yield')cart.set(Buffer.from('YLD1'),0xb128);}
   if(a===0xb111)command();
  }else if(a>=0x4000)ram[a]=v;
 },
 ioRead(p){
  if((p&255)===0x0f)return phase==='idle'||phase==='pre'&&!pre.length?255:247;
  if((p&255)===0x0e){assert(queue.length,'empty FIFO');let v=queue.shift();if(phase==='tail'&&!queue.length)phase='idle';return v;}
  if((p&255)===0xfc)return mb[selMB];if((p&255)===0xf4)return hsr;
  if(p===0xff3b)return pv[selPV];
  if((p&255)===0x20)return scenario==='stuck-sync'?255:clock.tstates%58800<224?0:128;
  if(p===0xdffe)return scenario==='cancel'?255:239; // Y confirmation
  if(p===0x7ffe&&(scenario==='cancel'||failed||['space-stop','vga-space-stop','already-in-directory'].includes(scenario)&&drawn>=1||scenario==='normal'&&looping&&drawn>=manifest.frames||scenario==='loop'&&drawn>=manifest.frames+2||scenario==='cancel-loading'&&ram[sy.load_page]>=1))return 254;
  return 255;
 },
 ioWrite(p,v){
  if((p&255)===0xfe)border=v&7;
  if((p&255)===0x0f){assert.equal(v,3);phase='pre';pre=[];queue=[];}
  else if((p&255)===0x0e)tapeOut(v);
  else if((p&255)===0xfd){selMB=v;cartIOSelect=(p>>8)&255;}
  else if((p&255)===0xfc){if(selMB===0x1f){assert.equal(cartIOSelect,0x1f);assert.equal((p>>8)&255,v,'immediate OUT must echo the marker in the address high byte');assert([0,0xa5].includes(v));cartParked=((p>>8)&255)===0xa5;if(cartParked)parks++;}else{mb[selMB]=v;if(selMB<8)mb[8+selMB]=selMB;}}
  else if((p&255)===0xf4)hsr=v;
  else if(p===0xbf3b)selPV=v;
  else if(p===0xff3b){
   if(hdmi&&selPV===0x50&&hdmiWrites&&!failed){assert.equal(hdmiWrites,98304,'page must be complete before flip');const at=drawn%manifest.frames;assert.deepEqual(Buffer.from(hdmiPages[v]),preview.subarray(at*98304,(at+1)*98304),'HDMI pixels '+drawn);hdmiWrites=0;drawn++;}
   if(hdmi&&selPV===0x41&&v===9)assert.equal(border,0,'HDMI border must be black');
   if(!(scenario==='vga-space-stop'&&selPV>=0x50&&selPV<=0x53))pv[selPV]=v;}
 }
};
cpu=createZ80();cpu.pc=sy.run;cpu.sp=0xf000;ram[0xf000]=0;ram[0xf001]=0x7b;
if(scenario==='eta'){
 const complete=Math.max(1,Math.floor(manifest.sram_pages/3));
 cpu.pc=sy.loading_time;ram[sy.load_clock_valid]=1;ram[sy.load_page]=complete&255;ram[sy.load_page+1]=complete>>8;
 loadClockStart=-12*3528000;
}
if(scenario==='boundary-byte'){
 const page=manifest.sram_pages-1;hsr=0x30;cpu.pc=sy.get_byte;ram[sy.bank_base]=65;
 ram[sy.stream_page]=page&255;ram[sy.stream_page+1]=page>>8;
 ram[sy.stream_offset]=255;ram[sy.stream_offset+1]=31;sram[(page+1)*8192-1]=0xa5;
}
let nextIRQ=58800,instructions=0;
while(cpu.pc!==0x7b00&&instructions++<500000000){
 if(cpu.pc===sy.error){if(['normal','loop','space-stop','vga-space-stop','already-in-directory'].includes(scenario))assert.fail(`player error: stage=${ram[sy.error_stage]}, code=${ram[sy.error_result]+256*ram[sy.error_result+1]}, tapePage=${tapePage}, frames=${frame}, streamPos=${streamPos}`);failed=true;}
 if(cpu.pc===sy.movie&&!playStart)playStart=clock.tstates;
 if(cpu.pc===sy.compiled_return&&!hdmi){
  assert.equal(border,0,'video border must be black');
  if(manifest.output_mode==='ecm-standard'){
   assert.equal(pv[0x40],0,'regular ECM must disable ULA+');
   assert.equal(pv[0x41],2,'regular ECM display mode');
   assert.deepEqual(Buffer.from(pv.subarray(0,64)),savedPV.subarray(0,64),'regular ECM leaves palette registers alone');
  }else assert.equal(pv[8],0,'ULA+ border palette entry must be black');
  const at=drawn%manifest.frames;const expected=preview.subarray(64+at*12288,64+(at+1)*12288);
  const bitmap=Buffer.from(expected.subarray(0,6144));if(!looping)bitmap.fill(0,0,16);
  assert.deepEqual(Buffer.from(ram.subarray(0x4000,0x5800)),bitmap,'bitmap '+drawn);
  assert.deepEqual(Buffer.from(ram.subarray(0x6000,0x7800)),expected.subarray(6144),'attrs '+drawn);drawn++;
 }
 runZ80(cpu,bus,1,clock);
 if(clock.tstates>=nextIRQ){if(!(scenario==='stuck-sync'&&playStart))clock.tstates+=irqZ80(cpu,bus);nextIRQ+=58800;}
}
assert.equal(cpu.pc,0x7b00,'player returned');
if(scenario==='eta'){
 const complete=Math.max(1,Math.floor(manifest.sram_pages/3)),left=Math.floor(12*(manifest.sram_pages-complete)/complete);
 const time=n=>String(Math.floor(n/60)).padStart(2,'0')+':'+String(n%60).padStart(2,'0');
 assert.equal(Buffer.from(ram.subarray(sy.loading_elapsed_text,sy.loading_elapsed_text+5)).toString(),'00:12');
 assert.equal(Buffer.from(ram.subarray(sy.loading_eta_text,sy.loading_eta_text+5)).toString(),time(left));
 console.log('Real-clock elapsed/remaining calculation through actual Z80 code: PASS');process.exit(0);
}
if(scenario==='normal'){assert.equal(drawn,manifest.frames);assert.equal(streamPos,movie.length);}
if(['space-stop','vga-space-stop','already-in-directory'].includes(scenario))assert.equal(drawn,1);
if(scenario==='loop'){assert.equal(drawn,manifest.frames+2);assert.equal(mounts.length,manifest.tap_parts,'loop must not reload TAP parts');}
if(!['cancel','cancel-loading','bad-crc','wrong-order','boundary-byte','busy-owner','wrong-service','no-board','missing-directory','missing-part','no-yield','sram-corrupt'].includes(scenario)&&!(generic&&scenario==='no-extension'))assert.deepEqual(Buffer.from(sram.subarray(0,movie.length)),movie,'SRAM load');
assert.deepEqual(Buffer.from(ram.subarray(0x6000,0x8000)),saved,'BASIC restored');
assert.deepEqual(Buffer.from(pv),savedPV,'palette/registers restored');if(scenario!=='boundary-byte')assert.equal(hsr,0);
assert(!cartParked,'physical cartridge buffer resumed on return');
if(scenario==='boundary-byte'){assert.equal(cpu.a,0xa5);assert.equal(ram[sy.stream_offset]+256*ram[sy.stream_offset+1],0);assert.equal(ram[sy.stream_page]+256*ram[sy.stream_page+1],manifest.sram_pages);}
if(scenario==='busy-owner')assert.equal(mb[5],65,'refusal must preserve another SRAM owner');
if(scenario==='normal')assert.equal(mounts.length,manifest.tap_parts);
if(!['normal','loop','cancel','cancel-loading','space-stop','vga-space-stop','already-in-directory','boundary-byte'].includes(scenario))assert(failed,'expected failure path');
if(generic&&scenario==='no-board'){assert.equal(Buffer.from(ram.subarray(sy.error_stage_hex,sy.error_stage_hex+2)).toString(),'01');assert.equal(Buffer.from(ram.subarray(sy.error_result_hex,sy.error_result_hex+4)).toString(),'0001');}
if(generic&&['missing-directory','missing-part'].includes(scenario)){assert.equal(Buffer.from(ram.subarray(sy.error_stage_hex,sy.error_stage_hex+2)).toString(),'02');assert.equal(Buffer.from(ram.subarray(sy.error_tpi_status_hex,sy.error_tpi_status_hex+2)).toString(),'03');}
if(generic&&scenario==='sram-corrupt'){assert.equal(ram[sy.verify_address]+256*ram[sy.verify_address+1],0x803f);assert.equal(ram[sy.verify_expected],movie[63]);assert.equal(ram[sy.verify_actual],movie[63]^1);}
if(generic&&scenario==='no-yield')assert.equal(Buffer.from(ram.subarray(sy.error_result_hex,sy.error_result_hex+4)).toString(),'0019');
const report={scenario,frames:drawn,bulk_packets:bulk,mounts:mounts.length,host_model_seconds:clock.tstates/3528000,playback_model_seconds:playStart?(clock.tstates-playStart)/3528000:0,instructions,checks:'TAP checksums/order, SRAM readback, cross-page access units, bulk ownership, real PUSH execution, BASIC/palette restoration'};
fs.writeFileSync(path.join(dir,`host-validation-${scenario}.json`),JSON.stringify(report,null,2)+'\n');console.log(report);
