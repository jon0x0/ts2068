use std::{collections::BTreeMap,env,fs,io::{self,BufRead,Read,Write}};
use rp2350_emu::{Config,Emulator,EmulatorBuilder};
fn u16le(b:&[u8],i:usize)->usize{u16::from_le_bytes(b[i..i+2].try_into().unwrap()) as usize}
fn u32le(b:&[u8],i:usize)->u32{u32::from_le_bytes(b[i..i+4].try_into().unwrap())}
fn name(b:&[u8],i:usize)->String{let end=b[i..].iter().position(|&v|v==0).unwrap();String::from_utf8_lossy(&b[i..i+end]).into_owned()}
fn elf_load(emu:&mut Emulator,b:&[u8])->BTreeMap<String,u32>{
 assert_eq!(&b[..7],b"\x7fELF\x01\x01\x01");
 let ph=u32le(b,28) as usize;
 for i in 0..u16le(b,44){let h=ph+i*u16le(b,42);if u32le(b,h)!=1{continue;}
  let offset=u32le(b,h+4) as usize;let addr=u32le(b,h+8);let size=u32le(b,h+16) as usize;
  if addr>>28==2{emu.load_image(addr,&b[offset..offset+size]);}
 }
 let sh=u32le(b,32) as usize;let se=u16le(b,46);let mut symbols=BTreeMap::new();
 for i in 0..u16le(b,48){let h=sh+i*se;if u32le(b,h+4)!=2{continue;}
  let strings=sh+u32le(b,h+24) as usize*se;let so=u32le(b,strings+16) as usize;
  let off=u32le(b,h+16) as usize;let size=u32le(b,h+20) as usize;let stride=u32le(b,h+36) as usize;
  for e in (off..off+size).step_by(stride){let n=name(b,so+u32le(b,e) as usize);if !n.is_empty(){symbols.insert(n,u32le(b,e+4));}}
 }
 symbols
}
const STOP:u32=0x20080000; // idle core-1 scratch area, outside the core-0 stack
fn call(emu:&mut Emulator,sym:&BTreeMap<String,u32>,function:&str,args:&[u32],budget:u64)->Result<u64,String>{
 let addr=*sym.get(function).ok_or(format!("missing ELF symbol {function}"))?;
 emu.bus.atomics.clear_halted(0);
 let before=emu.core_cycles(0);
 emu.load_image(0x20081800,&[0xa5;2048]);
 let mut lowest_sp=0x20082000;
 {let core=emu.core_mut(0);core.regs.r[15]=addr&!1;core.regs.r[14]=STOP|1;core.regs.r[13]=0x20082000;core.regs.msp=0x20082000;core.regs.xpsr=1<<24;core.regs.primask=1;for(i,&v)in args.iter().enumerate(){core.regs.r[i]=v;}}
 loop{
  let previous_pc=emu.core(0).regs.r[15];
  emu.step().map_err(|e|format!("{e:?}"))?;
  let core=emu.core(0);let elapsed=emu.core_cycles(0)-before;
  lowest_sp=lowest_sp.min(core.regs.r[13]);
  if lowest_sp<0x20081800{return Err(format!("{function}: exceeded firmware's 2048-byte core-0 stack; SP={lowest_sp:08x}"));}
  if emu.bus.atomics.is_halted(0)&&core.regs.r[15]==STOP+2{
   let bottom=emu.bus.read8(0x20081800,0);if bottom!=0xa5{return Err("stack canary overwritten".into());}
   return Ok(elapsed.saturating_sub(1));}
  if core.has_pending_fault()||core.regs.xpsr&0x1ff!=0{return Err(format!("{function}: ARM fault at PC={:08x}, xPSR={:08x}, CFSR={:08x}, BFAR={:08x}, previous_PC={previous_pc:08x}, opcode={:08x}, cycles={elapsed}",core.regs.r[15],core.regs.xpsr,core.ppb.cfsr,core.ppb.bfar,emu.peek(previous_pc)));}
  if elapsed>=budget{return Err(format!("{function}: budget exceeded; PC={:08x}, cycles={elapsed}",core.regs.r[15]));}
 }
}
fn run()->Result<(),String>{
 let args:Vec<String>=env::args().collect();let root=args.get(1).ok_or("usage: terrain-cycle-runner WORKSPACE [quality]")?;
 let quality:u32=args.get(2).filter(|v|!v.starts_with("--")).map(|v|v.parse().unwrap()).unwrap_or(4);
 let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(64).build().map_err(|e|format!("{e:?}"))?;
 emu.load_bootrom(&fs::read(format!("{root}/third_party/picoem/roms/rp2350/bootrom-combined.bin")).map_err(|e|e.to_string())?);
 let firmware=env::var("QL_RUNTIME_FIRMWARE").unwrap_or_else(|_|format!("{root}/build/runtime/romemu"));
 let mut flash=fs::read(format!("{firmware}.bin")).map_err(|e|e.to_string())?;
 if let Ok(path)=env::var("QL_RUNTIME_DISK"){
  let disk=fs::read(path).map_err(|e|e.to_string())?;
  if disk.len()>0x170000{return Err("disk exceeds PicoCart volume".into());}
  flash.resize(0x200000,0xff);flash[0x80000..0x80000+disk.len()].copy_from_slice(&disk);
 }
 emu.load_flash(&flash);
 let symbols=elf_load(&mut emu,&fs::read(format!("{firmware}.elf")).map_err(|e|e.to_string())?);
 emu.bus.atomics.set_halted(1);emu.load_image(STOP,&[0x00,0xbe]);
 for cp in [0,4,5,10,11]{emu.core_mut(0).enable_coprocessor(cp);}
 if let Some(i)=args.iter().position(|a|a=="--mailbox"){
  let file=args.get(i+1).ok_or("--mailbox requires APC path")?;
  return mailbox(emu,symbols,file);
 }
 if args.iter().any(|a|a=="--serve"){return serve(emu,symbols,root);}
 activate(&mut emu,&symbols,root,quality)?;
 let cycles=render_module(&mut emu,&symbols,0,16)?;
 println!("{{\"module\":\"ABI2\",\"cycles\":{cycles}}}");
 Ok(())
}
fn read_ram(emu:&mut Emulator,address:u32,size:usize)->Vec<u8>{(0..size).map(|i|emu.bus.read8(address+i as u32,0)).collect()}
fn upload_address(emu:&mut Emulator,sym:&BTreeMap<String,u32>)->Result<u32,String>{
 if !sym.contains_key("pc_upload_workspace"){return Ok(sym["upload"]);}
 // Clock-profile/video firmware shares staging storage. Its upload symbol
 // is a pointer initialized by the real BEGIN command, not a byte array.
 emu.load_image(sym["command"],&[1]);emu.load_image(sym["state"],&[1]);
 call(emu,sym,"cp_poll",&[],20_000_000)?;
 let address=emu.peek(sym["upload"]);
 if !(0x20000000..0x20080000).contains(&address){return Err("invalid shared upload workspace".into());}
 Ok(address)
}
/* Binary integration worker: executes the actual mapped-memory protocol and
 * relocated application, then returns the DOCK image to the real Z80 machine.
 * This does not model the physical bus-serving core or contention. */
