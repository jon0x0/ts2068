/* Direct view dragging and an independent low-gain movement joystick. */
class CrownTouch {
 constructor(){this.drag=null;this.pad=null;this.held=new Map();this.look=0;this.pitch=0}
 begin(id,x,y,width){
  if(this.drag)return false;
  this.drag={id,x,y,scale:Math.max(24,width*.10),vertical:160/width};return true;
 }
 move(id,x,y){
  const d=this.drag;if(!d||d.id!==id)return;
  this.look-=(x-d.x)/d.scale;this.pitch+=(y-d.y)*d.vertical;d.x=x;d.y=y;
 }
 consumeLook(){const look=this.look,pitch=Math.trunc(this.pitch);this.look=0;this.pitch-=pitch;return {look,pitch}}
 beginPad(id,x,y,radius){if(this.pad)return false;this.pad={id,x,y,radius,turn:0,walk:0};return true}
 movePad(id,x,y){
  const p=this.pad;if(!p||p.id!==id)return;
  const dx=x-p.x,dy=y-p.y,length=Math.hypot(dx,dy),dead=p.radius*.30;
  const gain=length<=dead?0:(Math.min(length,p.radius)-dead)/(p.radius-dead);
  p.turn=length?dx/length*gain:0;p.walk=length?-dy/length*gain:0;
 }
 hold(id,bits){this.held.set(id,bits)}
 end(id){if(this.drag?.id===id)this.drag=null;if(this.pad?.id===id)this.pad=null;this.held.delete(id)}
 clear(){this.drag=null;this.pad=null;this.held.clear();this.look=this.pitch=0}
 get turn(){return this.pad?.turn||0}
 get walk(){return this.pad?.walk||0}
 get bits(){let bits=0;for(const held of this.held.values())bits|=held;return bits}
}
if(typeof module!=='undefined')module.exports=CrownTouch;
