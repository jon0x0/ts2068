/* Logical PicoCart producer -> real PicoVideo PVA1 register/link receiver.
 * Rules run in host Python; only the optional video backend executes ARM. */
class CrownSplit {
 constructor(send){this.send=send;this.sequence=0;this.session=0;this.frame=0;this.previous=null;this.room=0;this.totals={packets:0,bytes:0,pushBytes:0,tstates:0,frames:0,roomUploads:0}}
 static checksum(bytes){let h=2166136261;for(const b of bytes)h=Math.imul(h^b,16777619)>>>0;return h}
 static packet(payload,session,sequence,op=41){
  const bytes=new Uint8Array(24+payload.length),v=new DataView(bytes.buffer);bytes.set([80,86,65,49]);
  v.setUint16(4,bytes.length,true);v.setUint16(6,op,true);v.setUint32(8,session,true);v.setUint32(12,sequence,true);
  v.setUint32(16,CrownSplit.checksum(payload),true);bytes.set(payload,24);return bytes;
 }
 async request(payload,op=41){
  const query=op===1,packet=CrownSplit.packet(payload,query?0:this.session,query?0:++this.sequence,op);
  const response=await this.send(packet),reply=response.reply,v=new DataView(reply.buffer,reply.byteOffset,reply.byteLength);
  if(reply.length<16||v.getUint32(0,true)!==0x31525650||v.getUint16(4,true)!==reply.length||v.getUint16(6,true))throw Error('Split-link request rejected');
  if(!query&&(v.getUint32(8,true)!==this.sequence||v.getUint32(12,true)!==this.session))throw Error('Split-link acknowledgement mismatch');
  if(query){this.session=v.getUint32(12,true);this.sequence=v.getUint32(72,true)}
  this.totals.packets++;this.totals.bytes+=packet.length+reply.length;
  this.totals.pushBytes+=response.pushBytes;this.totals.tstates+=247+packet.length*19;
  return reply;
 }
 message(kind,room,frame,base,body){
  const p=new Uint8Array(20+body.length),v=new DataView(p.buffer);p.set([67,82,83,49]);
  v.setUint16(4,kind,true);v.setUint32(8,room,true);v.setUint32(12,frame,true);v.setUint32(16,base,true);p.set(body,20);return p;
 }
 async update(grid,state){
  const before={...this.totals};if(!this.session)await this.request(new Uint8Array(),1);
  const different=!this.previousGrid||grid.some((n,i)=>n!==this.previousGrid[i]);
  const room=different?((this.room+1)>>>0||1):this.room;
  if(different){await this.request(this.message(1,room,0,0,grid));this.room=room;this.previousGrid=grid.slice();this.previous=null;this.totals.roomUploads++}
  const frame=++this.frame;let body,kind,base=0;
  if(!this.previous){body=new Uint8Array(state.length*4);const v=new DataView(body.buffer);state.forEach((n,i)=>v.setInt32(i*4,n,true));kind=2}
  else{
   const changed=[];state.forEach((n,i)=>{if(n!==this.previous[i])changed.push(i)});
   body=new Uint8Array(16+changed.length*4);const v=new DataView(body.buffer);
   changed.forEach((i,j)=>{body[i>>3]|=1<<(i&7);v.setInt32(16+j*4,state[i],true)});kind=3;base=frame-1;
  }
  await this.request(this.message(kind,room,frame,base,body));this.previous=state.slice();this.totals.frames++;
  return {wireBytes:this.totals.bytes-before.bytes,packets:this.totals.packets-before.packets,
   pushBytes:this.totals.pushBytes-before.pushBytes,tstates:this.totals.tstates-before.tstates,kind,
   linkMs:(this.totals.bytes-before.bytes)/100,assumedBytesPerSecond:100000};
 }
}
if(typeof module!=='undefined')module.exports=CrownSplit;