fn mailbox(mut emu:Emulator,sym:BTreeMap<String,u32>,file:&str)->Result<(),String>{
 let bytes=fs::read(file).map_err(|e|e.to_string())?;
 let upload=upload_address(&mut emu,&sym)?;
 emu.load_image(upload,&bytes);emu.poke(sym["uploaded"],bytes.len() as u32);
 emu.load_image(sym["command"],&[2]);emu.load_image(sym["state"],&[1]);
 call(&mut emu,&sym,"cp_poll",&[],20_000_000)?;
 if emu.bus.read8(sym["state"],0)!=0{return Err("mailbox module activation failed".into());}
 let image=sym["image"];emu.poke(sym["memory"],image);
 for n in ["mode","started"]{emu.load_image(sym[n],&[1]);}
 if env::var_os("QL_RUNTIME_HANDSHAKE").is_some(){emu.load_image(sym["started"],&[0]);}
 for n in ["store_requested","pending","needs_module","host_upload","prepared","compiled_mode","frame_published","last_request"]{emu.load_image(sym[n],&[0]);}
 let mut stdin=io::stdin().lock();let mut stdout=io::stdout().lock();let mut input=vec![0u8;65536];
 loop{
  match stdin.read_exact(&mut input){Ok(())=>{},Err(e) if e.kind()==io::ErrorKind::UnexpectedEof=>break,Err(e)=>return Err(e.to_string())}
  emu.load_image(image,&input);
  let cycles=call(&mut emu,&sym,"pc_poll",&[],300_000_000)?;
  stdout.write_all(&read_ram(&mut emu,image,65536)).map_err(|e|e.to_string())?;
  stdout.write_all(&cycles.to_le_bytes()).map_err(|e|e.to_string())?;
  stdout.flush().map_err(|e|e.to_string())?;
 }
 Ok(())
}
fn activate(emu:&mut Emulator,sym:&BTreeMap<String,u32>,root:&str,quality:u32)->Result<(),String>{
 let file=if quality==3{"terrain-detail-v2.apc"}else if quality==1{"pattern-v2.apc"}else{"terrain-v2.apc"};
 let module_path=env::var("PICOCART_CYCLE_MODULE").unwrap_or_else(|_|format!("{root}/build/{file}"));
 let bytes=fs::read(module_path).map_err(|e|e.to_string())?;
 let upload=upload_address(emu,sym)?;
 emu.load_image(upload,&bytes);emu.poke(sym["uploaded"],bytes.len() as u32);
 emu.load_image(sym["command"],&[2]);emu.load_image(sym["state"],&[1]);
 call(emu,sym,"cp_poll",&[],20_000_000)?;
 if emu.bus.read8(sym["state"],0)!=0{return Err(format!("module activation error {}",emu.bus.read8(sym["error"],0)));} Ok(())
}
fn render_module(emu:&mut Emulator,sym:&BTreeMap<String,u32>,keys:u32,dt:u32)->Result<u64,String>{
 emu.load_image(sym["keys"],&[keys as u8]);emu.load_image(sym["dt"],&[dt as u8]);emu.poke(sym["period_ms"],dt);
 emu.load_image(sym["command"],&[3]);emu.load_image(sym["state"],&[1]);
 let cycles=call(emu,sym,"cp_poll",&[],300_000_000)?;
 if emu.bus.read8(sym["state"],0)!=2{return Err(format!("module RUN error {}",emu.bus.read8(sym["error"],0)));} Ok(cycles)
}
fn serve(mut emu:Emulator,symbols:BTreeMap<String,u32>,root:&str)->Result<(),String>{
 let get=|n:&str|symbols.get(n).copied().ok_or(format!("missing ELF symbol {n}"));
 let frame=get("frame")?;let palette=get("palette")?;let image=get("image")?;
 let asm=fs::read_to_string(format!("{root}/build/picocart-client.sym")).map_err(|e|e.to_string())?;
 let sp=asm.lines().find_map(|line|{let v:Vec<&str>=line.split_whitespace().collect();if v.len()==3&&v[0]=="compiled_sp"{u16::from_str_radix(v[2].trim_end_matches('H'),16).ok()}else{None}}).ok_or("compiled_sp missing")?;
 emu.poke(get("memory")?,image);emu.load_image(get("compiled_mode")?,&[1]);emu.load_image(get("compiled_sp_addr")?,&sp.to_le_bytes());emu.load_image(get("state")?,&[2]);
 let mut loaded_quality=0;
 let stdin=io::stdin();let mut stdout=io::stdout().lock();
 for line in stdin.lock().lines(){
  let line=line.map_err(|e|e.to_string())?;let v:Vec<u32>=line.split_whitespace().map(|x|x.parse::<u32>()).collect::<Result<_,_>>().map_err(|e|e.to_string())?;
  if v.len()!=3||v[0]>255||v[1]>240||v[2]<1||v[2]>4{return Err("invalid cycle frame request".into());}
  if loaded_quality!=v[2]{activate(&mut emu,&symbols,root,v[2])?;loaded_quality=v[2];}
  let mut render=render_module(&mut emu,&symbols,v[0],v[1])?;
  // Optional fixture driver: exercise the same bounded input service used by
  // the Fire Z80 client to upload an external full-resolution photo layer.
  if let Ok(asset_path)=env::var("PICOCART_PHOTO_ASSET"){
   if emu.bus.read8(palette+13,0)==3&&emu.bus.read8(palette+14,0)==0xa5{
    let asset=fs::read(asset_path).map_err(|e|e.to_string())?;
    if asset.len()!=12288{return Err("photo fixture must be one ECM frame".into());}
    let input=image+0xb180;
    for off in (0..12288).step_by(48){
     let mut packet=[0u8;64];packet[1]=0xf2;packet[2..4].copy_from_slice(&(off as u16).to_le_bytes());packet[8..56].copy_from_slice(&asset[off..off+48]);
     emu.load_image(input,&packet);render+=call(&mut emu,&symbols,"cp_set_input",&[input,64],100_000)?;
     render+=render_module(&mut emu,&symbols,v[0],v[1])?;
    }
    emu.load_image(input,&[0;64]);render+=call(&mut emu,&symbols,"cp_set_input",&[input,64],100_000)?;
    render+=render_module(&mut emu,&symbols,v[0],v[1])?;
   }
  }
  let present=call(&mut emu,&symbols,"present_frame",&[],30_000_000)?;
  let mut bytes=read_ram(&mut emu,palette,64);bytes.extend(read_ram(&mut emu,frame,12288));
  bytes.extend(render.to_le_bytes());bytes.extend(present.to_le_bytes());bytes.extend(read_ram(&mut emu,image,65536));
  stdout.write_all(&bytes).map_err(|e|e.to_string())?;stdout.flush().map_err(|e|e.to_string())?;
 }
 Ok(())
}
fn main(){if env::args().any(|a|a=="--protocol"){println!("MBARM1");return;}if let Err(e)=run(){eprintln!("{e}");std::process::exit(1);}}

