/* Execute the assembled Z80 client against modeled TS2068 AY joystick ports. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..'),dir='build/ajtaji/storage',ctx={};
vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',ctx);
const sym={};for(const m of fs.readFileSync(path.join(root,dir,'client.sym'),'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))sym[m[1]]=parseInt(m[2],16);
const ram=new Uint8Array(65536),dock=new Uint8Array(65536),ay=Uint8Array.from({length:16},(_,i)=>(i*17+73)&255);
ram.set(fs.readFileSync(path.join(root,dir,'client.bin')),0xc000);
const original=ay.slice(),sticks=[255,255],reads=[0,0];let index=0,held=[],envelopes=0;
const bus={read:a=>a>=0x8000&&a<0xc000?dock[a]:ram[a],write:(a,v)=>{if(a>=0x8000&&a<0xc000){dock[a]=v;if(a===0xb111){dock[0xb104]=v;dock[0xb103]=0;}}else ram[a]=v;},
 ioRead:p=>{
  if((p&255)===0xf6){if(index!==14)return ay[index];assert.equal(ay[7]&64,0);let port=((p>>8)&3)-1;assert(port===0||port===1);reads[port]++;return sticks[port];}
  let v=255;for(const [r,b] of held)if(!(p&(1<<(r+8))))v&=~(1<<b);return v;
 },ioWrite:(p,v)=>{if((p&255)===0xf5)index=v&15;if((p&255)===0xf6){ay[index]=v;if(index===13)envelopes++;}}};
function invoke(name,keys=[]){held=keys;const cpu=ctx.api.createZ80();cpu.pc=sym[name];cpu.sp=0xdfee;ram[0xdfee]=0;ram[0xdfef]=0xe0;
 const clock={tstates:0,stepAdded:0};while(cpu.pc!==0xe000&&clock.tstates<200000)ctx.api.runZ80(cpu,bus,4,clock);assert.equal(cpu.pc,0xe000,name);
 invoke.lastTstates=clock.tstates;return Buffer.from(dock.slice(0xb182,0xb18a));}

invoke('audio_save');assert.equal(ay[7],(original[7]&128)|62);assert.equal(ay[8]|ay[9]|ay[10],0);
function tone(generation,flags,pitch,duration){dock.set([65,89,generation,flags,pitch,0,0,0,duration&255,duration>>8,0,0],0xb160);invoke('audio_play');}
for(let p=0;p<256;p++){
 tone(1,3,p,0);assert.equal(ay[8],12);let expected=Math.round(1764750*(32*(p||256)+252)/(8*(11000000/15)));
 assert.equal(ay[0]+256*ay[1],expected);
 tone(1,3,p,1000);assert.equal(ay[0]+256*ay[1],expected+17);
}
tone(2,2,51,1);assert.equal(ay[8],12,'short beep replay');
invoke('audio_play');assert.equal(ay[8],0,'short beep expires');
tone(3,0,51,0);assert.equal(ay[8],0,'explicit stop');
tone(4,3,51,0);invoke('audio_mute');assert.equal(ay[8]|ay[9]|ay[10],0);
invoke('audio_play');assert.equal(ay[8],12,'resume continuous beep');
dock[0xb160]=0;invoke('audio_play');assert.equal(ay[8],0,'invalid metadata is silent');
const registers=[0x34,2,0x78,1,0xbc,3,19,0xff,16,11,9,0x23,1,14];
dock.set([81,89,0,0,...registers,0,0,1,0,0,0],0xb160);
let before=envelopes;invoke('audio_play');const qsoundFirstTstates=invoke.lastTstates;
for(let r=0;r<14;r++)assert.equal(ay[r],r===7?(original[7]&128)|63:registers[r]);
assert.equal(envelopes,before+1);invoke('audio_play');assert.equal(envelopes,before+1,'unchanged frame preserves envelope phase');
const qsoundRepeatTstates=invoke.lastTstates;
dock[0xb172]++;invoke('audio_play');assert.equal(envelopes,before+2,'same shape guest write retriggers envelope');
invoke('joystick_read');assert.equal(ay[7]&64,0);assert.equal(ay[14],original[14]);
invoke('audio_mute');assert.equal(ay[8]|ay[9]|ay[10],0);invoke('audio_play');assert.equal(ay[9],11);
tone(7,3,51,0);assert.equal(ay[7],(original[7]&128)|62,'BEEP restores its mixer after QSound');
invoke('audio_restore');assert.deepEqual(ay,original);
console.log('PASS: 512 BEEP combinations; QSound three channels/noise/envelope, strobe preservation/retrigger, joystick isolation, mute/resume and all AY registers restored');
console.log(`QSound Z80 output: first frame ${qsoundFirstTstates} T states, repeated frame ${qsoundRepeatTstates} T states (${(1000*qsoundRepeatTstates/3528000).toFixed(3)} ms at stock TS2068 clock)`);
