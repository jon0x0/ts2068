// Run the actual cartridge bootstrap with transient and persistent read faults.
const fs=require('fs'),vm=require('vm'),assert=require('assert');
const ctx={};vm.runInNewContext(fs.readFileSync('third_party/TSRun/z80.js','utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',ctx);
const {createZ80,runZ80}=ctx.api;
const dir=process.env.DOOM_BOOT_DIR||'build/doom';
const cart=fs.readFileSync(`${dir}/doom-cart.bin`),client=fs.readFileSync('build/doom/doom-client.bin'),symbols={};
for(const m of fs.readFileSync(`${dir}/doom-cart.sym`,'utf8').matchAll(/(\w+)\s+EQU\s+0?([0-9A-F]+)H/g))symbols[m[1]]=parseInt(m[2],16);
function run(fault){
 const home=new Uint8Array(65536);let copies=0,loaderCopies=0,romReads=0;const clock={tstates:0,stepAdded:0};
 const bus={read(a){
   if(a>=0x8000&&a<0xc000){
    romReads++;if(a===symbols.loader)loaderCopies++;
    if(a===symbols.client)copies++;
    const v=cart[a-0x8000];return fault?fault(a-symbols.client,v,copies,loaderCopies):v;
   }return home[a];
  },write(a,v){if(a>=0xc000)home[a]=v;},ioRead(){return 255;},ioWrite(){}};
 const cpu=createZ80();cpu.pc=symbols.boot;
 while(cpu.pc!==0xc000&&clock.tstates<600000)runZ80(cpu,bus,4,clock);
 return {entered:cpu.pc===0xc000,copies,loaderCopies,romReads,data:Buffer.from(home.subarray(0xc000,0xc000+client.length)),tstates:clock.tstates};
}
let r=run();assert(r.entered&&r.copies===1);assert.deepEqual(r.data,client);
const healthyReads=r.romReads,healthyTstates=r.tstates;
assert(healthyReads<client.length*3,'Fewer ROM reads than the old ROM-resident LDIR loop alone');
const loaderLength=fs.readFileSync('build/doom/doom-loader.bin').length;
for(let offset=0;offset<loaderLength;offset++){
 r=run((at,v,copy,loaderCopy)=>loaderCopy===1&&at===symbols.loader-symbols.client+offset?v^1:v);
 assert(r.entered&&r.loaderCopies===2&&r.copies===1);assert.deepEqual(r.data,client);
}
for(let offset=0;offset<client.length;offset++){
 r=run((at,v,copy)=>copy===1&&at===offset?v^1:v);
 assert(r.entered&&r.copies===2,`Retry at byte ${offset}`);assert.deepEqual(r.data,client);
}
r=run((at,v,copy)=>copy<=3&&at===23?v^128:v);
assert(r.entered&&r.copies===4);assert.deepEqual(r.data,client);
// Two opposing errors cancel the first sum; the rolling sum must detect them.
r=run((at,v,copy)=>copy===1?(at===3?(v+1)&255:at===4?(v-1)&255:v):v);
assert(r.entered&&r.copies===2);assert.deepEqual(r.data,client);
r=run((at,v)=>at===0?v^1:v);assert(!r.entered&&r.copies>=3);
console.log(`Bootstrap PASS: all ${loaderLength} loader and ${client.length} payload bytes retried after corruption, multiple bad copies, cancelling errors, persistent failure stays out of HOME; healthy ${healthyReads} ROM reads, ${healthyTstates} T-states`);
