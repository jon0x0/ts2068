/* Real Z80 client + real ARM module/loader/FatFs in the existing RP2350 model. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert'),crypto=require('crypto'),{spawn}=require('child_process');
const root=path.resolve(__dirname,'..'),ql=path.resolve(root,'../QLEmu2068');
const profile=process.argv[2]||'none';assert(['none','legacy','legacy-zero','modern'].includes(profile));
 const christmasTest=process.env.C64_TEST_CHRISTMAS==='1';
 const dacTest=process.env.C64_TEST_DAC==='1';let dacSamples=0,dacTransitions=0,lastDac;const dacLevels=new Set();
 const audioAY=process.env.C64_TEST_AY==='1',audioCycle=process.env.C64_AUDIO_CYCLE==='1',audioTone=process.env.C64_AUDIO_TONE==='1';
 const joystickTest=process.env.C64_TEST_JOYSTICK==='1';
 const mediaTest=process.env.C64_TEST_MEDIA==='1';
 const emptyCartTest=process.env.C64_EMPTY_CART_EJECT==='1';
 const expectedMenuFile=process.env.C64_MENU_EXPECT;
 const crtTest=!!expectedMenuFile&&/\.(CRT|BIN)$/i.test(expectedMenuFile);
 const video7=process.env.C64_TEST_VIDEO7==='1',base=process.env.C64_TEST_BASELINE?'build/baseline-project/build':audioAY?'build/ay':video7?'build/video7':'build',stem=audioAY?'C64AY':video7?'C64V7':'C64',reportProfile=profile+(audioAY?'-ay':'')+(crtTest?'-crt':'')+(audioCycle?'-cycle':'')+(joystickTest?'-joystick':'')+(mediaTest?'-media':'')+(video7?'-v7':'')+(process.env.C64_TEST_BASELINE?'-baseline':'')+(process.env.C64_TEST_FIRMWARE?'-reloadfw':'');
const fullBasic=!crtTest&&(profile==='none'||process.env.C64_FULL_BASIC==='1'||audioTone);
const context={};vm.runInNewContext(fs.readFileSync(path.join(ql,'third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',context);
const {createZ80,runZ80}=context.api;
const symbols={};for(const m of fs.readFileSync(path.join(root,base,'client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))symbols[m[1]]=parseInt(m[2],16);
function linux(p){return '/mnt/'+p[0].toLowerCase()+p.slice(2).replace(/\\/g,'/');}
async function main(){
 const dock=Buffer.from(fs.readFileSync(path.join(root,base,stem+'.DCK')).subarray(9));
 const artifacts=Object.fromEntries([stem+'.DCK',stem+'.APC'].map(n=>[n,crypto.createHash('sha256').update(fs.readFileSync(path.join(root,base,n))).digest('hex')]));
 if(!process.env.C64_TEST_BASELINE)artifacts['C64CORE.DAT']=crypto.createHash('sha256').update(fs.readFileSync(path.join(root,'build/C64CORE.DAT'))).digest('hex');
 const ram=new Uint8Array(65536),regs=new Uint8Array(256).fill(255),pages=[new Uint8Array(98304),new Uint8Array(98304)];
 if(profile!=='none'){for(const r of [0x40,0x41,0x43])regs[r]=0;regs[0x7f]=profile==='modern'?0x47:0x46;}
 if(profile==='modern')regs[0x50]=regs[0x51]=0;
 if(profile==='legacy-zero')regs[0x50]=regs[0x51]=0;
 const firmware=process.env.C64_TEST_FIRMWARE||path.join(ql,'build/io-push-runtime/romemu'),runner=path.join(ql,'runtime/arm_runner/target/release/ql-runtime-runner');
 const args=['--exec','env','QL_RUNTIME_HANDSHAKE=1','QL_RUNTIME_FIRMWARE='+linux(firmware),'QL_RUNTIME_DISK='+linux(path.join(root,'build/test-fat12.img')),linux(runner),linux(ql),'--mailbox',linux(path.join(root,base,stem+'.APC'))];
 const log=fs.openSync(path.join(root,'build/arm-'+reportProfile+'.log'),'w');
 const child=spawn('wsl',args,{stdio:['pipe','pipe',log]});
 let pending=Buffer.alloc(0),waiter=null,dead=null,exchanges=0,frames=0,hsr=0x30,mode=0,request=false,held=[],cycles=0n,pvIndex=0,pvAddress=0,pixelWrites=0,sampleWrites=0,ayIndex=0;
 let response=null,readyAt=0;
 const ay=new Uint8Array(16),quad=new Uint8Array([0,255,224,252]);ay[7]=192;ay[13]=10;const originalAY=Array.from(ay.slice(0,14));const audioModes=new Set(),ayFrames=[];let envelopeWrites=0;let screenWrites=0,fontIndex=0;const costs={};
 const sticks=[255,255],joystickReads=[0,0],joystickSeen=new Set();let joystickPackets=0,swapAtRead=0;
 const contacts=v=>224|(v&15)|((v>>3)&16);
 child.stdout.on('data',b=>{pending=Buffer.concat([pending,b]);if(waiter){const f=waiter;waiter=null;f();}});
 child.on('error',e=>{dead=e;if(waiter)waiter();});child.on('exit',code=>{dead=Error('ARM worker exited '+code);if(waiter)waiter();});
 function publishResponse(){if(response&&clock.tstates>=readyAt){response.copy(dock);response=null;}}
 async function exchange(immediate=false){
   assert(!response,'overlapping mailbox requests');
   const sentCommand=dock[0xb110],sentOp=dock[0xb181];
   if(joystickTest&&sentCommand===12&&sentOp===9){
     assert.equal(dock[0xb18a],contacts(sticks[swapAtRead?1:0]));
     assert.equal(dock[0xb18b],contacts(sticks[swapAtRead?0:1]));joystickPackets++;
   }
   child.stdin.write(dock);
   while(pending.length<65544){if(dead)throw dead;await new Promise(resolve=>waiter=resolve);}
   response=Buffer.from(pending.subarray(0,65536));const elapsed=pending.readBigUInt64LE(65536);cycles+=elapsed;pending=pending.subarray(65544);request=false;exchanges++;
   // Keep the old mailbox visible until the modeled ARM job completes.
   // Z80 HOME audio work can proceed during this interval. No host wall
   // clock is used, and ARM time is not added twice to the final timeline.
   readyAt=clock.tstates+Math.ceil(Number(elapsed)*3528000/150000000);
   if(immediate)clock.tstates=Math.max(clock.tstates,readyAt);
   publishResponse();
   const label=(sentCommand===3||sentCommand===13)?'app-'+sentOp+(sentOp===19?'-shape'+dock[0xb184]:''):'mailbox-'+sentCommand;
   costs[label]=(costs[label]||0)+Number(elapsed);
   assert.equal(response?response[0xb103]:dock[0xb103],0,'mailbox command '+sentCommand);
 }
 const bus={read:a=>hsr&(1<<(a>>13))?dock[a]:ram[a],write:(a,v)=>{
   if(hsr&(1<<(a>>13))){dock[a]=v;if(a===0xb111||a===0xb1ff)request=true;}
   else{ram[a]=v;if(a>=0x4000&&a<0x8000)screenWrites++;}
 },ioRead:p=>{
   if(p===0xbf3b)return profile==='none'?255:pvIndex;
   if(p===0xff3b)return pvIndex===0x47?quad[fontIndex&3]:regs[pvIndex];
   if((p&255)===0xf6){
     if(ayIndex===14){
       assert.equal(ay[7]&64,0,'joystick port configured for input');
       const select=(p>>8)&3;assert(select===1||select===2,'socket selection');
       joystickReads[select-1]++;swapAtRead=ram[symbols.joystick_swap];return sticks[select-1];
     }
     return ay[ayIndex];
   }
   let v=255;for(const [row,bit] of held)if(!(p&(1<<(8+row))))v&=~(1<<bit);return v;
 },ioWrite:(p,v)=>{
   if(p===0xbf3b)pvIndex=v;if(p===0xff3b){
     regs[pvIndex]=v;
     if(pvIndex===0x44)fontIndex=(fontIndex&0xff00)|v;
     if(pvIndex===0x45)fontIndex=(fontIndex&255)|(v<<8);
     if(pvIndex===0x47){quad[fontIndex&3]=v;fontIndex=(fontIndex+1)&3;}
   }
   const low=p&255;
   if(low===0xf4)hsr=v;if(low===0xff)mode=v;
   if(low===0xf5)ayIndex=v&15;if(low===0xf6){ay[ayIndex]=v;if(ayIndex===8)sampleWrites++;if(dacTest&&ayIndex===8&&cpu.pc>=symbols.audio_sample&&cpu.pc<symbols.audio_mute){assert(v<=15);assert.equal(ay[7]&63,63);dacLevels.add(v);dacSamples++;if(v!==lastDac)dacTransitions++;lastDac=v;}if(ayIndex===13)envelopeWrites++;if(ayIndex===7)assert.equal(v&192,cpu.pc>=symbols.audio_restore&&cpu.pc<symbols.audio_play?192:128,'AY port A input until restoration');assert(ayIndex<14,'joystick registers untouched');}
   if(low===0xe1)pvAddress=(pvAddress&0x3ff00)|v;
   if(low===0xe2)pvAddress=(pvAddress&0x300ff)|(v<<8);
   if(low===0xe3)pvAddress=(pvAddress&65535)|((v&3)<<16);
   if(low===0xe0){assert(pvAddress<98304);pages[regs[0x51]][pvAddress++]=v;pixelWrites++;}
 }};
 const cpu=createZ80();cpu.pc=0x8008;cpu.sp=0xdff0;const clock={tstates:0,stepAdded:0};let lastPc=0,startMainClock=0,steadyClock=0,steadyFrame=0;
 const visited=new Set();
 try{
   // Startup self-test in the guest ROM takes several seconds of guest clocks.
   let target=crtTest?Number(process.env.C64_CRT_FRAMES||650):fullBasic?300:14,typingStart=Infinity;
   const hostKeys=[null,'Z','X','C','V','A','S','D','F','G','Q','W','E','R','T','1','2','3','4','5','0','9','8','7','6','P','O','I','U','Y','\r','L','K','J','H',' ',null,'M','N','B'];
   const typing=Array.from(christmasTest?'LOAD"*",8\rRUN\r':'PRINT 2+2\r'+(audioTone?'LOAD"AYTEST.PRG",8,1\rRUN\r':''),ch=>{
     let n=hostKeys.indexOf(ch),rows=[];
     if(n<0){n={'+':32,'"':16,'.':37,',':38,'*':39}[ch];rows.push([7,1]);}
     assert(n>=0);rows.push([Math.floor(n/5),n%5]);return rows;
   });
   let iterations=0,christmasOption=0;
   while(frames<target && exchanges<100000){
     if(++iterations%5000000===0)console.log('progress',cpu.pc.toString(16),frames,exchanges,'menu',ram[symbols.media_count],ram[symbols.media_active]);
     assert(iterations<20000000,'client stalled at '+cpu.pc.toString(16));
     if(cpu.pc===symbols.media_release)held=[];
     if(cpu.pc===symbols.media_draw_done&&(mediaTest||expectedMenuFile)){
       fs.writeFileSync(path.join(root,'build/media-screen.bin'),Buffer.from(ram.subarray(0x4000,0x8000)));
       const font=fs.readFileSync(path.join(root,'build/media_font.bin'));let lines=[];
       for(let y=0;y<24;y++){let line='';for(let x=0;x<32;x++){
         const at=0x4000+(y&24)*256+(y&7)*32+x,glyph=Buffer.from(Array.from({length:8},(_,k)=>ram[at+k*256]));let ch='?';
         for(let n=0;n<64;n++)if(glyph.equals(font.subarray(n*8,n*8+8))){ch=String.fromCharCode(n+32);break;}line+=ch;
       }lines.push(line);}
       fs.writeFileSync(path.join(root,'build/media-screen.txt'),lines.join('\n'));
       assert(lines[0].includes('C64 MEDIA MENU'));
       if(expectedMenuFile){if(!crtTest||ram[symbols.media_kind])assert(lines.some(l=>l.includes(expectedMenuFile)));}
       else{assert(lines.some(l=>l.includes('TEST.D64')));assert(lines.some(l=>l.includes('ALT.D64')));}
     }
     if(cpu.pc===symbols.media_wait){
       held=mediaTest?(frames<3||frames>=12?[[6,0]]:frames<6?(ram[symbols.media_cursor]===0?[[4,4]]:[[6,0]]):frames<9?[[2,0]]:[[2,2]]):expectedMenuFile?[[6,0]]:[[2,0]];
       if(crtTest&&!ram[symbols.media_kind])held=[[2,4]];
       if(emptyCartTest)held=ram[symbols.media_kind]?[[2,2]]:[[2,4]];
     }
     publishResponse();
     runZ80(cpu,bus,4,clock);if(request)await exchange();
     if(process.env.C64_EXPECT_BOOT_FAILURE&&ram[symbols.state]===2){assert.equal(frames,0);console.log('PASS: invalid/missing companion core stopped safely before emulation');return;}
     if(process.env.C64_EXPECT_BOOT_FAILURE)assert.notEqual(ram[symbols.state],1,'invalid companion was accepted');
     assert.notEqual(ram[symbols.state],2,'client failure; see build/arm-'+profile+'.log');
     if(cpu.pc===symbols.main_loop&&lastPc!==cpu.pc){
       frames++;visited.add(ram[symbols.view_backend]);
       if(frames===1){assert.equal(ram[symbols.media_active],0,'boot must not open menu');assert.equal(ram[symbols.media_disk],0,'boot uses directory device');}
       if(expectedMenuFile&&frames===3){assert.equal(ram[symbols[crtTest?'media_cart':'media_disk']],1);const nameAt=crtTest?0xf3c0:0xf360;assert(Buffer.from(ram.subarray(nameAt,nameAt+96)).toString().includes(expectedMenuFile));}
       if(mediaTest){
         if(frames===3)assert.equal(ram[symbols.media_disk],1,'image inserted through shortcut');
         if(frames===5||frames===8){assert.equal(ram[symbols.media_disk],1);const mountedName=Buffer.from(ram.subarray(0xf360,0xf3c0)).toString().split('\0')[0];assert(mountedName.startsWith('/C64/ALT.D64'),'frame '+frames+' mounted '+mountedName);}
         if(frames===11)assert.equal(ram[symbols.media_disk],0,'directory device selected');
       }
       audioModes.add(ram[symbols.audio_enabled]);
       if(joystickTest){
         const patterns=[255,254,253,251,247,127,250,245,117,112,255];
         sticks[0]=patterns[(frames-1)%patterns.length];sticks[1]=patterns[(frames+3)%patterns.length];
         joystickSeen.add(sticks[0]);
       }
       if(crtTest&&process.env.C64_CRT_INPUT==='1')sticks[0]=frames>=350&&frames<360?127:255;
       if(audioTone)ayFrames.push({frame:frames,tstates:clock.tstates,registers:Array.from(ay.slice(0,14))});
       if(ram[symbols.view_backend]===7&&!process.env.C64_TEST_BASELINE){
         const palette=Array.from(fs.readFileSync(path.join(root,'build/c64_palette.bin'))),actual=Array.from(regs.slice(0,64));
         if(frames>1)palette[8]=dock[0xb17d];
         assert.deepEqual(actual,palette,'C64 ULA+ palette and dynamic border');
       }
       if(frames===1)startMainClock=clock.tstates;
       if(frames===(fullBasic?typingStart+45:5)){steadyClock=clock.tstates;steadyFrame=frames;}
       if(frames===1)assert.equal(ram[symbols.view_backend],video7?7:profile!=='none'?7:2);
       // Exercise every available mode, including mode 3 and return to Auto.
       if(profile!=='none')held=process.env.C64_BENCH_MODE7?[]:[3,5,7,9,11].includes(frames)?[[0,0],[7,1],[7,2]]:[];
       if(audioCycle)held=[3,5,7].includes(frames)?[[0,0],[7,1],[1,1]]:[];
       if(joystickTest&&[4,8].includes(frames))held=[[0,0],[7,1],[6,3]];
       if(mediaTest&&[1,3,6,9,12].includes(frames))held=[[0,0],[7,1],[1,2]];
       if(fullBasic){
         if(frames%50===0&&typingStart===Infinity){
           let startup=Buffer.alloc(0);
           for(let off=0;off<1000;off+=250){
             dock.fill(0,0xb180,0xb1c0);dock[0xb181]=27;dock.writeUInt16LE(0x400+off,0xb182);dock.writeUInt16LE(250,0xb184);
             for(const cmd of [12,3]){dock[0xb110]=cmd;dock[0xb111]=(dock[0xb111]+1)&255;await exchange(true);}
             startup=Buffer.concat([startup,dock.subarray(0x8040,0x8040+250)]);
           }
           ram[symbols.request]=dock[0xb111];
           const text=Array.from(startup,v=>{v&=127;return String.fromCharCode(v<32?v+64:v)}).join('');
           if(text.includes('READY.')){typingStart=frames+1;target=typingStart+(christmasTest?1000:audioTone?300:60);console.log('BASIC READY; start typing at frame',typingStart);}
         }
         const i=Math.floor((frames-typingStart)/4);
         held=i>=0&&i<typing.length&&(frames-typingStart)%4<2?typing[i]:[];
         if(christmasTest&&frames>typingStart+68&&frames%25===0){
           let snapshot=Buffer.alloc(0);
           for(let off=0;off<1000;off+=250){
             dock.fill(0,0xb180,0xb1c0);dock[0xb181]=27;dock.writeUInt16LE(0x400+off,0xb182);dock.writeUInt16LE(Math.min(250,1000-off),0xb184);
             for(const cmd of [12,3]){dock[0xb110]=cmd;dock[0xb111]=(dock[0xb111]+1)&255;await exchange(true);}
             snapshot=Buffer.concat([snapshot,dock.subarray(0x8040,0x8040+Math.min(250,1000-off))]);
           }
           ram[symbols.request]=dock[0xb111];const prompt=Array.from(snapshot,v=>{v&=127;return String.fromCharCode(v<32?v+64:v)}).join('');
           console.log('Christmas prompt',frames,prompt.match(/.{1,40}/g).map(s=>s.trim()).filter(Boolean).join(' | '));
           if(!christmasOption&&prompt.includes('ENTER OPTION'))christmasOption=frames;
           if(prompt.includes('PRESS ANY KEY TO START')&&prompt.includes('THE COMMODORE 64'))target=frames+5;
         }
         if(christmasTest&&christmasOption&&frames>=christmasOption&&frames<christmasOption+4)held=[[2,3]];
       }
       if(expectedMenuFile&&frames===1)held=[[0,0],[7,1],[1,2]];
       if(dacTest&&[3,5].includes(frames))held=[[0,0],[7,1],[1,1]];
       if(dacTest&&frames===typingStart+200){dacSamples=dacTransitions=0;dacLevels.clear();lastDac=undefined;}
       if(emptyCartTest&&frames===typingStart+10)held=[[0,0],[7,1],[1,2]];
       if(crtTest&&process.env.C64_CRT_INPUT==='1'&&frames>=400&&frames<405)held=[[7,0]];
       if(frames%25===0)console.log(profile,'frames',frames,'mailbox exchanges',exchanges);
     }
     lastPc=cpu.pc;
   }
   console.log('client counters',JSON.stringify({frames,exchanges,sampleWrites,screenWrites,pixelWrites,mode,visited:[...visited]}));
   const endMainClock=clock.tstates,guestSeconds=(frames-1)*19656/985248;
   if(crtTest){fs.writeFileSync(path.join(root,'build/crt-video.bin'),Buffer.from(ram.subarray(0x4000,0x8000)));fs.writeFileSync(path.join(root,'build/crt-palette.bin'),Buffer.from(regs.slice(0,64)));}
   if(crtTest&&process.env.C64_CRT_EJECT==='1'){
     let opened=false,closed=false;held=[[0,0],[7,1],[1,2]];
     for(let steps=0;steps<1000000;steps++){
       if(cpu.pc===symbols.media_release)held=[];
       if(ram[symbols.media_active])opened=true;
       if(cpu.pc===symbols.media_wait)held=[[2,2]];
       publishResponse();runZ80(cpu,bus,4,clock);if(request)await exchange();
       if(opened&&!ram[symbols.media_active]&&cpu.pc===symbols.main_loop){closed=true;break;}
     }
     assert(closed,'CRT eject returned to emulation');assert.equal(ram[symbols.media_cart],0);held=[];
   }
   const emulationSeconds=(endMainClock-startMainClock)/3528000;
   const steady=steadyClock?{guestSeconds:(frames-steadyFrame)*19656/985248,modeledSeconds:(endMainClock-steadyClock)/3528000}:null;
   dock.fill(0,0xb180,0xb1c0);dock[0xb181]=0;
   for(const cmd of [12,3]){dock[0xb110]=cmd;dock[0xb111]=(dock[0xb111]+1)&255;await exchange(true);}
   console.log('native status',dock.subarray(0x8000,0x8020).toString('hex'));
   if(crtTest)assert(dock.readUInt32LE(0x801c)>2,'CRT bank fills reached game data');
   assert.equal(frames,target);assert(sampleWrites>0);assert(screenWrites>0);
   if(joystickTest){assert(joystickReads.every(n=>n>=13));assert(joystickPackets>=13);assert(joystickSeen.size>=10);assert.equal(ram[symbols.joystick_swap],1);}
   if(audioTone){
     if(dacTest){console.log('PCM output',dacSamples,'transitions',dacTransitions,[...dacLevels].sort((a,b)=>a-b));assert(dacSamples>1000&&dacLevels.size>1&&dacTransitions>500,'PCM contains waveform transitions, not just block clicks');}
     else{assert(ayFrames.some(f=>f.registers[8]>0&&!(f.registers[7]&1)),'audible AY tone');assert(ayFrames.some(f=>f.registers[8]>0&&!(f.registers[7]&8)),'audible AY noise');}
     fs.writeFileSync(path.join(root,'build/ay-tone-registers.json'),JSON.stringify(ayFrames,null,2)+'\n');
   }
   if(profile!=='none'&&!process.env.C64_BENCH_MODE7){for(const m of [2,3,6,7])assert(visited.has(m),'missing mode '+m);}
   if(profile==='modern'){assert(visited.has(9));assert(pixelWrites>=98304);}
   // Ask the same module for the guest screen RAM after the Z80 stops.
   let screen=Buffer.alloc(0);
   for(let off=0;off<1000;off+=250){
     dock.fill(0,0xb180,0xb1c0);dock[0xb181]=27;dock.writeUInt16LE(0x400+off,0xb182);dock.writeUInt16LE(Math.min(250,1000-off),0xb184);
     for(const cmd of [12,3]){dock[0xb110]=cmd;dock[0xb111]=(dock[0xb111]+1)&255;await exchange(true);}
     assert.equal(dock.readInt32LE(0x8004),0);screen=Buffer.concat([screen,dock.subarray(0x8040,0x8040+Math.min(250,1000-off))]);
   }
   const text=Array.from(screen,v=>{v&=127;return String.fromCharCode(v<32?v+64:v)}).join('');
   fs.writeFileSync(path.join(root,'build/screen-'+profile+'.txt'),text.match(/.{1,40}/g).join('\n'));
   if(fullBasic&&!christmasTest){
     assert(text.includes('38911 BASIC BYTES FREE'));assert(text.includes('READY.'));assert(text.includes('PRINT 2+2'));
     const lines=text.match(/.{1,40}/g);assert(lines.some((s,i)=>s.startsWith('PRINT 2+2')&&lines[i+1]?.startsWith(' 4')));
     if(ram[symbols.view_backend]===7){assert.equal(dock[0xb17c],14,'native BASIC border index');assert.equal(regs[8],0x83,'C64 light-blue ULA+ border');}
   }
   if(christmasTest){
     fs.writeFileSync(path.join(root,'build/sxchristmas-video.bin'),Buffer.from(ram.subarray(0x4000,0x8000)));
     fs.writeFileSync(path.join(root,'build/sxchristmas-palette.bin'),Buffer.from(regs.slice(0,64)));
     assert(text.includes('PRESS ANY KEY TO START')&&text.includes('THE COMMODORE 64'),'Christmas chained loader completed and reached start prompt');
   }
   // Exit through the real keyboard handler and check host state restoration.
   ram[symbols.request]=dock[0xb111];held=[[0,0],[7,1],[7,0]];
   for(let steps=0;cpu.pc!==0&&steps<500000;steps++){publishResponse();runZ80(cpu,bus,4,clock);if(request)await exchange();}
   assert.equal(cpu.pc,0);assert.equal(hsr,0);assert.equal(mode,0);
   assert.deepEqual(Array.from(ay.slice(0,14)),originalAY);
   assert.equal(envelopeWrites,1,'R13 written only during host restoration');
   if(audioCycle)assert.deepEqual([...audioModes].sort(),[0,1,2]);
   if(profile!=='none'){assert.deepEqual(Array.from(quad),[0,255,224,252]);for(const r of [0x40,0x41,0x43])assert.equal(regs[r],0);}
   if(profile!=='none')assert.deepEqual(Array.from(regs.slice(0,64)),Array(64).fill(255),'ULA+ palette restored');
   fs.writeFileSync(path.join(root,'build/screen-'+profile+'.txt'),text.match(/.{1,40}/g).join('\n'));
   const result={profile,frames,exchanges,screenWrites,pixelWrites,sampleWrites,visited:[...visited],armCycles:String(cycles),z80Tstates:clock.tstates,modeledSeconds:clock.tstates/3528000,guestSeconds,emulationSeconds,realtimeRatio:guestSeconds/emulationSeconds,steady,timing:'Concurrent ARM 150 MHz / Z80 3.528 MHz; delayed mailbox publication; excludes electrical bus contention',artifacts,costs};
   if(process.env.C64_TEST_FIRMWARE)result.firmware={elf:crypto.createHash('sha256').update(fs.readFileSync(firmware+'.elf')).digest('hex'),bin:crypto.createHash('sha256').update(fs.readFileSync(firmware+'.bin')).digest('hex')};
   if(dacTest)result.pcm={samples:dacSamples,transitions:dacTransitions,levels:[...dacLevels].sort((a,b)=>a-b)};
   fs.writeFileSync(path.join(root,'build/cartridge-'+reportProfile+(audioTone?'-tone':'')+(christmasTest?'-christmas':'')+(dacTest?'-pcm':'')+'.json'),JSON.stringify(result,null,2)+'\n');
   console.log('PASS',JSON.stringify(result));
 }finally{child.stdin.end();child.kill();fs.closeSync(log);}
}
main().catch(e=>{console.error(e);process.exitCode=1;});
