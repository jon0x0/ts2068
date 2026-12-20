static uint8_t span_busy;
static int span_output(ac_call *c,const uint8_t *p){
 unsigned top=p[2],policy=p[3],page=p[6];
 if(!le16(p+4)){
  resolve_view(&top,&policy);rgb9_top[page]=(uint8_t)top;rgb9_policy[page]=(uint8_t)policy;
#ifdef QL_MODULE_PUSH
  mp_valid=0;
#endif
 }else{top=rgb9_top[page];policy=rgb9_policy[page];}
 aj_video_request request={sizeof(request),(uint8_t)top,(uint8_t)policy,display_control,(uint8_t)page,(uint16_t)le16(p+4),p[7],c->frame,c->frame_bytes,pixels7,row};
 if(m68k_video_spans(&cpu,&request))return -1;
 span_busy=1;audio_publish(c);return 0;
}
