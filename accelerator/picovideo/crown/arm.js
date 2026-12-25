/* RP2350 Cortex-M33 instruction execution. Same ELF as native validation. */
class CrownArm {
 constructor({compiled=false,cooperative=true}={}){this.compiled=compiled;this.cooperative=cooperative}
 setCompiled(enabled){
  if(!this.api.emu_aot_enable)throw Error('Compiled ARM module unavailable; rebuild the ARM emulator');
  this.check(this.api.emu_aot_enable(enabled?1:0),'ARM binary compilation image check');
  this.compiled=enabled;
 }
 async init(){
  const [wasm,elf]=await Promise.all([fetch('rp2350.wasm?v=2.8.1-keys1').then(r=>{if(!r.ok)throw Error('ARM emulator unavailable');return r.arrayBuffer()}),fetch('picovideo-arm.elf?v=2.8.1-keys1').then(r=>r.arrayBuffer())]);
  this.api=(await WebAssembly.instantiate(wasm,{})).instance.exports;
  this.check(this.api.emu_create(),'CPU setup');this.symbols={};
  const bytes=new Uint8Array(elf),d=new DataView(elf),u16=n=>d.getUint16(n,true),u32=n=>d.getUint32(n,true);
  if(u32(0)!==0x464c457f||bytes[4]!==1)throw Error('Invalid ARM ELF');
  const segments=[];let flashSize=0;
  for(let i=0;i<u16(44);i++){
   const h=u32(28)+i*u16(42);if(u32(h)!==1)continue;
   const address=u32(h+8),data=bytes.slice(u32(h+4),u32(h+4)+u32(h+16));
   if(address>>>28===1)flashSize=Math.max(flashSize,address-0x10000000+data.length);
   segments.push({address,data});
  }
  const flash=new Uint8Array(flashSize);
  for(const s of segments)if(s.address>>>28===1)flash.set(s.data,s.address-0x10000000);else if(s.data.length)this.write(s.address,s.data);
  this.write(0x10000000,flash);
  for(let i=0;i<u16(48);i++){
   const h=u32(32)+i*u16(46);if(u32(h+4)!==2)continue;
   const strings=u32(32)+u32(h+24)*u16(46),base=u32(strings+16);
   for(let e=u32(h+16);e<u32(h+16)+u32(h+20);e+=u32(h+36)){
    let at=base+u32(e),end=at;while(bytes[end])end++;
    this.symbols[new TextDecoder().decode(bytes.subarray(at,end))]=u32(e+4);
   }
  }
  this.setCompiled(this.compiled);
  this.check(await this.call('crown_init'),'PicoVideo init');
  this.grid=await this.call('crown_grid');this.state=await this.call('crown_state');this.pixels=await this.call('crown_pixels');
 }
 check(code,operation){if(code)throw Error(`${operation} failed (${code})`)}
 write(address,data){const a=this.api;new Uint8Array(a.memory.buffer,a.emu_buffer(),data.length).set(data);this.check(a.emu_load(address,data.length),'ARM memory load')}
 async call(name,arg=0){
  const a=this.api,address=this.symbols[name];if(!address)throw Error(`Missing ARM entry: ${name}`);
  this.check(a.emu_begin(address),'ARM call');
  this.check(a.emu_arg0(arg),'ARM argument');let status=0;
  // Rendering already runs in a dedicated worker. Compiled calls must not
  // incur timer throttling between CPU slices (especially in background tabs).
  while(!(status=a.emu_run(this.compiled||!this.cooperative?100000:2000))){
   if(!this.compiled&&this.cooperative)await new Promise(r=>setTimeout(r,0));
  }
  if(status!==1)throw Error(`ARM execution ${status===2?'fault':'budget exceeded'} at 0x${a.emu_pc().toString(16)}`);
  this.cycles=a.emu_cycles();return a.emu_result();
 }
 async frame(grid,state){
  this.write(this.grid,grid);this.write(this.state,new Uint8Array(state.buffer,state.byteOffset,state.byteLength));
  return this.render();
 }
 async packet(packet){
  const address=await this.call('crown_split_buffer');this.write(address,packet);
  const pushBytes=await this.call('crown_split_push_bytes',packet.length);
  if(!pushBytes)throw Error('PicoCart PUSH compilation failed');
  this.check(await this.call('crown_split_submit',packet.length),'Split-link submit');
  const pointer=await this.call('crown_split_reply'),bytes=await this.call('crown_split_reply_bytes');
  this.check(this.api.emu_read(pointer,bytes),'Split acknowledgement');
  return {reply:new Uint8Array(this.api.memory.buffer,this.api.emu_buffer(),bytes).slice(),pushBytes};
 }
 async render(){
  const a=this.api;
  this.check(await this.call('crown_draw'),'PicoVideo draw');this.drawCycles=this.cycles;
  this.check(await this.call('crown_scanout'),'PicoVideo scanout');this.scanoutCycles=this.cycles;
  this.cycles=this.drawCycles+this.scanoutCycles;
  this.check(this.api.emu_read(this.pixels,320*200*4),'ARM scanout read');
  return new Uint8ClampedArray(this.api.memory.buffer,this.api.emu_buffer(),320*200*4).slice();
 }
}
if(typeof module!=='undefined')module.exports=CrownArm;
