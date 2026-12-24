/* Bounded execution of the PUSH compiler's Z80 subset into native HOME RAM.
 * Counts base Z80 T-states; electrical fetch waits/handshakes are separate. */
(function(root,factory){if(typeof module==='object'&&module.exports)module.exports=factory();else root.CrownNativePush=factory()})(typeof self!=='undefined'?self:this,function(){
 const SAVED=0xb1f0,RETURN=0xb300,STACK=0xbffe;
 function memory(attributesOnly){const m=new Uint8Array(65536);if(attributesOnly)m.fill(240,0x4000,0x5800);m[SAVED]=STACK&255;m[SAVED+1]=STACK>>8;return m}
 function execute(code,m){
  let pc=0,sp=STACK,bc=0,de=0,hl=0,tstates=0,writes=0,done=false;
  function word(){if(pc+2>code.length)throw Error('Truncated PUSH program');return code[pc++]|(code[pc++]<<8)}
  while(pc<code.length){const op=code[pc++];
   if(op===1){bc=word();tstates+=10}else if(op===17){de=word();tstates+=10}else if(op===33){hl=word();tstates+=10}else if(op===49){sp=word();tstates+=10}
   else if(op===197||op===213||op===229){const value=op===197?bc:op===213?de:hl;sp-=2;if(!((sp>=0x4000&&sp+1<0x5800)||(sp>=0x6000&&sp+1<0x7800)))throw Error('PUSH escaped display memory');m[sp]=value&255;m[sp+1]=value>>8;tstates+=11;writes+=2}
   else if(op===237){if(code[pc++]!==123)throw Error('Invalid SP restore');const address=word();if(address!==SAVED)throw Error('Unexpected saved SP');sp=m[address]|m[address+1]<<8;tstates+=20}
   else if(op===195){if(word()!==RETURN||pc!==code.length||sp!==STACK)throw Error('Invalid PUSH return');tstates+=10;done=true;break}
   else throw Error('Unsupported native PUSH opcode');
  }
  if(!done||writes!==3072)throw Error('Incomplete PUSH band');
  return {tstates,bytes:code.length,writes,stack:sp};
 }
 function preview(m,colors){
  const out=new Uint32Array(320*200);out.fill(0xff000000);
  for(let y=4;y<196;y++){const sy=y-4,at=((sy&192)<<5)|((sy&7)<<8)|((sy&56)<<2);
   for(let x=0;x<256;x++){const a=m[0x6000+at+(x>>3)],b=m[0x4000+at+(x>>3)],pen=(a>>6)*16+((b&(128>>(x&7)))?(a&7):8+((a>>3)&7)),rgb=colors[pen];out[y*320+x+32]=0xff000000|((rgb&255)<<16)|(rgb&0xff00)|((rgb>>16)&255)}
  }
  return new Uint8ClampedArray(out.buffer);
 }
 return {memory,execute,preview};
});
