from pathlib import Path
p=Path('emulator/rp2350_runner/src/main.rs');s=p.read_text();s=s.replace('use std::{collections::BTreeMap,env,fs};','use std::{collections::BTreeMap,env,fs,io::{self,BufRead,Write}};')
s=s.replace(' let before=emu.core_cycles(0);',' emu.bus.atomics.clear_halted(0);\n let before=emu.core_cycles(0);',1).replace('if core.regs.r[15]==STOP{return Ok(elapsed);}','if emu.bus.atomics.is_halted(0)&&core.regs.r[15]==STOP+2{return Ok(elapsed.saturating_sub(1));}',1)
s=s.replace('args.get(2).map(|v|v.parse().unwrap())','args.get(2).filter(|v|!v.starts_with("--")).map(|v|v.parse().unwrap())',1)
s=s.replace('.step_quantum(1).build().map_err','.step_quantum(64).build().map_err',1).replace('emu.load_image(STOP,&[0xfe,0xe7]);','emu.load_image(STOP,&[0x00,0xbe]);',1)
s=s.replace(' for (function,arguments) in [("terrain_reset"',' if args.iter().any(|a|a=="--serve"){return serve(emu,symbols,root);}\n for (function,arguments) in [("terrain_reset"',1)
s=s.replace('fn main(){if let Err(e)=run()', 'fn main(){if env::args().any(|a|a=="--protocol"){println!("MBARM1");return;}if let Err(e)=run()',1)
i=s.index('fn main()')
serve='''fn read_ram(emu:&mut Emulator,address:u32,size:usize)->Vec<u8>{(0..size).map(|i|emu.bus.read8(address+i as u32,0)).collect()}
fn serve(mut emu:Emulator,symbols:BTreeMap<String,u32>,root:&str)->Result<(),String>{
 let get=|n:&str|symbols.get(n).copied().ok_or(format!("missing ELF symbol {n}"));
 let frame=get("frame")?;let palette=get("palette")?;let image=get("image")?;
 let asm=fs::read_to_string(format!("{root}/build/picocart-client.sym")).map_err(|e|e.to_string())?;
 let sp=asm.lines().find_map(|line|{let v:Vec<&str>=line.split_whitespace().collect();if v.len()==3&&v[0]=="compiled_sp"{u16::from_str_radix(v[2].trim_end_matches('H'),16).ok()}else{None}}).ok_or("compiled_sp missing")?;
 emu.poke(get("memory")?,image);emu.load_image(get("compiled_mode")?,&[1]);emu.load_image(get("compiled_sp_addr")?,&sp.to_le_bytes());emu.load_image(get("state")?,&[2]);
 call(&mut emu,&symbols,"terrain_reset",&[],1_000_000)?;call(&mut emu,&symbols,"terrain_palette",&[palette],1_000_000)?;
 let stdin=io::stdin();let mut stdout=io::stdout().lock();
 for line in stdin.lock().lines(){
  let line=line.map_err(|e|e.to_string())?;let v:Vec<u32>=line.split_whitespace().map(|x|x.parse::<u32>()).collect::<Result<_,_>>().map_err(|e|e.to_string())?;
  if v.len()!=3||v[0]>31||v[1]>240||v[2]<1||v[2]>4{return Err("invalid cycle frame request".into());}
  call(&mut emu,&symbols,"terrain_frame_period",&[v[1]],1_000_000)?;
  let step=call(&mut emu,&symbols,"terrain_step",&v[..2],10_000_000)?;
  let render=call(&mut emu,&symbols,"terrain_render",&[frame,v[2]],300_000_000)?+step;
  let present=call(&mut emu,&symbols,"present_frame",&[],30_000_000)?;
  let mut bytes=read_ram(&mut emu,palette,64);bytes.extend(read_ram(&mut emu,frame,12288));
  bytes.extend(render.to_le_bytes());bytes.extend(present.to_le_bytes());bytes.extend(read_ram(&mut emu,image,65536));
  stdout.write_all(&bytes).map_err(|e|e.to_string())?;stdout.flush().map_err(|e|e.to_string())?;
 }
 Ok(())
}
'''
s=s[:i]+serve+s[i:];i=s.rfind('\n}');s=s[:i]+'''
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
''' +s[i:];p.write_text(s)