#[cfg(test)]
mod tests {
 use super::*;
 #[test]
 fn compiler_vpush_vpop_alias_preserves_s16_s31(){
  let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();
  emu.bus.atomics.set_halted(1);for cp in [10,11]{emu.core_mut(0).enable_coprocessor(cp);}
  // VPUSH {d8-d15}; B .; VPOP {d8-d15}; B .
  emu.load_image(0x20080000,&[0x2d,0xed,0x10,0x8b,0xfe,0xe7,0xbd,0xec,0x10,0x8b,0xfe,0xe7]);
  {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.r[13]=0x20081000;c.regs.msp=0x20081000;c.regs.primask=1;for i in 16..32{c.regs.s[i]=f32::from_bits(0x3f800000+i as u32);}}
  for _ in 0..100{if emu.core(0).regs.r[15]==0x20080004{break;}emu.step().unwrap();}
  assert_eq!(emu.core(0).regs.r[15],0x20080004);assert_eq!(emu.core(0).regs.r[13],0x20080fc0);assert_eq!(emu.core(0).ppb.cfsr,0);
  {let c=emu.core_mut(0);for i in 16..32{c.regs.s[i]=0.0;}c.regs.r[15]=0x20080006;}
  for _ in 0..100{if emu.core(0).regs.r[15]==0x2008000a{break;}emu.step().unwrap();}
  assert_eq!(emu.core(0).regs.r[13],0x20081000);for i in 16..32{assert_eq!(emu.core(0).regs.s[i].to_bits(),0x3f800000+i as u32);}
 }
 #[test]
 fn compiler_vrintm_floors_both_signs(){
  let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();
  emu.bus.atomics.set_halted(1);emu.core_mut(0).enable_coprocessor(10);
  emu.load_image(0x20080000,&[0xfb,0xfe,0x67,0x7a,0xfe,0xe7]);
  for (input,expected) in [(2.75f32,2.0f32),(-2.25,-3.0),(-0.0,-0.0),(f32::INFINITY,f32::INFINITY)]{
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.s[15]=input;c.regs.primask=1;}
   for _ in 0..10{if emu.core(0).regs.r[15]==0x20080004{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.s[15].to_bits(),expected.to_bits());
  }
 }

