//! Direct target-code experiment, deliberately NOT the firmware loader.
//! Oversized candidates may execute here; that does not make them valid APCs.
use std::{collections::BTreeMap,env,fs};
use rp2350_emu::{Config,Emulator,EmulatorBuilder};
const BASE:u32=0x20000000;
const FRAME:u32=0x20060000;
const PAL:u32=0x20063000;
const INPUT:u32=0x20063100;
const API:u32=0x20063200;
const CALL:u32=0x20063300;
const CLOCK:u32=0x20063400;
const STOP:u32=0x2007fff0;
fn u16le(b:&[u8],i:usize)->usize {u16::from_le_bytes(b[i..i+2].try_into().unwrap()) as usize}
fn u32le(b:&[u8],i:usize)->u32 {u32::from_le_bytes(b[i..i+4].try_into().unwrap())}
fn load(e:&mut Emulator,b:&[u8])->BTreeMap<String,u32> {
    assert_eq!(&b[..7],b"\x7fELF\x01\x01\x01");
    let sh=u32le(b,32) as usize;let stride=u16le(b,46);let count=u16le(b,48);
    let section=|i:usize|sh+i*stride;
    let mut symbols=BTreeMap::new();
    for i in 0..count {
        let h=section(i);let kind=u32le(b,h+4);let flags=u32le(b,h+8);
        let offset=u32le(b,h+16) as usize;let bytes=u32le(b,h+20) as usize;
        if flags&2!=0 && bytes>0 {
            let address=BASE+u32le(b,h+12);
            assert!(address+bytes as u32<=FRAME,"candidate overlaps runner buffers");
            if kind!=8 {e.load_image(address,&b[offset..offset+bytes]);}
            else {e.load_image(address,&vec![0;bytes]);}
        }
        if kind==2 {
            let strings=section(u32le(b,h+24) as usize);let so=u32le(b,strings+16) as usize;
            let entry=u32le(b,h+36) as usize;
            for at in (offset..offset+bytes).step_by(entry) {
                let start=so+u32le(b,at) as usize;
                let end=start+b[start..].iter().position(|&v|v==0).unwrap();
                if start!=end && u16le(b,at+14)!=0 {
                    symbols.insert(String::from_utf8_lossy(&b[start..end]).into_owned(),BASE+u32le(b,at+4));
                }
            }
        }
    }
    for i in 0..count {
        let h=section(i);
        if u32le(b,h+4)!=9 {continue;}
        let target=section(u32le(b,h+28) as usize);
        if u32le(b,target+8)&2==0 {continue;}
        let off=u32le(b,h+16) as usize;let size=u32le(b,h+20) as usize;
        for at in (off..off+size).step_by(8) {
            let kind=u32le(b,at+4)&255;
            if kind==2 {
                let address=BASE+u32le(b,at);let value=e.peek(address);
                e.poke(address,value+BASE);
            } else {assert!([0,3,10,30,102,103].contains(&kind),"unsupported relocation {kind}");}
        }
    }
    symbols
}
fn invoke(e:&mut Emulator,entry:u32,event:u32)->u64 {
    e.poke(CALL+8,event);
    e.bus.atomics.clear_halted(0);let before=e.core_cycles(0);
    {let c=e.core_mut(0);c.regs.r[0]=API;c.regs.r[1]=CALL;c.regs.r[15]=entry&!1;
     c.regs.r[14]=STOP|1;c.regs.r[13]=0x2007f000;c.regs.msp=0x2007f000;
     c.regs.xpsr=1<<24;c.regs.primask=1;}
    loop {
        e.step().unwrap();let elapsed=e.core_cycles(0)-before;let c=e.core(0);
        if e.bus.atomics.is_halted(0) && c.regs.r[15]==STOP+2 {return elapsed.saturating_sub(1);}
        assert!(!c.has_pending_fault() && c.regs.xpsr&0x1ff==0,"ARM fault PC={:08x}",c.regs.r[15]);
        assert!(elapsed<100_000_000,"target call exceeded instruction budget");
    }
}
fn request(e:&mut Emulator,entry:u32,p:&[u8;64])->u64 {
    e.load_image(INPUT,p);let cycles=invoke(e,entry,2);
    assert_eq!(e.bus.read8(FRAME+4,0),0,"application packet failed");cycles
}
fn main() {
    let file=env::args().nth(1).expect("usage: ql-feasibility-runner ELF");
    let mut e=EmulatorBuilder::new(Config{sys_clk_hz:150_000_000}).step_quantum(1).build().unwrap();
    e.bus.atomics.set_halted(1);
    for cp in [0,4,5,10,11] {e.core_mut(0).enable_coprocessor(cp);}
    let symbols=load(&mut e,&fs::read(file).unwrap());let entry=symbols["entry"];
    e.load_image(STOP,&[0x00,0xbe]);e.load_image(CLOCK,&[0x00,0x20,0x70,0x47]);
    let api=[2,64,CLOCK|1,symbols["memcpy"],symbols["memset"],0,0,0,0,0,0,0,0,0,0,0];
    for (i,v) in api.iter().enumerate() {e.poke(API+i as u32*4,*v);}
    let call=[2,48,1,FRAME,PAL,12288,64,0,0,INPUT,64,0];
    for (i,v) in call.iter().enumerate() {e.poke(CALL+i as u32*4,*v);}
    let init_cycles=invoke(&mut e,entry,1);
    let mut image=vec![0u8;49152];image[..4].copy_from_slice(&0x3fffcu32.to_be_bytes());
    image[4..8].copy_from_slice(&0x100u32.to_be_bytes());
    image[0x100..0x110].copy_from_slice(&[0x70,0,0x20,0x7c,0,2,0,0,0x30,0xbc,0x55,0xaa,0x52,0x80,0x60,0xfc]);
    let mut packet=[0u8;64];packet[1]=1;request(&mut e,entry,&packet);
    for at in (0..image.len()).step_by(56) {
        let n=(image.len()-at).min(56);packet=[0;64];packet[1]=2;
        packet[2..4].copy_from_slice(&(at as u16).to_le_bytes());packet[4]=n as u8;
        packet[8..8+n].copy_from_slice(&image[at..at+n]);request(&mut e,entry,&packet);
    }
    packet=[0;64];packet[1]=3;request(&mut e,entry,&packet);
    packet[1]=4;packet[2]=4;request(&mut e,entry,&packet);
    assert_eq!(e.peek(FRAME+12),1);request(&mut e,entry,&packet);assert_eq!(e.peek(FRAME+12),3);
    packet[2]=0;packet[3]=16;
    let run_cycles=request(&mut e,entry,&packet);
    assert_eq!(e.peek(FRAME+20),4096);assert_eq!(e.peek(FRAME+12),2051);
    packet=[0;64];packet[1]=6;let colour_cycles=request(&mut e,entry,&packet);
    assert_eq!(e.bus.read8(FRAME+64,0),28);assert_eq!(e.bus.read8(FRAME+65,0),224);
    packet[1]=5;let mono_cycles=request(&mut e,entry,&packet);assert_eq!(e.bus.read8(FRAME+64,0),0xf0);
    println!("{{\"target_execution_passed\":true,\"loader_used\":false,\"clock_service\":\"constant zero for deterministic instruction cap\",\"sys_clk_hz\":150000000,\"init_cycles\":{init_cycles},\"run_4096_steps_cycles\":{run_cycles},\"colour_16_rows_cycles\":{colour_cycles},\"mono_192_rows_cycles\":{mono_cycles}}}");
}
