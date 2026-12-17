#include "sysdeps.h"
#include <new>
#include "fastcore.h"
#include "C64.h"
#include "CPUC64.h"
#include "VIC.h"
#include "CIA.h"
#include "SID.h"
#include "Display.h"
#include "CPU1541.h"
#include "IEC.h"
#include "Tape.h"
#include "Prefs.h"
const Prefs ThePrefs;
uint32_t cpu_reset_diag[3],ef_pc_diag[8];uint8_t ef_code_diag[128];
alignas(8) uint8_t frodo_scanline[384];
static C64 host;
static Display disp;
static Cartridge cart;
static IEC iec;
static Tape tape;
static MOS6502_1541 drive;
alignas(8) static uint8_t cpu_mem[sizeof(MOS6510)],vic_mem[sizeof(MOS6569)],cia1_mem[sizeof(MOS6526_1)],cia2_mem[sizeof(MOS6526_2)],sid_mem[sizeof(MOS6581)];
static MOS6510 *cpu;
static MOS6569 *vic;
static MOS6526_1 *cia1;
static MOS6526_2 *cia2;
static MOS6581 *sid;
alignas(8) static uint8_t renderer_pool[2048];
static size_t renderer_used;
void *operator new(size_t n){n=(n+7)&~7u;if(n>sizeof(renderer_pool)-renderer_used)__builtin_trap();void *p=renderer_pool+renderer_used;renderer_used+=n;memset(p,0,n);return p;}
void operator delete(void*) noexcept{} void operator delete(void*,size_t) noexcept{}
extern "C" void __cxa_pure_virtual(){__builtin_trap();}
extern "C" void sid_renderer_output(int16_t left,int16_t){c64_audio_sample(left);}
extern "C" void c64_store_vic_row(unsigned y,const uint8_t *pixels){
 uint8_t *p=machine.fb+y*160;for(unsigned x=0;x<160;x++){
   unsigned v=(pixels[x*2]&15)|((pixels[x*2+1]&15)<<4);
   if(p[x]!=v){p[x]=v;machine.dirty_rows[y]=1;machine.dirty_blocks[y]|=1u<<(x>>3);}
 }
}
extern "C" void fast_get_registers(){machine.cpu={cpu->GetA(),cpu->GetX(),cpu->GetY(),cpu->GetSP(),cpu->GetP(),cpu->GetPC()};}
extern "C" void fast_set_registers(){cpu->SetA(machine.cpu.A);cpu->SetX(machine.cpu.X);cpu->SetY(machine.cpu.Y);cpu->SetSP(machine.cpu.S);cpu->SetP(machine.cpu.P);cpu->SetPC(machine.cpu.PC);}
int C64::KernalTrap(MOS6510*){fast_get_registers();int result=c64_host_trap(machine.cpu.PC);fast_set_registers();return result;}
extern "C" void fast_init(){
 cart.Reset();
 renderer_used=0;memset(machine.ram,0,sizeof(machine.ram));memset(machine.color_ram,0,sizeof(machine.color_ram));memset(machine.fb,0,sizeof(machine.fb));
 cpu=new(cpu_mem) MOS6510(&host,machine.ram,machine.rom_basic,machine.rom_kernal,machine.rom_char,machine.color_ram);
 vic=new(vic_mem) MOS6569(&host,&disp,cpu,machine.ram,machine.rom_char,machine.color_ram);
 cia1=new(cia1_mem) MOS6526_1(cpu,vic);cia2=new(cia2_mem) MOS6526_2(cpu,vic,&drive);sid=new(sid_mem) MOS6581();
 cpu->SetChips(vic,sid,cia1,cia2,&cart,&iec,&tape);cia1->Reset();cia2->Reset();sid->Reset();cpu->Reset();
}
extern "C" void fast_reset(){fast_init();}
extern "C" void fast_cart_attach(unsigned type,unsigned exrom,unsigned game){cart.type=type;cart.initial_x=exrom;cart.initial_g=game;fast_reset();}
extern "C" void fast_cart_detach(){cart.type=255;cart.initial_x=cart.initial_g=1;fast_reset();}
extern "C" const uint8_t *c64_cart_vic(unsigned address){return !cart.notGAME&&cart.notEXROM&&(address&0x3000)==0x3000?cart.VICPage()+(address&0xfff):nullptr;}
extern "C" void fast_nmi(){cpu->AsyncNMI();}
extern "C" unsigned fast_border(){return vic->ReadRegister(0x20)&15;}
extern "C" unsigned fast_multicolor(){return (vic->ReadRegister(0x16)&0x10)&&((vic->ReadRegister(0x11)&0x50)==0x10);}
extern "C" void fast_sid_ay(uint8_t registers[14]){sid->AYFrame(registers);}
extern "C" void fast_keyboard(){
 for(unsigned row=0;row<8;row++){cia1->KeyMatrix[row]=~machine.kbd.scanout_column_masks[row];cia1->RevMatrix[row]=~machine.kbd.scanout_line_masks[row];}
}
extern "C" void fast_joystick(uint8_t port1,uint8_t port2){cia1->Joystick1=port1;cia1->Joystick2=port2;}
extern "C" unsigned fast_run(unsigned ticks){
 unsigned lines=ticks/63;if(!lines)lines=1;
 for(unsigned i=0;i<lines;i++){
   int cycles;unsigned flags=vic->EmulateLine(cycles);cia1->EmulateLine(63);cia2->EmulateLine(63);cpu->EmulateLine(cycles);sid->EmulateLine();
   if(flags&VIC_VBLANK){cia1->CountTOD();cia2->CountTOD();}
 }
 return lines*63;
}
