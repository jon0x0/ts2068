// Real Z80 client against a counted TSPico channel and mocked service boundary.
// ARM decoder/output are independently exercised by test_jpeg_service.py.
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..'),kind=process.argv[2]||'ULA',dir=path.join(root,'build/image-viewer/live',kind),hardware=process.env.JPEG_HARDWARE||(kind==='AUTO'?'HDMI':kind),selected=process.env.JPEG_MODE||hardware,hdmi=selected==='HDMI';
const cacheTest=process.argv.includes('--cache');
const gallery=cacheTest?path.join(root,'build/image-viewer/cache-fixtures',selected.toLowerCase()):path.join(root,`build/jpeg-gallery-${hdmi?'hdmi':selected==='ECM'?'ecm':'ula'}`);
const ctx={};vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/TSRun/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',ctx);
const {createZ80,runZ80}=ctx.api,sy={};for(const m of fs.readFileSync(path.join(dir,'viewer.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))sy[m[1]]=parseInt(m[2],16);
const mb=new Uint8Array(256),sram=new Uint8Array(4194304);mb[0x12]=0xa5;mb[0x13]=0x5a;mb[0x14]=65;mb[0x15]=64;mb[0x16]=4;
if(process.argv.includes('--cache-no-board'))mb[0x12]=0;
if(process.argv.includes('--cache-protected'))mb[0x11]=1;
if(process.argv.includes('--cache-busy'))mb[4]=65;
let cacheOutput=null,cachePageIndex=0,playbackReads=null,playbackBegins=null;
const ram=new Uint8Array(65536),cart=new Uint8Array(65536),pv=new Uint8Array(256),pages=[new Uint8Array(98304),new Uint8Array(98304)];
ram.set(fs.readFileSync(path.join(dir,'viewer.bin')),0xc000);ram[101]=0x25;
const raws=[0,1].map(i=>fs.readFileSync(path.join(gallery,`image00${i}.bin`))),pals=[0,1].map(i=>fs.readFileSync(path.join(gallery,`image00${i}.pal`)));
const cachePrograms=cacheTest?[0,1].map(i=>{
 const code=Buffer.from(fs.readFileSync(path.join(gallery,`image00${i}.push`))),old=JSON.parse(fs.readFileSync(path.join(gallery,`image00${i}.json`))).cache_sp;
 // Relink only the resident return trampoline; the ARM-generated drawing
 // instructions and metadata remain byte-for-byte unchanged.
 for(let page=0;page<code.length;page+=8192){let at=page+80;
  while(true){const op=code[at];if(op===0xed&&code[at+1]===0x7b){assert.equal(code.readUInt16LE(at+2),old);assert.equal(code[at+4],0xc3);assert.equal(code.readUInt16LE(at+5),old+2);code.writeUInt16LE(sy.cache_sp,at+2);code.writeUInt16LE(sy.cache_sp+2,at+5);break;}
   const len=op===0x01||op===0x21||op===0x31?3:op===0x3e||op===0x06||op===0xed?2:op===0xe5?1:0;assert(len,'unexpected generated PUSH opcode');at+=len;assert(at<page+8192);
  }
 }return code;
}):[];
if(process.argv.includes('--no-stale'))for(const page of pages)page.fill(0xa5);
const files={'one.jpg':Buffer.from([17,34,51,68]),'two.jpg':Buffer.from([0,255,64,13,23])};
const bulkMode=process.argv.includes('--bulk'),badCRC=process.argv.includes('--bad-crc'),earlyDecode=process.argv.includes('--early');
const browserMode=process.argv.includes('--browser');
const cancelTransfer=process.argv.includes('--cancel');
const maxLength=process.argv.includes('--max-length'),badLength=process.argv.includes('--bad-length');
if(maxLength)files['one.jpg']=Buffer.from(Array.from({length:65533},(_,i)=>(i*37+11)&255));
if(bulkMode){files['one.jpg']=Buffer.from(Array.from({length:29619},(_,i)=>(i*37+11)&255));files['two.jpg']=Buffer.from(Array.from({length:10512},(_,i)=>(i*19+7)&255));}
let forcedKey=null,lastA=0,timerPolls=0;
let directoryNames=process.argv.includes('--cache-capacity')?Array.from({length:21},(_,i)=>i%2?'two.jpg':'one.jpg'):['one.jpg','two.jpg'];
if(browserMode&&!cacheTest){directoryNames=JSON.parse(fs.readFileSync(path.join(root,'build/jpgview-ready/TAP/jpgview/preparation.json'))).map(r=>r.output.replace(/\\/g,'/').split('/').pop()).sort((a,b)=>a.toLowerCase().localeCompare(b.toLowerCase()));for(const name of directoryNames)files[name]=files['one.jpg'];}
ram.set(fs.readFileSync(path.join(root,'third_party/TSRun/roms/ts2068-0.rom')),0);ram[101]=0x25;ram[23606]=0;ram[23607]=0x3c;
const streams=new Map(),clock={tstates:0,stepAdded:0};let hsr=0,parked=false,selMB=0,selPV=0,queue=[],pre=[],body=[],phase='idle',state=0,active=0,received=[],shown=0,stopAfter=4,holdStart=0,lastDisplay=0,control=0,dirOpens=0,displayed=0,pending=null;
control=Number(process.argv[3]||0);const times=[];let jpegBegins=0,nativeOpens=0,channelReads=0,tapeBlocks=0,aborted=0,lastByteTime=null,minReadInterval=Infinity;
const openedNames=[];let guiStep=0,guiStart=null,guiNotBefore=0,capturedMenu=false,capturedPage2=false;
const guiEvents=cacheTest?[{key:66,done:()=>shown>=4&&!ram[sy.browser_viewing]},{key:32,done:()=>true}]:[
 {key:10,done:()=>ram[sy.browser_cursor]===1},
 {key:9,done:()=>ram[sy.menu_skip]===12},
 {key:10,done:()=>ram[sy.browser_cursor]===1},
 {key:13,done:()=>shown===1&&!ram[sy.browser_viewing]},
 {key:8,done:()=>ram[sy.menu_skip]===0},
 {key:76,done:()=>shown>=4&&!ram[sy.browser_viewing]},
 {key:32,done:()=>true}
];
if(kind==='AUTO'&&browserMode){
 const best=hardware==='HDMI'?2:hardware==='ULA'?1:0;
 guiEvents.unshift(...Array.from({length:best+1},(_,mode)=>({key:77,done:()=>ram[sy.settings]===mode})));
}
function guiKey(){
 const frames=Math.floor(clock.tstates/58800);ram[23672]=frames;ram[23673]=frames>>8;
 if(!capturedMenu){fs.writeFileSync(path.join(dir,'menu-preview.scr'),ram.subarray(0x4000,0x5b00));capturedMenu=true;assert.equal(ram[0x5880],0x38);}
 if(!capturedPage2&&ram[sy.menu_skip]===12&&ram[sy.browser_cursor]===1){fs.writeFileSync(path.join(dir,'menu-page2.scr'),ram.subarray(0x4000,0x5b00));capturedPage2=true;assert.equal(ram[0x58a0],0x38);}
 if(guiStep>=guiEvents.length)return 0;
 if(clock.tstates<guiNotBefore)return 0;
 if(guiStart===null)guiStart=clock.tstates;
 const elapsed=clock.tstates-guiStart,event=guiEvents[guiStep];
 if(elapsed<176400)return event.key;
 if(elapsed>=211680&&event.done()){guiStep++;guiStart=null;guiNotBefore=clock.tstates+235200;}
 return 0;
}
function replyStatus(){cart.set(Buffer.from('JPG1'),0xb130);cart[0xb134]=0;cart[0xb135]=state;cart[0xb137]=process.argv.includes('--cache-old-apc')?0:1;}
function memoryCommand(){const op=cart[0xb110];
 if(op===29){const packet=cart[0x8001],n=cart[0x8002]|cart[0x8003]<<8;
  if(packet===1){state=1;received=[];jpegBegins++;}
  else if(packet===2){received.push(...cart.subarray(0x8004,0x8004+n));const expected=files[active?'two.jpg':'one.jpg'];assert.deepEqual(Buffer.from(received),expected.subarray(0,received.length));state=received.length>=(earlyDecode?1000:expected.length)?2:1;}
  else if(packet===3){assert.equal(state,2);state=3;cart.set(pals[active],0xb140);}
  else if(packet===4){assert.equal(state,3);}
  else if(packet===6){replyStatus();const elapsed=process.argv.includes('--long-delay')?++timerPolls*10000:Math.floor((clock.tstates-holdStart)/3528);cart[0xb138]=elapsed;cart[0xb139]=elapsed>>8;cart[0xb13a]=elapsed>>16;cart[0xb13b]=elapsed>>24;}
  else if(packet===7)holdStart=clock.tstates;
  else if(packet===10){assert.equal(state,3);if(cart[0x8004])cachePageIndex=0;cacheOutput=cachePrograms[active].subarray(cachePageIndex*8192,++cachePageIndex*8192);assert.equal(cacheOutput.length,8192);}
  else if(packet===8){assert.equal(state,3);}
  if(packet!==6)replyStatus();
 }else if(op===3&&cacheTest){cart.set(cacheOutput,0x8000);
 }else if(op===3&&hdmi){
  const band=cart[0x8004],start=band%3*11,rows=band%3===2?10:11,code=[];
  const end=(start+rows)*512;code.push(0x31,end&255,end>>8);
  for(let row=rows-1;row>=0;row--)for(let x=510;x>=0;x-=2){const at=((Math.floor(band/3)*32+start+row)*512)+x;code.push(0x21,raws[active][at],raws[active][at+1],0xe5);}
  const sp=sy.compiled_sp;code.push(0xed,0x7b,sp&255,sp>>8,0xc3,(sp+2)&255,(sp+2)>>8);cart.set(code,0x8000);
 }
 cart[0xb103]=0;cart[0xb104]=cart[0xb111];
}
function tpiOut(v){
 assert(parked,'TSPico transaction while PicoCart is driving the bus');
 if(phase==='pre'){pre.push(v);if(pre.length===10){assert.equal(pre.reduce((a,b)=>a^b,0),0);queue=[1];
  if(pre[0]===66){phase='body';body=[];}
  else{
   assert(bulkMode);assert.equal(pre[1],1);assert.equal(pre[3]|pre[4]<<8,0x4a50);const flag=pre[0];let data;
   if(flag===0){data=Buffer.alloc(17,32);data[0]=3;data.writeUInt16LE(badLength?65534:files[active?'two.jpg':'one.jpg'].length,11);data.writeUInt16LE(32768,13);}
   else{assert.equal(flag,255);data=files[active?'two.jpg':'one.jpg'];}
   assert.equal(pre[7]|pre[8]<<8,data.length);queue=[1,flag,...data,data.reduce((a,b)=>a^b,flag)^(badCRC&&flag===255?1:0)];phase='tape-echo';tapeBlocks++;lastByteTime=null;
  }
 }}
 else if(phase==='body'){body.push(v);if(body.length===(pre[7]|pre[8]<<8)+4){
  assert.equal(body.reduce((a,b)=>a^b,0),0);const command=Buffer.from(body.slice(3,-1)).toString(),stream=pre[3]|pre[4]<<8;
  if(command.startsWith('tpi:chopen ')){
   const name=command.slice(11); // mode + space + path
   if(name.startsWith('r d:')){const pattern=name.slice(4),names=pattern==='*.jpg'?directoryNames:directoryNames.filter(f=>f===pattern);streams.set(stream,{data:Buffer.from(names.map(f=>f+'\r').join('')),at:0});dirOpens++;}
   else {assert(name.startsWith('rb '));const f=name.slice(3);assert(files[f],name);active=f==='two.jpg'?1:0;streams.set(stream,{data:files[f],at:0});}
   queue=[1];
  }else if(command.startsWith('tpi:fopen ')){
   nativeOpens++;assert.equal(stream,0xaf01);assert.equal(pre[5]|pre[6]<<8,0x4a50);const f=command.slice(10);assert(files[f],f);openedNames.push(f);active=f==='two.jpg'?1:0;queue=[bulkMode?1:5];
  }else if(command==='tpi:chclose'){streams.delete(stream);queue=[1];}
  else if(command==='tpi:chrd'){
   const f=streams.get(stream);assert(f,'read closed stream');if(stream===202)channelReads++;const n=Math.min(pre[5]||255,f.data.length-f.at);
   if(!n)queue=[7];else{const data=Array.from(f.data.subarray(f.at,f.at+n));f.at+=n;queue=[1,n,...data,data.reduce((a,b)=>a^b,0)];}
  }else assert.fail(command);
  phase='tail';
 }}else if(phase==='tape-echo'){assert.equal(v,pre[0]);phase='tape-read';}
 else if(phase==='tape-read'){
  assert.equal(queue.length,0,'CRC echo before draining block');assert.equal(v,badCRC&&pre[0]===255?1:0);
  queue=[0x81,1,79,75,0];phase='tail'; // verbose replies must not overwrite the pending E000 JPEG chunk.
 }else assert.fail(`Unexpected wire phase ${phase}`);
}
function presented(){shown++;times.push(clock.tstates);lastDisplay=clock.tstates;}
function physical(a){const bank=mb[a>>13];return bank>=65&&bank<129?((bank-65)*8+mb[8+(a>>13)])*8192+(a&8191):-1;}
const bus={
 read(a){const at=physical(a);if(at>=0){assert(parked,'SRAM read with PicoCart active');return sram[at];}return hsr&(1<<(a>>13))?cart[a]:ram[a];},
 write(a,v){
  if(pending&&clock.tstates>=pending.time){displayed=pending.page;pending=null;}
  const at=physical(a);if(at>=0){assert(parked);if(!process.argv.includes('--cache-write-fault'))sram[at]=v;}else if(hsr&(1<<(a>>13))){cart[a]=v;
   if(a===0xb1ff){cart[0xb100]=0xc7;cart.set(Buffer.from('YLD1'),0xb128);}
   if(a===0xb111)memoryCommand();
  }else if(a>=0x4000)ram[a]=v;
  if(hdmi&&a<0x4000&&pv[0x52]>=1&&pv[0x52]<=6){assert.notEqual(pv[0x51],displayed);pages[pv[0x51]][(pv[0x52]-1)*16384+a]=v;}
 },
 ioRead(p){
  if((p&255)===0xfc)return mb[selMB];
  if((p&255)===0xf4)return hsr;
  if((p&255)===0x0f)return phase==='idle'||phase==='pre'&&!pre.length?0x4c:0x44;
  if((p&255)===0x0e){assert(parked,'TSPico read without parking cartridge');assert(queue.length);if(phase==='tape-read'){if(lastByteTime!==null)minReadInterval=Math.min(minReadInterval,clock.tstates-lastByteTime);lastByteTime=clock.tstates;}const v=queue.shift();if(!queue.length&&phase==='tail')phase='idle';return v;}
  if(p===0xff3b)return hardware==='ECM'?255:(hardware==='ULA'&&selPV>=0x50?255:pv[selPV]);
  if((p&255)===0x20)return clock.tstates%58800<224?0:128;
  if((p&255)===0xfe){
   if(forcedKey!==null){const keys={10:[0xeffe,4],11:[0xeffe,3],77:[0x7ffe,2]};return keys[forcedKey]&&keys[forcedKey][0]===p?255^(1<<keys[forcedKey][1]):255;}
   if(process.argv.includes('--cache-cancel')&&ram[sy.cache_pages])return 254;
   if(cancelTransfer&&phase==='tape-read'&&pre[0]===255&&received.length)return 254;
   if(browserMode){
    if(ram[sy.browser_viewing]){if(ram[sy.control]===2&&p!==0x7ffe)return shown&&clock.tstates-lastDisplay>100000?254:255;return shown>=stopAfter?254:255;}
    const key=guiKey();const keys={10:[0xeffe,4],11:[0xeffe,3],9:[0xeffe,2],8:[0xf7fe,4],13:[0xbffe,0],76:[0xbffe,1],66:[0x7ffe,4],77:[0x7ffe,2],82:[0xfbfe,3],32:[0x7ffe,0]};
    return keys[key]&&keys[key][0]===p?255^(1<<keys[key][1]):255;
   }
   if(process.argv.includes('--timed-key')&&shown&&clock.tstates-lastDisplay>100000)return 254;
   if(control===2&&p!==0x7ffe)return clock.tstates-lastDisplay>100000?254:255;return shown>=stopAfter?254:255;
  }
  return 0;
 },
 ioWrite(p,v){if((p&255)===0x0f){assert.equal(v,3);if(phase==='tape-read'&&queue.length)aborted++;pre=[];queue=[];phase='pre';}
  else if((p&255)===0x0e)tpiOut(v);
  else if((p&255)===0xfd)selMB=v;
  else if((p&255)===0xfc){mb[selMB]=v;if(selMB<8)mb[8+selMB]=selMB;if(selMB===0x1f)parked=v===0xa5;}
  else if((p&255)===0xf4)hsr=v;
  else if(p===0xbf3b)selPV=v;
  else if(p===0xff3b){const old=pv[selPV];if(hardware==='ECM'||hardware==='ULA'&&selPV>=0x50)return;pv[selPV]=v;if(kind==='AUTO'&&hdmi&&selPV===0x41&&v===9&&old!==9){assert.deepEqual(Buffer.from(pages[pv[0x50]]),raws[cacheTest?shown%2:active],'stale HDMI page exposed before selected image was complete');presented();}if(hdmi&&selPV===0x50){if(pv[0x41]===9){assert.deepEqual(Buffer.from(pages[v]),raws[cacheTest?shown%2:active]);presented();}pending={page:v,time:(Math.floor(clock.tstates/58800)+1)*58800};}}
 }
};
function call(label='run',expected=0){const cpu=createZ80();cpu.pc=sy[label];cpu.sp=0x7f00;ram[0x7f00]=0;ram[0x7f01]=0x7b;const start=clock.tstates;
 while(cpu.pc!==0x7b00&&clock.tstates-start<(cacheTest?2000000000:200000000)){
  if(cacheTest&&cpu.pc===sy.cache_play){playbackReads=nativeOpens+channelReads;playbackBegins=jpegBegins;}
  if(cacheTest&&!hdmi&&cpu.pc===sy.cache_return&&ram[sy.cache_active]&&sram[physical(0x8040)]){
   const index=shown%2,expected=raws[index];for(let y=0;y<192;y++){const at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2);assert.deepEqual(Buffer.from(ram.subarray(0x4000+at,0x4020+at)),expected.subarray(y*64,y*64+32));assert.deepEqual(Buffer.from(ram.subarray(0x6000+at,0x6020+at)),expected.subarray(y*64+32,y*64+64));}
   if(selected==='ULA')assert.deepEqual(Buffer.from(pv.subarray(0,64)),pals[index]);presented();
  }
  if(!cacheTest&&!hdmi&&cpu.pc===0&&hsr===0x33){ // Generic presenter separately tested in the repository.
   for(let y=0;y<192;y++){const at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2);ram.set(raws[active].subarray(y*64,y*64+32),0x4000+at);ram.set(raws[active].subarray(y*64+32,y*64+64),0x6000+at);}
   cpu.sp=ram[sy.compiled_sp]|ram[sy.compiled_sp+1]<<8;cpu.pc=sy.compiled_return;presented();
  }
  runZ80(cpu,bus,1,clock);
 }
 assert.equal(cpu.pc,0x7b00,`${label} did not return: PC=${cpu.pc.toString(16)} ${Object.keys(sy).find(k=>sy[k]===cpu.pc)} gui=${guiStep} cursor=${ram[sy.browser_cursor]} page=${ram[sy.menu_skip]} shown=${shown} viewing=${ram[sy.browser_viewing]}`);const result=cpu.b*256+cpu.c;if(expected!==null)assert.equal(result,expected,`${label} error`);lastA=cpu.a;return result;
}
if(kind==='AUTO'){
 const original=Buffer.from(pv);call('view_detect',null);
 const best=hardware==='HDMI'?2:hardware==='ULA'?1:0;
 assert.equal(ram[sy.settings],best);assert.equal(ram[sy.view_best],best);assert.deepEqual(Buffer.from(pv),original,'probe did not restore registers');
 for(const [reg,value] of [[0,37],[0x51,1],[0x52,5]])pv[reg]=value;
 const changed=Buffer.from(pv);call('view_detect',null);assert.equal(ram[sy.view_best],best);assert.deepEqual(Buffer.from(pv),changed,'nonzero register state not restored');pv.set(original);
 for(let mode=0;mode<=best;mode++){
  ram[sy.settings]=mode;call('view_initialize',null);assert.equal(ram[sy.settings],mode,'session setting reset');
 }
 call('view_detect',null);
 for(let i=0;i<=best;i++){call('view_next',null);assert.equal(ram[sy.settings],i,'mode cycle');}
 const mode=selected==='HDMI'?2:selected==='ULA'?1:0;
 while(ram[sy.settings]!==mode)call('view_next',null);
 if(process.argv.includes('--debounce')){
  function sample(key,frame){forcedKey=key;ram[23672]=frame;ram[23673]=0;call('browser_event',null);return lastA;}
  assert.equal(sample(10,0),0);assert.equal(sample(0,1),0);assert.equal(sample(10,2),0);assert.equal(sample(10,3),0);assert.equal(sample(10,4),10);
  assert.equal(sample(0,5),0);assert.equal(sample(10,6),0);assert.equal(sample(10,8),0,'release bounce repeated a press');
  assert.equal(sample(10,21),0);assert.equal(sample(10,22),10,'held repeat missing');
  assert.equal(sample(10,26),0);assert.equal(sample(10,27),10);
  assert.equal(sample(0,28),0);assert.equal(sample(0,30),0);assert.equal(sample(10,31),0);assert.equal(sample(10,33),10);
  console.log(JSON.stringify({debounce:true,press_bounce_rejected:true,release_bounce_rejected:true,held_repeat:true}));process.exit(0);
 }
}
if(process.argv.includes('--menu')){
 const string=at=>{let s='';while(ram[at])s+=String.fromCharCode(ram[at++]);return s;};
 const skip=n=>{ram[sy.menu_skip]=n;ram[sy.menu_skip+1]=n>>8;};
 directoryNames=Array.from({length:15},(_,i)=>`photo-${String(i+1).padStart(2,'0')}-long-filename.jpg`);
 skip(0);call('menu_scan',12);assert.equal(ram[sy.menu_more],1);
 for(let i=0;i<12;i++)assert.equal(string(0xa000+i*192),directoryNames[i]);
 assert.equal(streams.size,0);assert.equal(parked,false);assert.equal(hsr,0);
 skip(12);call('menu_scan',3);assert.equal(ram[sy.menu_more],0);
 for(let i=0;i<3;i++)assert.equal(string(0xa000+i*192),directoryNames[i+12]);
 ram[sy.menu_choice]=3;call('menu_select');assert.equal(string(sy.directory),'d:'+directoryNames[14]);
 ram[sy.menu_choice]=4;call('menu_select',1);call('menu_reset');assert.equal(string(sy.directory),'d:*.jpg');
 directoryNames=[];skip(0);call('menu_scan',0);assert.equal(ram[sy.menu_more],0);
 directoryNames=['folder/','one.jpg'];call('menu_scan',1);assert.equal(string(0xa000),'one.jpg');
 directoryNames=['x'.repeat(190)+'.jpg'];call('menu_scan',65535);assert.equal(streams.size,0);assert.equal(parked,false);assert.equal(hsr,0);
 const report={kind,menu_pages_verified:true,full_filename_selection:true,empty_directory:true,overlong_name_rejected:true,resource_cleanup:true,hardware_tested:false};
 fs.writeFileSync(path.join(dir,'validation-menu.json'),JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(report));process.exit(0);
}
if(browserMode&&cacheTest){
 call('menu_browser');assert.equal(shown,4);assert.equal(ram[sy.cache_images],2);assert.equal(jpegBegins,2);assert.equal(dirOpens,3,'filename cache not refreshed after scratch use');assert.equal(mb[4],0);assert.equal(hsr,0);assert.equal(parked,false);assert.equal(streams.size,0);console.log(JSON.stringify({cache_browser_key:true,return_to_menu:true,directory_cache_reloaded:true,frames:shown}));process.exit(0);
}
if(browserMode){
 call('menu_browser');assert.equal(shown,4);assert.equal(openedNames[0],directoryNames[13]);assert.deepEqual(openedNames.slice(1,4),directoryNames.slice(0,3));
 assert.equal(dirOpens,2,'paging or image return unnecessarily re-read directory');assert(capturedMenu&&capturedPage2);assert.equal(hsr,0);assert.equal(parked,false);assert.equal(streams.size,0);
 const report={kind,cursor_highlight:true,arrow_paging:true,selected_image:openedNames[0],loop_starts_at_first_image:true,cached_directory_reads:dirOpens,frames:shown,hardware_tested:false};
 fs.writeFileSync(path.join(dir,'validation-browser.json'),JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(report));process.exit(0);
}
const before=Buffer.from(ram.subarray(0x6000,0x8000)),savedPV=Buffer.from(pv);
if(cancelTransfer){ram[sy.control]=2;call('run');assert.equal(shown,0);assert.equal(aborted,1);assert.equal(streams.size,0);assert.equal(parked,false);assert.equal(hsr,0);console.log(JSON.stringify({kind,mid_transfer_cancel_verified:true}));process.exit(0);}
if(badCRC){ram[sy.control]=2;call('run',20);assert.equal(shown,0);assert.equal(streams.size,0);assert.equal(hsr,0);assert.equal(parked,false);console.log(JSON.stringify({kind,bulk_checksum_failure_rejected:true}));process.exit(0);}
if(cacheTest){
 control=4;ram[sy.control]=4;
 if(['--cache-no-board','--cache-protected','--cache-busy','--cache-write-fault','--cache-cancel','--cache-old-apc'].some(flag=>process.argv.includes(flag))){
  const cancel=process.argv.includes('--cache-cancel');call('run',cancel?0:21);assert.equal(shown,0);assert.equal(mb[4],process.argv.includes('--cache-busy')?65:0);assert.equal(hsr,0);assert.equal(parked,false);assert.equal(streams.size,0);assert.equal(ram[sy.cache_active],0);
  if(!cancel)assert(sram.every(v=>v===0),'SRAM changed on failed preflight/write');
  console.log(JSON.stringify({cache_failure_or_cancel_cleanup:true,flags:process.argv.slice(4)}));process.exit(0);
 }
 call();const imageCount=process.argv.includes('--cache-capacity')?20:2;assert.equal(shown,stopAfter);assert.equal(ram[sy.cache_images],imageCount);assert.equal(jpegBegins,imageCount);assert.equal(ram[sy.cache_full],imageCount===20?1:0);
 assert.equal(nativeOpens+channelReads,playbackReads,'SD reads during playback');assert.equal(jpegBegins,playbackBegins,'JPEG decode during playback');assert.equal(mb[4],0);assert.equal(hsr,0);assert.equal(parked,false);assert.equal(streams.size,0);
 assert.deepEqual(Buffer.from(pv),savedPV);assert.deepEqual(Buffer.from(ram.subarray(0x6000,0x7f00)),before.subarray(0,0x1f00));
 const pageCount=ram[sy.cache_pages]|ram[sy.cache_pages+1]<<8;assert.equal(pageCount,cachePrograms.reduce((n,b)=>n+b.length/8192,0)*(imageCount/2));assert.deepEqual(Buffer.from(sram.subarray(0,pageCount*8192)),Buffer.concat(Array.from({length:imageCount},(_,i)=>cachePrograms[i%2])));
 const intervals=times.slice(1).map((t,i)=>(t-times[i])/3528);
 const report={hardware,selected,cache_images:imageCount,cache_pages:pageCount,frames:shown,fast_interval_ms:[Math.min(...intervals),Math.max(...intervals)],sd_reads_during_playback:0,jpeg_decodes_during_playback:0,push_code:'actual ARM module output executed by Z80',hardware_tested:false};
 fs.writeFileSync(path.join(dir,`validation-cache-${selected}.json`),JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(report));process.exit(0);
}
if(process.argv.includes('--literal')){ram.set(Buffer.from('d:two.jpg\0'),sy.directory);}
if(process.argv.includes('--delay')){ram[sy.single_delay_ms]=0xe8;ram[sy.single_delay_ms+1]=3;ram[sy.single_delay_ms+2]=0;ram[sy.single_delay_ms+3]=0;}
if(process.argv.includes('--long-delay')){ram[sy.single_delay_ms]=0x70;ram[sy.single_delay_ms+1]=0x11;ram[sy.single_delay_ms+2]=1;ram[sy.single_delay_ms+3]=0;}
ram[sy.control]=control;call();assert.equal(shown,control>=2?1:stopAfter);
if(process.argv.includes('--literal'))assert.equal(dirOpens,0,'literal filename unnecessarily enumerated directory');
if(process.argv.includes('--long-delay'))assert.equal(timerPolls,7,'32-bit display delay compared incorrectly');
if(process.argv.includes('--delay')&&!process.argv.includes('--timed-key'))assert((clock.tstates-lastDisplay)/3528>=1000,'delay returned early');
if(process.argv.includes('--timed-key'))assert((clock.tstates-lastDisplay)/3528<1000,'keypress did not end timed viewing');
if(control<2)assert(dirOpens>=2,'directory did not loop');
if(control!==1)for(let i=1;i<times.length;i++)assert((times[i]-times[i-1])/3528>=8000,'image replaced before 8 seconds');
assert.deepEqual(Buffer.from(ram.subarray(0x6000,0x7f00)),before.subarray(0,0x1f00));
assert.deepEqual(Buffer.from(pv),savedPV);assert.equal(hsr,0);assert.equal(parked,false);assert.equal(streams.size,0);
const report={kind,control,frames:shown,directory_loops:dirOpens,jpeg_begins:jpegBegins,minimum_hold_ms:Math.min(...times.slice(1).map((t,i)=>(t-times[i])/3528)),service:'mocked; native ARM tested separately',hardware_tested:false};
if(bulkMode){if(badLength){assert(channelReads>0);assert.equal(tapeBlocks,nativeOpens);}else{assert.equal(channelReads,0);assert(tapeBlocks===nativeOpens*2||tapeBlocks===nativeOpens*2-1);}assert(minReadInterval>=160,'bulk byte reads too fast');assert.equal(aborted,0);Object.assign(report,{bulk:true,nativeOpens,channelReads,tapeBlocks,min_read_us:minReadInterval/3.528,early_decode_drain:earlyDecode,max_length:maxLength,bad_length_fallback:badLength});}
fs.writeFileSync(path.join(dir,`validation-${bulkMode?'bulk-':''}${control}.json`),JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(report));
