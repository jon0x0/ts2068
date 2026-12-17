/* ZX8302 subset: frame IRQ, RTC, serial idle and IPC keyboard.
 * IPC protocol adapted from Josef Jelinek's QLRun, MIT licensed.
 * IPC sound parameters are forwarded to the TS2068 AY client. */
static uint32_t ipc_read, frame_cycles, rtc_cycles, rtc_seconds;
static uint8_t interrupts, interrupt_mask, ipc_received, ipc_wait;
static uint8_t ipc_reply[24], ipc_bits, ipc_sent, sound_left, row_pending, baud_pending;
static uint8_t key_rows[8], key_codes[7], key_mods[7], key_count;
static uint8_t sound_data[8],sound_on,sound_generation;
static uint32_t sound_started,guest_cycles;
static unsigned sound_active(void){
 unsigned duration=sound_data[4]|((unsigned)sound_data[5]<<8);
 return sound_on&&(!duration||(uint32_t)(guest_cycles-sound_started)<duration*540u);
}
static int last_key;
static uint32_t ipc_commands,key_reads;
static uint32_t gap_cycles;
static uint8_t mdv_control,mdv_selected,gap_active;
static void hw_reset(void) {
    ipc_read=frame_cycles=rtc_cycles=rtc_seconds=0;
    interrupts=interrupt_mask=ipc_bits=ipc_sent=sound_left=row_pending=baud_pending=0;
    ipc_received=ipc_wait=1;key_count=0;last_key=-1;
    ipc_commands=key_reads=0;
    guest_cycles=0;sound_on=sound_generation=0;sound_started=0;
    gap_cycles=0;mdv_control=mdv_selected=gap_active=0;
    for(unsigned i=0;i<8;i++) key_rows[i]=0;
#ifdef QL_STORAGE
    mdv_hw_reset();
#endif
}
static void keys_update(const uint8_t *rows,uint8_t mods) {
    for(unsigned code=0;code<64;code++) {
        unsigned row=7-code/8,bit=1u<<(code&7);
        if((rows[row]&bit) && !(key_rows[row]&bit) && key_count<7) {
            key_codes[key_count]=(uint8_t)code;key_mods[key_count++]=mods&7;
        }
    }
    for(unsigned i=0;i<8;i++) key_rows[i]=rows[i];
}
static unsigned key_held(void) {
    return last_key>=0 && (key_rows[7-(unsigned)last_key/8]&(1u<<(last_key&7)));
}
static unsigned append_bits(unsigned pos,unsigned value,unsigned count) {
    while(count--) {
        if(value&(1u<<count)) ipc_reply[pos>>3]|=(uint8_t)(128u>>(pos&7));
        pos++;
    }
    return pos;
}
static void begin_reply(unsigned bits) {ipc_bits=bits;ipc_sent=0;ipc_wait=0;}
static void ipc_write(uint8_t d) {
    if(!ipc_wait) {
        ipc_read=(ipc_reply[ipc_sent>>3]&(128u>>(ipc_sent&7)))?0xa58000u:0xa50000u;
        if(++ipc_sent>=ipc_bits) ipc_wait=1;
        return;
    }
    if((d&12)!=12) return;
    ipc_received=(uint8_t)((ipc_received<<1)|(d!=12));
    if(!(ipc_received&16)) return;
    unsigned cmd=ipc_received&15;ipc_received=1;
    ipc_commands++;
    if(sound_left) {
        unsigned i=16-sound_left;
        if(!(i&1))sound_data[i/2]=(uint8_t)(cmd<<4);else sound_data[i/2]|=cmd;
        if(!--sound_left){sound_on=1;sound_started=guest_cycles;sound_generation++;}
        return;
    }
    if(baud_pending) {baud_pending=0;return;}
    for(unsigned i=0;i<24;i++) ipc_reply[i]=0;
    if(row_pending) {row_pending=0;ipc_reply[0]=cmd<8?key_rows[cmd]:0;begin_reply(8);return;}
    switch(cmd) {
    case 1:ipc_reply[0]=((key_count||key_held())?1:0)|(sound_active()?2:0);begin_reply(8);break;
    case 8: {
        key_reads++;
        if(key_count) last_key=key_codes[key_count-1];
        unsigned p=append_bits(0,key_count|(key_held()?8:0),4);
        for(unsigned i=0;i<key_count;i++) {p=append_bits(p,key_mods[i],4);p=append_bits(p,key_codes[i],8);}
        key_count=0;begin_reply(p);break;
    }
    case 9:row_pending=1;break;
    case 10:sound_left=16;break;
    case 11:sound_on=0;sound_generation++;break;
    case 2:case 3:case 4:case 5:break;
    case 6:case 7:begin_reply(8);break;
    case 13:baud_pending=1;break;
    default:begin_reply(4);break;
    }
}
static uint8_t hw_read(uint32_t a) {
    if(a<0x18004u) return (uint8_t)(rtc_seconds>>((0x18003u-a)*8));
    if(a==0x18020u) {
        uint8_t v=(uint8_t)ipc_read;ipc_read>>=8;if(ipc_read==0xa5) ipc_read=0;
        return v|
#ifdef QL_STORAGE
         mdv_status();
#else
         (mdv_selected?8:0);
#endif /* empty microdrive gap, serial ready */
    }
#ifdef QL_STORAGE
    if(a==0x18022u||a==0x18023u)return mdv_track(a-0x18022u);
#endif
    if(a==0x18021u) return interrupts
#ifdef QL_STORAGE
      |(uint8_t)(((guest_cycles/(const uint32_t[]){195,391,781,1563,3125,6250,12500,50000}[md_tx&7])&1u)<<7)
#endif
      ;
    return 0;
}
static void hw_write(uint32_t a,uint8_t v) {
    if(a==0x18003u) ipc_write(v);
#ifdef QL_STORAGE
    if(a==0x18002u)md_tx=v;
    if(a==0x18022u)mdv_write(v);
    if(a==0x18020u)mdv_control_write(v);
#else
    if(a==0x18020u) {
        if((mdv_control&2) && !(v&2)) {
            uint8_t selected=(uint8_t)(((mdv_selected<<1)|(v&1))&3);
            if(selected!=mdv_selected) {mdv_selected=selected;gap_cycles=0;gap_active=0;}
        }
        mdv_control=v;
    }
#endif
    if(a==0x18021u) {interrupts&=(uint8_t)~(v&31);interrupt_mask=v&224;}
}
static void hw_tick(unsigned cycles) {
    guest_cycles+=cycles;
    frame_cycles+=cycles;rtc_cycles+=cycles;
#ifdef QL_STORAGE
    mdv_advance();
#else
    if(mdv_selected && !gap_active) {
        gap_cycles+=cycles;
        if(gap_cycles>=36000u) {gap_active=1;if(interrupt_mask&32) interrupts|=1;}
    }
#endif
    if(frame_cycles>=149760u) {frame_cycles-=149760u;interrupts|=8;}
    if(rtc_cycles>=7500000u) {rtc_cycles-=7500000u;rtc_seconds++;}
}