 #[test]
 fn compiler_maxnum_and_minnum_write_odd_destination(){
  let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();
  emu.bus.atomics.set_halted(1);emu.core_mut(0).enable_coprocessor(10);
  emu.load_image(0x20080000,&[0xc6,0xfe,0x27,0xda,0xc6,0xfe,0x67,0xea,0xfe,0xe7]);
  {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.primask=1;c.regs.s[12]=4.0;c.regs.s[15]=-2.0;c.regs.s[26]=99.0;}
  for _ in 0..20{if emu.core(0).regs.r[15]==0x20080008{break;}emu.step().unwrap();}
  assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.s[27],4.0);assert_eq!(emu.core(0).regs.s[29],-2.0);assert_eq!(emu.core(0).regs.s[26],99.0);
 }
 #[test]
 fn vsel_condition_bits_do_not_overlap_destination(){
  for (hw0,hw1,flags,dest) in [(0xfe01u16,0x0a02u16,1u32<<30,0usize),(0xfe51,0x0a02,1<<28,1),(0xfe61,0x1a02,(1<<31)|(1<<28),3),(0xfe71,0x2a02,0,5)]{
   let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();emu.bus.atomics.set_halted(1);emu.core_mut(0).enable_coprocessor(10);
   let code=[hw0 as u8,(hw0>>8) as u8,hw1 as u8,(hw1>>8) as u8,0xfe,0xe7];emu.load_image(0x20080000,&code);
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.xpsr=(1<<24)|flags;c.regs.primask=1;c.regs.s[2]=11.0;c.regs.s[4]=22.0;}
   for _ in 0..20{if emu.core(0).regs.r[15]==0x20080004{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.s[dest],11.0);
  }
 }

 #[test]
 fn compiler_fixed_point_float_conversion(){
  for (hw0,hw1,raw,expected) in [(0xeefau16,0x7aefu16,(-5i32) as u32,-2.5f32),(0xeefb,0x7aef,5,2.5),(0xeefa,0x7a44,0xff80,-0.5),(0xeefb,0x7a44,128,0.5)]{
   let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();emu.bus.atomics.set_halted(1);emu.core_mut(0).enable_coprocessor(10);
   emu.load_image(0x20080000,&[hw0 as u8,(hw0>>8) as u8,hw1 as u8,(hw1>>8) as u8,0xfe,0xe7]);
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.primask=1;c.regs.s[15]=f32::from_bits(raw);}
   for _ in 0..20{if emu.core(0).regs.r[15]==0x20080004{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.s[15],expected);
  }
 }

 #[test]
 fn compiler_vrint_variants_and_float_to_fixed(){
  for (hw0,hw1,input,expected) in [(0xfef9u16,0x7a67u16,-2.5f32,(-2.0f32).to_bits()),(0xfef8,0x7a67,-2.5,(-3.0f32).to_bits()),(0xfefa,0x7a67,-2.5,(-2.0f32).to_bits()),(0xeeff,0x7aed,2.125,68),(0xeefe,0x7aed,-2.125,(-68i32) as u32)]{
   let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();emu.bus.atomics.set_halted(1);emu.core_mut(0).enable_coprocessor(10);
   emu.load_image(0x20080000,&[hw0 as u8,(hw0>>8) as u8,hw1 as u8,(hw1>>8) as u8,0xfe,0xe7]);
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.primask=1;c.regs.s[15]=input;}
   for _ in 0..20{if emu.core(0).regs.r[15]==0x20080004{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.s[15].to_bits(),expected);
  }
 }

 #[test]
 fn return_trap_counts_same_cycles_at_different_quanta(){
  let mut counts=vec![];
  for quantum in [1,64]{
   let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(quantum).build().unwrap();emu.bus.atomics.set_halted(1);
   // MOVS r0,#0; ADDS r0,#1; CMP r0,#100; BNE back; BX LR
   emu.load_image(0x20080000,&[0,0x20,1,0x30,100,0x28,0xfc,0xd1,0x70,0x47]);emu.load_image(STOP,&[0,0xbe]);
   let symbols=BTreeMap::from([("loop".into(),0x20080001)]);
   let cycles=call(&mut emu,&symbols,"loop",&[],10000).unwrap();assert_eq!(emu.core(0).regs.r[0],100);counts.push(cycles);
  }
  assert_eq!(counts[0],counts[1]);assert!(counts[0]>300);
 }

 #[test]
 fn table_branch_uses_architectural_pc_even_when_halfword_aligned(){
  let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();emu.bus.atomics.set_halted(1);
  emu.load_image(0x20080000,&[1,0x20,0xdf,0xe8,0,0xf0,3,5,0,0xbf,0,0xbf,11,0x21,0xfe,0xe7,22,0x21,0xfe,0xe7]);
  for _ in 0..2{
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.primask=1;c.regs.r[1]=0;}
   for _ in 0..40{if emu.core(0).regs.r[15]==0x20080012{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.core(0).regs.r[1],22);
  }
 }

 #[test]
 fn mailbox_acquire_release_preserves_pc_and_transfer_width(){
  for (kind,expected) in [(0x8fu8,0xaabbcc44u32),(0x9f,0xaabb3344),(0xaf,0x11223344)]{
   let mut emu=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();emu.bus.atomics.set_halted(1);
   // STL{B,H,word} r3,[r2]; LDA{B,H,word} r4,[r2]; B .
   emu.load_image(0x20080000,&[0xc2,0xe8,kind,0x3f,0xd2,0xe8,kind,0x4f,0xfe,0xe7]);emu.poke(0x20080100,0xaabbccdd);
   {let c=emu.core_mut(0);c.regs.r[15]=0x20080000;c.regs.primask=1;c.regs.r[2]=0x20080100;c.regs.r[3]=0x11223344;}
   for _ in 0..30{if emu.core(0).regs.r[15]==0x20080008{break;}emu.step().unwrap();}
   assert_eq!(emu.core(0).regs.r[15],0x20080008);assert_eq!(emu.core(0).ppb.cfsr,0);assert_eq!(emu.peek(0x20080100),expected);
   assert_eq!(emu.core(0).regs.r[4],match kind{0x8f=>0x44,0x9f=>0x3344,_=>0x11223344});
  }
 }

}
