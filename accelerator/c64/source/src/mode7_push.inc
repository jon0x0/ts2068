/* Commit each four-cell group (both planes' bitmap + attributes) in one
 * executable page. No ARM/mailbox pause may expose a new mask with old colours. */
static int mode7_compile(ac_call *c){
 unsigned at=0,writes=0,regs[2]={65536,65536},replace=0,sp=65536;
 code[at++]=0xf3;
 while(cursor.row<384){
  unsigned cy=cursor.row/16,col=(cursor.row%16)*2,mask=0,count=0;
  if(!display.force&&!(mode7_rows&(1u<<cy))){cursor.row=(cy+1)*16;continue;}
  uint16_t values[18],dest[18];
  for(unsigned i=0;i<18;i++){
   unsigned plane=i/9,row=i%9,offset;
   if(!row){
    offset=plane*768+cy*32+col;values[i]=get16(attributes+offset);
    dest[i]=(plane?0x7800:0x5800)+cy*32+col;offset+=12288;
   }else{
    unsigned y=cy*8+row-1;
    offset=plane*6144+(y&192)*32+(y&7)*256+(y&56)*4+col;
    values[i]=get16(output+offset);dest[i]=(plane?0x6000:0x4000)+offset-plane*6144;
   }
   if(display.force||values[i]!=get16(previous+offset)){mask|=1u<<i;count++;}
  }
  if(!mask){cursor.row++;continue;}
  if(at+count*7+7>sizeof(code)||writes+count*2>2048)break;
  for(unsigned i=0;i<18;i++)if(mask&(1u<<i)){
   unsigned value=values[i],slot;
   if(sp!=dest[i]+2u){code[at++]=0x31;put16(code+at,dest[i]+2);at+=2;}
   if(regs[0]==value)slot=0;
   else if(regs[1]==value)slot=1;
   else{slot=replace;replace^=1;code[at++]=slot?0x21:0x01;put16(code+at,value);at+=2;regs[slot]=value;}
   code[at++]=slot?0xe5:0xc5;sp=dest[i];writes+=2;
  }
  cursor.row++;
 }
 code[at++]=0xed;code[at++]=0x7b;put16(code+at,saved_sp);at+=2;
 code[at++]=0xc3;put16(code+at,saved_sp+2);at+=2;
 int r=push_api->submit(push_api->base.context,code,at,saved_sp,&token);
 if(!r){cursor.done=cursor.row==384;c->palette[63]=cursor.done;}return r;
}
