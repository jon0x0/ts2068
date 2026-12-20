/* Firmware-owned dirty maps: two physical pages, two 32 KiB QL screens.
 * A bit represents one QL word (eight expanded output pixels). */
static uint8_t AjVideoDirty[8192],AjVideoValid,AjVideoBusy,AjVideoPending,AjVideoPage;
static uint8_t AjVideoTop[2],AjVideoPolicy[2],AjVideoControl[2];
static uint16_t AjVideoBegin,AjVideoEnd;
static M68kCpu *AjVideoOwner;
static void AjVideoReset(void){AjVideoOwner=0;AjVideoValid=AjVideoBusy=AjVideoPending=0;}
static inline void AjVideoWord(unsigned word){
 if(word<32768){unsigned at=word>>3,bit=1u<<(word&7);AjVideoDirty[at]|=bit;AjVideoDirty[4096+at]|=bit;}
}
void m68k_video_mark(M68kCpu *c,unsigned word){if(AjVideoOwner==c)AjVideoWord(word);}
static unsigned AjVideoSource(unsigned page,unsigned cursor){
 unsigned y=cursor>>6,p=AjVideoPolicy[page];
 unsigned sy=!p?AjVideoTop[page]+y:p==2?(y*4+2)/3:y*4/3;
 return ((AjVideoControl[page]&128)?16384:0)+sy*64+(cursor&63);
}
static unsigned AjVideoHas(unsigned page,unsigned word){return !!(AjVideoDirty[page*4096+(word>>3)]&(1u<<(word&7)));}
static void AjVideoAcknowledge(void){
 unsigned at=AjVideoBegin;
 while(at<AjVideoEnd){
  unsigned word=AjVideoSource(AjVideoPage,at),index=AjVideoPage*4096+(word>>3);
  if(!(at&7)&&AjVideoEnd-at>=8){AjVideoDirty[index]=0;at+=8;}
  else{AjVideoDirty[index]&=(uint8_t)~(1u<<(word&7));at++;}
 }
 AjVideoPending=0;
}
int m68k_video_spans(M68kCpu *c,const aj_video_request *q){
 if(!q){AjVideoReset();return 0;}
 if(q->size!=sizeof(*q)||q->page>1||q->top>64||q->policy>2||q->cursor>12288||!q->frame||!q->pixels||!q->row||q->frame_bytes<75||q->frame_bytes>12288)return -1;
 unsigned page=q->page;
 if(q->cursor){
  if(AjVideoOwner!=c||!AjVideoBusy||!AjVideoPending||AjVideoPage!=page||AjVideoEnd!=q->cursor||AjVideoTop[page]!=q->top||AjVideoPolicy[page]!=q->policy||AjVideoControl[page]!=q->control)return -1;
  AjVideoAcknowledge();
 }else{
  if(AjVideoOwner!=c){AjVideoReset();AjVideoOwner=c;for(unsigned i=0;i<8192;i++)AjVideoDirty[i]=255;}
  /* Restarting an abandoned batch never acknowledges its dirty bits. */
  AjVideoPending=0;AjVideoBusy=1;
  if(!(AjVideoValid&(1u<<page))||q->force||AjVideoTop[page]!=q->top||AjVideoPolicy[page]!=q->policy||AjVideoControl[page]!=q->control){
   for(unsigned i=0;i<4096;i++)AjVideoDirty[page*4096+i]=255;
   AjVideoValid&=(uint8_t)~(1u<<page);
  }
  AjVideoTop[page]=q->top;AjVideoPolicy[page]=q->policy;AjVideoControl[page]=q->control;
 }
 unsigned cursor=q->cursor,used=64,count=0,decoded=256;
 while(cursor<12288){
  unsigned y=cursor>>6,col=cursor&63,word=AjVideoSource(page,cursor);
  if(!(col&7)&&!AjVideoDirty[page*4096+(word>>3)]){cursor+=8;continue;}
  if(!AjVideoHas(page,word)){cursor++;continue;}
  if(q->frame_bytes-used<11)break;
  unsigned maximum=(q->frame_bytes-used-3)/8,words=0;
  while(words<maximum&&col+words<64&&AjVideoHas(page,word+words))words++;
  uint8_t *out=q->frame+used;*out++=(uint8_t)y;
  if(!(col&15)&&!(words&15)){*out++=(uint8_t)(128|(col>>4)|(((words>>4)-1)<<2));used+=2;}
  else{*out++=(uint8_t)col;*out++=(uint8_t)words;used+=3;}
  if(decoded!=y){unsigned sy=word/64&255;q->row(q->pixels,sy,0);decoded=y;}
  static const uint8_t rgb[8]={0,3,28,31,224,227,252,255};
  for(unsigned x=0;x<words*8;x++)out[x]=rgb[q->pixels[col*8+x]];
  used+=words*8;cursor+=words;count++;
 }
 uint8_t *out=q->frame;out[0]='Q';out[1]='9';out[2]='S';out[3]='1';
 out[4]=(uint8_t)count;out[5]=(uint8_t)(count>>8);out[6]=(uint8_t)cursor;out[7]=(uint8_t)(cursor>>8);out[8]=(uint8_t)(cursor==12288);
 AjVideoPage=(uint8_t)page;AjVideoBegin=q->cursor;AjVideoEnd=(uint16_t)cursor;AjVideoPending=1;
 return 0;
}
int m68k_video_ack(M68kCpu *c,unsigned page){
 if(AjVideoOwner!=c||!AjVideoBusy||!AjVideoPending||page!=AjVideoPage||AjVideoEnd!=12288)return -1;
 AjVideoAcknowledge();AjVideoValid|=(uint8_t)(1u<<page);AjVideoBusy=0;return 0;
}
