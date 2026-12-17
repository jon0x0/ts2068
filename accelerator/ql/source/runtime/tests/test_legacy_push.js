const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'../..'),ctx={};vm.runInNewContext(fs.readFileSync(path.join(root,'third_party/z80/z80.js'),'utf8').replace(/^export /gm,'')+'\nthis.api={createZ80,runZ80}',ctx);
const report=JSON.parse(fs.readFileSync(path.join(root,(process.env.QL_LEGACY_OUTPUT||'build/io-push')+'/legacy-stream-results.json'),'utf8'));
for(const demo of report.cases){
 const home=new Uint8Array(65536).fill(0xa5);let tstates=0;
 for(const f of demo.frames){
  const dock=fs.readFileSync(path.join(root,f.dock)),frame=fs.readFileSync(path.join(root,f.frame));
  home[demo.sp]=0xf0;home[demo.sp+1]=0xdf;
  const bus={read:a=>(0x33&(1<<(a>>13)))?dock[a]:home[a],write:(a,v)=>{assert(!(0x33&(1<<(a>>13))),'write outside HOME');home[a]=v;},ioRead:()=>255,ioWrite:()=>{assert.fail('unexpected generated IO');}};
  const cpu=ctx.api.createZ80();cpu.pc=0;cpu.sp=0xdff0;const clock={tstates:0,stepAdded:0};
  while(cpu.pc!==demo.sp+2&&clock.tstates<1000000)ctx.api.runZ80(cpu,bus,4,clock);
  assert.equal(cpu.pc,demo.sp+2);assert.equal(cpu.sp,0xdff0);tstates+=clock.tstates;
  for(let y=0;y<192;y++)for(let plane=0;plane<2;plane++)for(let x=0;x<32;x++){
   const at=((y&192)<<5)|((y&7)<<8)|((y&56)<<2),a=(plane?0x6000:0x4000)+at+x;
   if(a===demo.sp||a===demo.sp+1)continue;
   const written=y>=demo.top&&y<demo.bottom&&(!demo.format||!plane);
   assert.equal(home[a],written?frame[plane*6144+at+x]:0xa5,demo.demo+' clipped pixels');
  }
 }
 demo.generated_z80_executed=true;demo.z80_tstates=tstates;console.log('PASS actual Z80 legacy PUSH, stack/clip/pixels:',demo.demo);
}
fs.writeFileSync(path.join(root,(process.env.QL_LEGACY_OUTPUT||'build/io-push')+'/legacy-stream-results.json'),JSON.stringify(report,null,2)+'\n');
