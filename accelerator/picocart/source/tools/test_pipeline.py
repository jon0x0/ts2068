from pathlib import Path
p=Path('tests/test_compiled_transfer.js');s=p.read_text();s=s.replace(" const cpu=createZ80();cpu.pc=sym.copy_frame;",''' if(mode==='unrolled'){
  const code=[];for(const [src,dst] of [[0x8000,0x4000],[0x9800,0x6000]]){
   code.push(0x21,src&255,src>>8,0x11,dst&255,dst>>8,0x01,0,24);const loop=0xd000+code.length;
   for(let i=0;i<32;i++)code.push(0xed,0xa0);code.push(0xea,loop&255,loop>>8);
  }code.push(0xc9);ram.set(code,0xd000);
 }
 const cpu=createZ80();cpu.pc=mode==='unrolled'?0xd000:sym.copy_frame;''')
s=s.replace("const baseline=execute('full','ldir');", "const baseline=execute('full','ldir');execute('full','unrolled');")
p.write_text(s)
p=Path('tests/test_picocart.c');s=p.read_text();i=s.index(' ref[6]=2;n=wrap(container',s.index('bind_cart("ONE.DCK");assert(command(3)'))
s=s[:i]+''' assert(image[0xb107]==15);
 for(unsigned row=0;row<192;row++){assert(image[0xb200+row*2]==0);assert(image[0xb201+row*2]==32);}
 assert(command(9)==2);assert(!memcmp(old_frame,image+0x8000,sizeof old_frame));
 assert(command(10)==2);
 for(unsigned row=0;row<192;row++){
  unsigned first=image[0xb200+row*2],length=image[0xb201+row*2];assert(length<=32);if(length)assert(first+length<=32);
  for(unsigned plane=0;plane<2;plane++)for(unsigned col=0;col<32;col++){
   unsigned at=plane*6144+row*32+col;
   if(col>=first&&col<first+length)old_frame[at]=image[0x8000+at];
  }
 }
 assert(!memcmp(old_frame,image+0x8000,sizeof old_frame));
 image[0xb116]=0;image[0xb117]=0xc7;assert(command(11)==2);assert(command(3)==2);
 static uint8_t saved_code[65536];memcpy(saved_code,image,sizeof image);
 assert(command(9)==2);assert(!memcmp(saved_code,image,0x4000));assert(!memcmp(saved_code+0x8000,image+0x8000,0x3000));
 assert(command(10)==2);assert(image[0]==0xf3);
 /* Rebind clears compiled mode, retained delta state and queued frames. */
 bind_cart("ONE.DCK");assert(command(3)==2);memcpy(old_frame,image+0x8000,sizeof old_frame);
 puts("Pipelined immutable stream, explicit present, delta spans and compiled negotiation: PASS");
''' +s[i:];p.write_text(s)
p=Path('tests/test_cart_full_rom.mjs');s=p.read_text();s=s.replace('const source=fs.readFileSync',"const compiled=process.argv.includes('--compiled');\nif(compiled){for(let i=0;i<2;i++)m.dock[i]=new Uint8Array(8192);}\nconst program=compiled?fs.readFileSync('build/compiled-full.bin'):null;\nconst source=fs.readFileSync",1)
s=s.replace('prepareCalls=0,ticks=0;', 'prepareCalls=0,ticks=0,frames=0,checkedFrame=0;')
s=s.replace('  if(a===symbols.start)entered++;','  if(a===symbols.start)entered++;\n  if(a===symbols.frame_loop)frames++;')
s=s.replace('if(a===symbols.read_time&&!matched){','if(a===symbols.read_time&&frames!==checkedFrame){\n   checkedFrame=frames;')
s=s.replace('assert(ticks>0);','if(!compiled)assert(ticks>0);')
s=s.replace('matched=true;keys[6]&=~16;', 'matched=true;if(frames>=3)keys[6]&=~16;')
s=s.replace('set(0xb100,0xc7);set(0xb101,1);','set(0xb100,0xc7);set(0xb101,1);set(0xb107,compiled?15:0);')
s=s.replace("if(cmd===3){for(let i=0;i<12288;i++)set(0x8000+i,frame[i]);", "if(cmd===3||cmd===10){if(compiled){for(let i=0;i<0x4000;i++)set(i,program[i]);for(let i=0x8000;i<0xb000;i++)set(i,program[i]);}else{for(let i=0;i<12288;i++)set(0x8000+i,frame[i]);}")
s=s.replace('  else if(cmd===8)', '  else if(cmd===9){set(0xb102,2);}\n  else if(cmd===8)')
s=s.replace('assert(matched);assert(standby);','assert(matched);assert(frames>=3);assert(standby);');p.write_text(s)
