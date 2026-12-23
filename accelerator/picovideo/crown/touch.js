/* Pointer input stays independent of keyboard state and supports multi-touch. */
class CrownTouch {
 constructor(){this.drag=null;this.held=new Map()}
 begin(id,x,y,size){
  if(this.drag)return false;
  this.drag={id,x,y,bits:0,dead:Math.max(10,Math.min(20,size*.035))};return true;
 }
 move(id,x,y){
  const d=this.drag;if(!d||d.id!==id)return;
  const dx=x-d.x,dy=y-d.y;
  d.bits=(dx < -d.dead?1:dx>d.dead?2:0)|(dy < -d.dead?4:dy>d.dead?8:0);
 }
 hold(id,bits){this.held.set(id,bits)}
 end(id){if(this.drag?.id===id)this.drag=null;this.held.delete(id)}
 clear(){this.drag=null;this.held.clear()}
 get bits(){let bits=this.drag?.bits||0;for(const held of this.held.values())bits|=held;return bits}
}
if(typeof module!=='undefined')module.exports=CrownTouch;
