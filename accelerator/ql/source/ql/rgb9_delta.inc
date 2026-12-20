/* Per-page source fingerprints share the inactive module display history.
 * Legacy row packets and 128-pixel tile packets retain separate validity.
 * One complete background row is refreshed per presentation in either mode. */
#ifndef QL_MODULE_PUSH
static uint8_t rgb9_history[12288];
#else
#define rgb9_history mp_previous
#endif
static uint8_t rgb9_refresh[2],rgb9_cache_kind;
static void rgb9_delta(ac_call *c,const uint8_t *p,unsigned tiles){
 unsigned page=p[tiles?6:5],top=p[2],policy=p[3],at=tiles?le16(p+4):p[4],count=0;
 unsigned shift=tiles?2:0,units=192u<<shift,width=tiles?128u:512u;
 unsigned used=64,loaded_row=256,last_column=4;
 uint8_t *last_header=0;
 if(rgb9_cache_kind!=tiles){rgb9_valid=0;rgb9_cache_kind=(uint8_t)tiles;}
 if(!at){
  resolve_view(&top,&policy);
  if(rgb9_control[page]!=display_control || rgb9_top[page]!=top || rgb9_policy[page]!=policy || p[tiles?7:6])rgb9_valid&=(uint8_t)~(1u<<page);
  rgb9_control[page]=display_control;rgb9_top[page]=(uint8_t)top;rgb9_policy[page]=(uint8_t)policy;
#ifdef QL_MODULE_PUSH
  mp_valid=0;
#endif
 }else{top=rgb9_top[page];policy=rgb9_policy[page];}
 audio_publish(c);
 for(;at<units;at++){
  unsigned y=at>>shift,column=at&((1u<<shift)-1),bytes=128u>>shift;
  unsigned sy=!policy?top+y:policy==2?(y*4u+2u)/3u:y*4u/3u;
  const uint8_t *src=ram+((display_control&128u)?32768u:0u)+sy*128u+column*bytes;
  uint32_t hash[2]={2166136261u,0x9e3779b9u};
  for(unsigned i=0;i<bytes;i++){hash[0]=(hash[0]^src[i])*16777619u;hash[1]=(hash[1]<<5)|(hash[1]>>27);hash[1]+=src[i]+i;}
  uint8_t *previous=rgb9_history+(page*units+at)*8u;
  unsigned changed=!(rgb9_valid&(1u<<page)) || y==rgb9_refresh[page];
  for(unsigned i=0;i<8&&!changed;i++)if(previous[i]!=((uint8_t*)hash)[i])changed=1;
  if(!changed)continue;
  unsigned join=tiles&&count&&loaded_row==y&&last_column+1==column;
  if(used+width+(join?0u:tiles?2u:1u)>12288u)break;
  api->copy(previous,hash,8);
  uint8_t *out=c->frame+used;
  if(join)*last_header+=4;
  else{
   *out++=(uint8_t)y;
   if(tiles){last_header=out;*out++=(uint8_t)column;}
   used+=tiles?2u:1u;count++;
  }
  if(loaded_row!=y){display_row(pixels7,y,top,policy);loaded_row=y;}
  static const uint8_t rgb[8]={0,3,28,31,224,227,252,255};
  for(unsigned x=0;x<width;x++)out[x]=rgb[pixels7[column*width+x]];
  used+=width;last_column=column;
 }
 c->frame[0]='Q';c->frame[1]='9';c->frame[2]=(uint8_t)(tiles?'T':'D');c->frame[3]='1';
 c->frame[4]=(uint8_t)count;c->frame[5]=(uint8_t)at;
 if(tiles){c->frame[6]=(uint8_t)(at>>8);c->frame[7]=(uint8_t)(at==units);}
 else c->frame[6]=(uint8_t)(at==units);
 if(at==units){rgb9_valid|=(uint8_t)(1u<<page);if(++rgb9_refresh[page]==192)rgb9_refresh[page]=0;}
}
