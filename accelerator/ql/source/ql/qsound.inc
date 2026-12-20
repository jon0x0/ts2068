/* Original QSound direct-register interface (750 kHz AY, QL E clock).
 * Bruce Lee checks the card signature, then drives the MC6821 itself.
 * This supplies no QSound extension-ROM commands or printer interface. */
static uint8_t qs_pia[4],qs_ddr[2],qs_regs[16],qs_index,qs_valid;
static uint8_t qs_select,qs_data,qs_active;
static uint32_t qs_envelope;
static const uint8_t qs_masks[16]={255,15,255,15,255,15,31,255,31,31,31,255,255,15,255,255};
static void qs_reset(void){
 for(unsigned i=0;i<4;i++)qs_pia[i]=0;
 for(unsigned i=0;i<16;i++)qs_regs[i]=0;
 qs_ddr[0]=qs_ddr[1]=qs_index=qs_valid=qs_select=qs_active=0;
 qs_data=255;qs_envelope=0;
}
static void qs_pins(void){
 unsigned select=qs_pia[2]&qs_ddr[1]&5;
 unsigned data=qs_pia[0]|(uint8_t)~qs_ddr[0];
 if(select==qs_select&&data==qs_data)return;
 qs_select=(uint8_t)select;qs_data=(uint8_t)data;
 if(select==5){qs_valid=!(data&240);if(qs_valid)qs_index=(uint8_t)data;}
 if(select==4&&qs_valid){
  qs_regs[qs_index]=(uint8_t)data&qs_masks[qs_index];qs_active=1;
  if(qs_index==13)qs_envelope++;
 }
}
static uint8_t qs_read(uint32_t a){
 /* QDOS scans expansion ROMs at boot. Supply a valid empty name and
  * harmless init routine, not just a signature followed by invalid pointers. */
 if(a<0xc2000u){
  static const uint8_t header[16]={0x4a,0xfb,0,1,0,0,0,12,0,0,0,0,0x70,0,0x4e,0x75};
  return a<0xc0010u?header[a-0xc0000u]:255;
 }
 unsigned r=a&3;
 if(r&1)return qs_pia[r];
 unsigned port=r/2;
 if(!(qs_pia[r+1]&4))return qs_ddr[port];
 unsigned pins=255;
 if(!r&&qs_select==1&&qs_valid)pins=qs_regs[qs_index];
 return (qs_pia[r]&qs_ddr[port])|(pins&(uint8_t)~qs_ddr[port]);
}
static void qs_write(uint32_t a,uint8_t v){
 if(a<0xc2000u)return;
 unsigned r=a&3;
 if(r&1)qs_pia[r]=v&63;
 else if(qs_pia[r+1]&4)qs_pia[r]=v;
 else qs_ddr[r/2]=v;
 qs_pins();
}
/* TS2068 clock / QSound clock = 1764750 / 750000 = 2353 / 1000.
 * Clamp periods beyond the physical chip's range; zero counts as one. */
static unsigned qs_period(unsigned p,unsigned max){
 unsigned scaled=((p?p:1)*2353u+500u)/1000u;
 return scaled>max?max:scaled;
}
