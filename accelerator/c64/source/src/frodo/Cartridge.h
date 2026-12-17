#pragma once
/* EasyFlash mapping adapted from FRANK/Frodo Cartridge.cpp.
 * Frodo Copyright (C) Christian Bauer. GPL-2.0-or-later; see LICENSE.
 * Storage bank caching is the PicoCart platform adaptation. */
#include <stdint.h>
extern "C" int c64_cart_fill(unsigned,unsigned,unsigned,uint8_t*,unsigned);
class Cartridge {
public:
 bool notEXROM=true,notGAME=true;
 uint8_t type=255,bank=0,mode=0,initial_x=1,initial_g=1;
 uint16_t loaded[16],vic_bank=65535;
 uint8_t *pages[16];
 uint8_t io_ram[256];
 alignas(4) uint8_t cache[16384];
 void Reset(){bank=mode=0;vic_bank=65535;for(unsigned i=0;i<16;i++){loaded[i]=65535;pages[i]=nullptr;}for(unsigned i=0;i<256;i++)io_ram[i]=255;Update();}
 void Rebuild(){
  for(unsigned i=0;i<16;i++)pages[i]=nullptr;
  for(unsigned i=0;i<16;i++)if((loaded[i]>>4)==bank)pages[loaded[i]&15]=cache+i*1024;
 }
 void Clear(unsigned slot){
  if((loaded[slot]>>4)==bank)pages[loaded[slot]&15]=nullptr;
  loaded[slot]=65535;
 }
 void Update(){
  if(type==32){notEXROM=!(mode&2);notGAME=(mode&4)?!(mode&1):false;}
  else{notEXROM=initial_x;notGAME=initial_g;}
 }
 uint8_t Byte(unsigned side,unsigned address){
  unsigned index=side*8+(address>>10);
  if(pages[index])return pages[index][address&1023];
  unsigned page=address>>10,key=bank*16+index,slot=(key^(key>>4))&15;
  if(!notGAME&&notEXROM&&slot>=12)slot-=12;
  uint8_t *data=cache+slot*1024;
  if(loaded[slot]!=key){
   Clear(slot);
   if(slot>=12)vic_bank=65535;
   c64_cart_fill(bank,side,page*1024,data,1024);loaded[slot]=key;
  }
  pages[index]=data;
  return data[address&1023];
 }
 uint8_t *VICPage(){
  uint8_t *data=cache+12288;
  if(vic_bank!=bank){for(unsigned i=12;i<16;i++)Clear(i);c64_cart_fill(bank,1,4096,data,4096);vic_bank=bank;}
  return data;
 }
 uint8_t ReadROML(uint16_t a,uint8_t r,bool loram){return (!notGAME&&notEXROM)||(!notEXROM&&loram)?Byte(0,a):r;}
 uint8_t ReadROMH(uint16_t a,uint8_t r,uint8_t b,bool loram,bool hiram){
  if(!notGAME)return notEXROM||hiram?Byte(1,a):r;
  return loram?b:r;
 }
 uint8_t ReadIO1(uint16_t,uint8_t b){return b;}
 uint8_t ReadIO2(uint16_t a,uint8_t b){return type==32?io_ram[a&255]:b;}
 void WriteIO1(uint16_t a,uint8_t b){if(type==32){if(a&2){mode=b&0x87;Update();}else if(bank!=(b&63)){bank=b&63;Rebuild();}}}
 void WriteIO2(uint16_t a,uint8_t b){if(type==32)io_ram[a&255]=b;}
 void FF00Trigger(){}
};
