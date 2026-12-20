/* Generated from ajtaji's MIT core; see third_party/ajtaji68k/LICENSE. */
#include "ajtaji_compat.h"
static M68kCpu *active;
static uintptr_t AjRamBase;
static inline __attribute__((always_inline)) void AjPokeA(uintptr_t,uint8_t);
static inline __attribute__((always_inline)) void AjPokeU(uintptr_t,uint16_t);
#define AjInstructionCount (active->core.AjInstructionCount)
#define AjInstructionLimit (active->core.AjInstructionLimit)
#ifdef QL_68008_BUS
static inline __attribute__((always_inline)) intptr_t AjPeekA(uintptr_t);
 #define PeekA(a) AjPeekA((uintptr_t)(a))
#define PeekB(a) ((intptr_t)(int8_t)AjPeekA((uintptr_t)(a)))
#else
#define PeekA(a) ((intptr_t)*(uint8_t*)(uintptr_t)(a))
#define PeekB(a) ((intptr_t)*(int8_t*)(uintptr_t)(a))

#endif
#ifdef QL_68008_BUS
static uintptr_t AjRomBase;
static inline __attribute__((always_inline)) intptr_t AjPeekU(uintptr_t);
 #define PeekU(a) AjPeekU((uintptr_t)(a))
#else
#define PeekU(a) ((intptr_t)*(uint16_t*)(uintptr_t)(a))
#endif
#define PeekW(a) ((intptr_t)(int16_t)PeekU(a))
#define PokeA(a,v) AjPokeA((uintptr_t)(a),(uint8_t)(v))
#define PokeU(a,v) AjPokeU((uintptr_t)(a),(uint16_t)(v))
#define Bool(a) (!!(a))
#define Abs(a) ((a)<0?-(a):(a))
static intptr_t M68kHookRd8(intptr_t a);
static intptr_t M68kHookRd16(intptr_t a);
static void M68kHookWr8(intptr_t a,intptr_t v);
static void M68kHookWr16(intptr_t a,intptr_t v);
static void M68kResetHook(void);
static intptr_t M68kRd8(intptr_t a);
static intptr_t M68kRd16(intptr_t a);
static intptr_t M68kRd32(intptr_t a);
static void M68kWr8(intptr_t a,intptr_t v);
static void M68kWr16(intptr_t a,intptr_t v);
static void M68kWr32(intptr_t a,intptr_t v);
static intptr_t M68kGetSR(void);
static void M68kSetCCR(intptr_t v);
static void M68kSetSuper(intptr_t s);
static void M68kSetSR(intptr_t v);
static intptr_t M68kGetPC(void);
static void M68kSetPC(intptr_t pc);
static intptr_t M68kGetUSP(void);
static intptr_t M68kGetSSP(void);
static void M68kSetUSP(intptr_t v);
static void M68kSetSSP(intptr_t v);
static void M68kMapRam(intptr_t addr,intptr_t bytes,intptr_t host);
static void M68kMapRom(intptr_t addr,intptr_t bytes,intptr_t host);
static void M68kMapHook(intptr_t addr,intptr_t bytes);
static void M68kPushFrame(intptr_t sr,intptr_t pc);
static void M68kException(intptr_t vec,intptr_t pc);
static void M68kInterrupt(intptr_t lv);
static void M68kAddressError(intptr_t addr,intptr_t pc,intptr_t code);
static void M68kReset(void);
static void M68kSetIpl(intptr_t lv);
static intptr_t M68kEvents(void);
static void M68kRemap(void);
static intptr_t M68kDivU(intptr_t rg,intptr_t v);
static intptr_t M68kDivS(intptr_t rg,intptr_t v);
static void M68kInitCyc(void);
static intptr_t M68kRun(intptr_t n);
#define M68K_ASM_TAIL 0
#define M68K_PAGES 256
#define M68K_RAM 0
#define M68K_ROM 1
#define M68K_HOOK 2
#define Reg ((int32_t*)active->d_regs)
#define PageR (active->core.PageR)
#define PageW (active->core.PageW)
#define PageK (active->core.PageK)
#define Buf (active->core.Buf)
#define EaCtlCyc (active->core.EaCtlCyc)
#define PIP (active->core.PIP)
#define PEnd (active->core.PEnd)
#define CLeft (active->core.CLeft)
#define FZ (active->core.FZ)
#define FN (active->core.FN)
#define FC (active->core.FC)
#define FV (active->core.FV)
#define FX (active->core.FX)
#define PBase (active->core.PBase)
#define PStart (active->core.PStart)
#define Budget (active->core.Budget)
#define SrHi (active->core.SrHi)
#define USP (active->core.USP)
#define SSP (active->core.SSP)
#define IplLine (active->core.IplLine)
#define Stopped (active->core.Stopped)
#define Halted (active->core.Halted)
#define TracePend (active->core.TracePend)
#define Ready (active->core.Ready)
#define InitIndex (active->core.InitIndex)
#define AErr (active->core.AErr)
#define AeAddr (active->core.AeAddr)
#define AePc (active->core.AePc)
#define AeCode (active->core.AeCode)
#define AeBack (active->core.AeBack)
#define ExcPc (active->core.ExcPc)
#define ExcVec (active->core.ExcVec)
#define ExcCyc (active->core.ExcCyc)
#define M68kFetching (active->core.M68kFetching)
#define M68kCycles (active->core.M68kCycles)
#define M68kLastVec (active->core.M68kLastVec)
#define M68kExceptions (active->core.M68kExceptions)
static intptr_t M68kRd8(intptr_t a) {
intptr_t p=0;
p=(((intptr_t)a>>12)&255);
if((PageK[p]==M68K_HOOK)){
return (M68kHookRd8((a&1048575))&255);
}
return PeekA((PageR[p]+((a&1048575)^1)));
}
static intptr_t M68kRd16(intptr_t a) {
intptr_t p=0;
if((a&1)){
AErr=1;
AeBack=4;
AeCode=16;
return 0;
}
p=(((intptr_t)a>>12)&255);
if((PageK[p]==M68K_HOOK)){
return (M68kHookRd16((a&1048575))&65535);
}
return PeekU((PageR[p]+(a&1048575)));
}
static intptr_t M68kRd32(intptr_t a) {
intptr_t h=0;
if((a&1)){
AErr=1;
AeBack=8;
AeCode=16;
return 0;
}
h=M68kRd16(a);
return (((intptr_t)((uintptr_t)h<<16))|M68kRd16((a+2)));
}
static void M68kWr8(intptr_t a,intptr_t v) {
intptr_t p=0;
p=(((intptr_t)a>>12)&255);
if((PageK[p]==M68K_RAM)){
PokeA((PageW[p]+((a&1048575)^1)),v);
}else{
M68kHookWr8((a&1048575),(v&255));
}
}
static void M68kWr16(intptr_t a,intptr_t v) {
intptr_t p=0;
if((a&1)){
AErr=1;
AeBack=4;
AeCode=0;
return;
}
p=(((intptr_t)a>>12)&255);
if((PageK[p]==M68K_RAM)){
PokeU((PageW[p]+(a&1048575)),v);
}else{
M68kHookWr16((a&1048575),(v&65535));
}
}
static void M68kWr32(intptr_t a,intptr_t v) {
if((a&1)){
AErr=1;
AeBack=8;
AeCode=0;
return;
}
M68kWr16(a,((intptr_t)v>>16));
M68kWr16((a+2),v);
}
static intptr_t M68kGetSR(void) {
intptr_t f=0;
f=SrHi;
if((FX<0)){
f=(f|16);
}
if((FN<0)){
f=(f|8);
}
if((FZ==0)){
f=(f|4);
}
if((FV<0)){
f=(f|2);
}
if((FC<0)){
f=(f|1);
}
return f;
}
static void M68kSetCCR(intptr_t v) {
FX=((intptr_t)((uintptr_t)(((intptr_t)v>>4)&1)<<31));
FN=((intptr_t)((uintptr_t)(((intptr_t)v>>3)&1)<<31));
FZ=((((intptr_t)v>>2)&1)^1);
FV=((intptr_t)((uintptr_t)(((intptr_t)v>>1)&1)<<31));
FC=((intptr_t)((uintptr_t)(v&1)<<31));
}
static void M68kSetSuper(intptr_t s) {
if(s){
if(((SrHi&8192)==0)){
USP=Reg[15];
Reg[15]=SSP;
SrHi=(SrHi|8192);
}
}else{
if((SrHi&8192)){
SSP=Reg[15];
Reg[15]=USP;
SrHi=((SrHi&42752)&(~8192));
}
}
}
static void M68kSetSR(intptr_t v) {
M68kSetCCR(v);
M68kSetSuper((v&8192));
SrHi=(v&42752);
PEnd=0;
}
static intptr_t M68kGetPC(void) {
return ((PIP-PBase)&UINT32_C(4294967295));
}
static void M68kSetPC(intptr_t pc) {
PBase=0;
PIP=(pc&UINT32_C(4294967295));
PEnd=0;
}
static intptr_t M68kGetUSP(void) {
if((SrHi&8192)){
return USP;
}
return Reg[15];
}
static intptr_t M68kGetSSP(void) {
if((SrHi&8192)){
return Reg[15];
}
return SSP;
}
static void M68kSetUSP(intptr_t v) {
if((SrHi&8192)){
USP=v;
}else{
Reg[15]=v;
}
}
static void M68kSetSSP(intptr_t v) {
if((SrHi&8192)){
Reg[15]=v;
}else{
SSP=v;
}
}
static void M68kMapRam(intptr_t addr,intptr_t bytes,intptr_t host) {
intptr_t p=0;
for(p=(((intptr_t)addr>>12)&255);p<=(((intptr_t)((addr+bytes)-1)>>12)&255);p+=1){
PageK[p]=M68K_RAM;
PageR[p]=(host-addr);
PageW[p]=PageR[p];
}
PEnd=0;
}
static void M68kMapRom(intptr_t addr,intptr_t bytes,intptr_t host) {
intptr_t p=0;
for(p=(((intptr_t)addr>>12)&255);p<=(((intptr_t)((addr+bytes)-1)>>12)&255);p+=1){
PageK[p]=M68K_ROM;
PageR[p]=(host-addr);
PageW[p]=0;
}
PEnd=0;
}
static void M68kMapHook(intptr_t addr,intptr_t bytes) {
intptr_t p=0;
for(p=(((intptr_t)addr>>12)&255);p<=(((intptr_t)((addr+bytes)-1)>>12)&255);p+=1){
PageK[p]=M68K_HOOK;
PageR[p]=0;
PageW[p]=0;
}
PEnd=0;
}
static void M68kPushFrame(intptr_t sr,intptr_t pc) {
intptr_t sp=0;
sp=(Reg[15]-6);
Reg[15]=sp;
if((sp&1)){
Halted=1;
return;
}
M68kWr16((sp+4),pc);
M68kWr16(sp,sr);
M68kWr16((sp+2),((intptr_t)pc>>16));
}
static void M68kException(intptr_t vec,intptr_t pc) {
intptr_t sr=0;
M68kLastVec=vec;
M68kExceptions=(M68kExceptions+1);
sr=M68kGetSR();
M68kSetSuper(1);
SrHi=(SrHi&(~32768));
TracePend=0;
M68kPushFrame(sr,pc);
pc=M68kRd32(((intptr_t)((uintptr_t)vec<<2)));
PBase=0;
PIP=(pc&UINT32_C(4294967295));
PEnd=0;
}
static void M68kInterrupt(intptr_t lv) {
intptr_t sr=0;
intptr_t pc=0;
M68kLastVec=(24+lv);
M68kExceptions=(M68kExceptions+1);
sr=M68kGetSR();
M68kSetSuper(1);
SrHi=((SrHi&(~34560))|((intptr_t)((uintptr_t)lv<<8)));
TracePend=0;
Stopped=0;
M68kPushFrame(sr,((PIP-PBase)&UINT32_C(4294967295)));
pc=M68kRd32(((intptr_t)((uintptr_t)(24+lv)<<2)));
PBase=0;
PIP=(pc&UINT32_C(4294967295));
PEnd=0;
CLeft=(CLeft-44);
}
static void M68kAddressError(intptr_t addr,intptr_t pc,intptr_t code) {
intptr_t sr=0;
intptr_t sp=0;
M68kLastVec=3;
M68kExceptions=(M68kExceptions+1);
AErr=0;
sr=M68kGetSR();
M68kSetSuper(1);
SrHi=(SrHi&(~32768));
TracePend=0;
sp=(Reg[15]-14);
Reg[15]=sp;
if((sp&1)){
Halted=1;
return;
}
M68kWr16((sp+12),pc);
M68kWr16((sp+8),sr);
M68kWr16((sp+10),((intptr_t)pc>>16));
M68kWr16((sp+6),((intptr_t)code>>16));
M68kWr16((sp+4),addr);
M68kWr16(sp,code);
M68kWr16((sp+2),((intptr_t)addr>>16));
pc=M68kRd32(((intptr_t)((uintptr_t)3<<2)));
PBase=0;
PIP=(pc&UINT32_C(4294967295));
PEnd=0;
}
static void M68kReset(void) {
intptr_t pc=0;
SrHi=9984;
M68kSetCCR(0);
Reg[15]=M68kRd32(0);
SSP=Reg[15];
Stopped=0;
Halted=0;
TracePend=0;
AErr=0;
pc=M68kRd32(((intptr_t)((uintptr_t)1<<2)));
PBase=0;
PIP=(pc&UINT32_C(4294967295));
PEnd=0;
}
static void M68kSetIpl(intptr_t lv) {
IplLine=lv;
PEnd=0;
}
static intptr_t M68kEvents(void) {
if(TracePend){
TracePend=0;
M68kException(9,((PIP-PBase)&UINT32_C(4294967295)));
CLeft=(CLeft-34);
}
if(((IplLine>(((intptr_t)SrHi>>8)&7))||(IplLine==7))){
if((IplLine>(((intptr_t)SrHi>>8)&7))){
M68kInterrupt(IplLine);
}
}
if((Stopped||Halted)){
return 0;
}
return 1;
}
static void M68kRemap(void) {
intptr_t pc=0;
intptr_t t=0;
intptr_t i=0;
pc=((PIP-PBase)&UINT32_C(4294967295));
t=PageR[(((intptr_t)pc>>12)&255)];
if(((t!=0)&&((pc&4095)<4087))){
PStart=(t+(pc&1044480));
PIP=(t+(pc&1048575));
PBase=(PIP-pc);
PEnd=(PStart+4088);
}else{
M68kFetching=1;
for(i=0;i<=4;i+=1){
Buf[i]=M68kRd16((pc+(i*2)));
}
M68kFetching=0;
AErr=0;
PIP=((intptr_t)&Buf[0]);
PBase=(PIP-pc);
PStart=PIP;
PEnd=(PIP+1);
}
}
static intptr_t M68kDivU(intptr_t rg,intptr_t v) {
int64_t a=0;
int64_t q=0;
int64_t r=0;
int64_t h=0;
intptr_t i=0;
intptr_t mc=0;
a=(Reg[rg]&UINT32_C(4294967295));
v=(v&65535);
if((v==0)){
FN=((intptr_t)((uintptr_t)(((intptr_t)a>>31)&1)<<31));
FZ=(((intptr_t)a>>16)&65535);
FV=0;
FC=0;
return 1;
}
if(((((intptr_t)a>>16)&65535)>=v)){
FV=((intptr_t)((uintptr_t)1<<31));
FN=((intptr_t)((uintptr_t)1<<31));
FZ=1;
FC=0;
CLeft=(CLeft-10);
return 0;
}
q=(a/v);
r=(a-(q*v));
Reg[rg]=(((intptr_t)((uintptr_t)r<<16))|q);
FN=((intptr_t)((uintptr_t)(((intptr_t)q>>15)&1)<<31));
FZ=q;
FV=0;
FC=0;
mc=38;
h=((intptr_t)((uintptr_t)v<<16));
for(i=0;i<=14;i+=1){
if((a&((intptr_t)UINT64_C(2147483648)))){
a=((((intptr_t)((uintptr_t)a<<1))-h)&UINT32_C(4294967295));
}else{
a=(((intptr_t)((uintptr_t)a<<1))&UINT32_C(4294967295));
if((a>=h)){
a=(a-h);
mc=(mc+1);
}else{
mc=(mc+2);
}
}
}
CLeft=(CLeft-(mc*2));
return 0;
}
static intptr_t M68kDivS(intptr_t rg,intptr_t v) {
int64_t a=0;
int64_t d=0;
int64_t q=0;
int64_t r=0;
intptr_t aq=0;
intptr_t i=0;
intptr_t mc=0;
a=Reg[rg];
d=((intptr_t)((intptr_t)((uintptr_t)v<<16))>>16);
if((d==0)){
FN=0;
FZ=0;
FV=0;
FC=0;
return 1;
}
mc=6;
if((a<0)){
mc=7;
}
q=Abs(a);
r=Abs(d);
if((((intptr_t)q>>16)>=r)){
FV=((intptr_t)((uintptr_t)1<<31));
FN=((intptr_t)((uintptr_t)1<<31));
FZ=1;
FC=0;
CLeft=(CLeft-((mc+2)*2));
return 0;
}
aq=(q/r);
mc=(mc+55);
if((d>=0)){
if((a<0)){
mc=(mc+1);
}else{
mc=(mc-1);
}
}
for(i=0;i<=14;i+=1){
if(((aq&32768)==0)){
mc=(mc+1);
}
aq=((intptr_t)((uintptr_t)aq<<1));
}
CLeft=(CLeft-(mc*2));
q=(a/d);
r=(a-(q*d));
if(((q>32767)||(q<(-32768)))){
FV=((intptr_t)((uintptr_t)1<<31));
FN=((intptr_t)((uintptr_t)1<<31));
FZ=1;
FC=0;
return 0;
}
Reg[rg]=(((intptr_t)((uintptr_t)(r&65535)<<16))|(q&65535));
FN=((intptr_t)((uintptr_t)(((intptr_t)q>>15)&1)<<31));
FZ=(q&65535);
FV=0;
FC=0;
return 0;
}
static void M68kInitCyc(void) {
EaCtlCyc[16]=4;
EaCtlCyc[17]=4;
EaCtlCyc[18]=4;
EaCtlCyc[19]=4;
EaCtlCyc[20]=4;
EaCtlCyc[21]=4;
EaCtlCyc[22]=4;
EaCtlCyc[23]=4;
EaCtlCyc[40]=8;
EaCtlCyc[41]=8;
EaCtlCyc[42]=8;
EaCtlCyc[43]=8;
EaCtlCyc[44]=8;
EaCtlCyc[45]=8;
EaCtlCyc[46]=8;
EaCtlCyc[47]=8;
EaCtlCyc[48]=12;
EaCtlCyc[49]=12;
EaCtlCyc[50]=12;
EaCtlCyc[51]=12;
EaCtlCyc[52]=12;
EaCtlCyc[53]=12;
EaCtlCyc[54]=12;
EaCtlCyc[55]=12;
EaCtlCyc[56]=8;
EaCtlCyc[57]=12;
EaCtlCyc[58]=8;
EaCtlCyc[59]=12;
EaCtlCyc[80]=12;
EaCtlCyc[81]=12;
EaCtlCyc[82]=12;
EaCtlCyc[83]=12;
EaCtlCyc[84]=12;
EaCtlCyc[85]=12;
EaCtlCyc[86]=12;
EaCtlCyc[87]=12;
EaCtlCyc[104]=16;
EaCtlCyc[105]=16;
EaCtlCyc[106]=16;
EaCtlCyc[107]=16;
EaCtlCyc[108]=16;
EaCtlCyc[109]=16;
EaCtlCyc[110]=16;
EaCtlCyc[111]=16;
EaCtlCyc[112]=20;
EaCtlCyc[113]=20;
EaCtlCyc[114]=20;
EaCtlCyc[115]=20;
EaCtlCyc[116]=20;
EaCtlCyc[117]=20;
EaCtlCyc[118]=20;
EaCtlCyc[119]=20;
EaCtlCyc[120]=16;
EaCtlCyc[121]=20;
EaCtlCyc[122]=16;
EaCtlCyc[123]=20;
EaCtlCyc[144]=8;
EaCtlCyc[145]=8;
EaCtlCyc[146]=8;
EaCtlCyc[147]=8;
EaCtlCyc[148]=8;
EaCtlCyc[149]=8;
EaCtlCyc[150]=8;
EaCtlCyc[151]=8;
EaCtlCyc[168]=10;
EaCtlCyc[169]=10;
EaCtlCyc[170]=10;
EaCtlCyc[171]=10;
EaCtlCyc[172]=10;
EaCtlCyc[173]=10;
EaCtlCyc[174]=10;
EaCtlCyc[175]=10;
EaCtlCyc[176]=14;
EaCtlCyc[177]=14;
EaCtlCyc[178]=14;
EaCtlCyc[179]=14;
EaCtlCyc[180]=14;
EaCtlCyc[181]=14;
EaCtlCyc[182]=14;
EaCtlCyc[183]=14;
EaCtlCyc[184]=10;
EaCtlCyc[185]=12;
EaCtlCyc[186]=10;
EaCtlCyc[187]=14;
EaCtlCyc[208]=16;
EaCtlCyc[209]=16;
EaCtlCyc[210]=16;
EaCtlCyc[211]=16;
EaCtlCyc[212]=16;
EaCtlCyc[213]=16;
EaCtlCyc[214]=16;
EaCtlCyc[215]=16;
EaCtlCyc[232]=18;
EaCtlCyc[233]=18;
EaCtlCyc[234]=18;
EaCtlCyc[235]=18;
EaCtlCyc[236]=18;
EaCtlCyc[237]=18;
EaCtlCyc[238]=18;
EaCtlCyc[239]=18;
EaCtlCyc[240]=22;
EaCtlCyc[241]=22;
EaCtlCyc[242]=22;
EaCtlCyc[243]=22;
EaCtlCyc[244]=22;
EaCtlCyc[245]=22;
EaCtlCyc[246]=22;
EaCtlCyc[247]=22;
EaCtlCyc[248]=18;
EaCtlCyc[249]=20;
EaCtlCyc[250]=18;
EaCtlCyc[251]=22;
EaCtlCyc[272]=8;
EaCtlCyc[273]=8;
EaCtlCyc[274]=8;
EaCtlCyc[275]=8;
EaCtlCyc[276]=8;
EaCtlCyc[277]=8;
EaCtlCyc[278]=8;
EaCtlCyc[279]=8;
EaCtlCyc[288]=8;
EaCtlCyc[289]=8;
EaCtlCyc[290]=8;
EaCtlCyc[291]=8;
EaCtlCyc[292]=8;
EaCtlCyc[293]=8;
EaCtlCyc[294]=8;
EaCtlCyc[295]=8;
EaCtlCyc[296]=12;
EaCtlCyc[297]=12;
EaCtlCyc[298]=12;
EaCtlCyc[299]=12;
EaCtlCyc[300]=12;
EaCtlCyc[301]=12;
EaCtlCyc[302]=12;
EaCtlCyc[303]=12;
EaCtlCyc[304]=14;
EaCtlCyc[305]=14;
EaCtlCyc[306]=14;
EaCtlCyc[307]=14;
EaCtlCyc[308]=14;
EaCtlCyc[309]=14;
EaCtlCyc[310]=14;
EaCtlCyc[311]=14;
EaCtlCyc[312]=12;
EaCtlCyc[313]=16;
EaCtlCyc[336]=12;
EaCtlCyc[337]=12;
EaCtlCyc[338]=12;
EaCtlCyc[339]=12;
EaCtlCyc[340]=12;
EaCtlCyc[341]=12;
EaCtlCyc[342]=12;
EaCtlCyc[343]=12;
EaCtlCyc[344]=12;
EaCtlCyc[345]=12;
EaCtlCyc[346]=12;
EaCtlCyc[347]=12;
EaCtlCyc[348]=12;
EaCtlCyc[349]=12;
EaCtlCyc[350]=12;
EaCtlCyc[351]=12;
EaCtlCyc[360]=16;
EaCtlCyc[361]=16;
EaCtlCyc[362]=16;
EaCtlCyc[363]=16;
EaCtlCyc[364]=16;
EaCtlCyc[365]=16;
EaCtlCyc[366]=16;
EaCtlCyc[367]=16;
EaCtlCyc[368]=18;
EaCtlCyc[369]=18;
EaCtlCyc[370]=18;
EaCtlCyc[371]=18;
EaCtlCyc[372]=18;
EaCtlCyc[373]=18;
EaCtlCyc[374]=18;
EaCtlCyc[375]=18;
EaCtlCyc[376]=16;
EaCtlCyc[377]=20;
EaCtlCyc[378]=16;
EaCtlCyc[379]=18;
}
static intptr_t M68kRun(intptr_t n) {
const uint32_t instruction_limit=AjInstructionLimit;
uint32_t instructions_left=instruction_limit;
intptr_t op=0;
intptr_t xo=0;
intptr_t ea=0;
intptr_t vs=0;
intptr_t vd=0;
intptr_t vr=0;
intptr_t t=0;
intptr_t u=0;
intptr_t x=0;
intptr_t y=0;
intptr_t rg=0;
static void *const m68k_dsp[1024] = {
&&ll_m68krun_orib, &&ll_m68krun_oriw, &&ll_m68krun_oril, &&ll_m68krun_illegalop, &&ll_m68krun_btstd, &&ll_m68krun_bchgd, &&ll_m68krun_bclrd, &&ll_m68krun_bsetd,
&&ll_m68krun_andib, &&ll_m68krun_andiw, &&ll_m68krun_andil, &&ll_m68krun_illegalop, &&ll_m68krun_btstd, &&ll_m68krun_bchgd, &&ll_m68krun_bclrd, &&ll_m68krun_bsetd,
&&ll_m68krun_subib, &&ll_m68krun_subiw, &&ll_m68krun_subil, &&ll_m68krun_illegalop, &&ll_m68krun_btstd, &&ll_m68krun_bchgd, &&ll_m68krun_bclrd, &&ll_m68krun_bsetd,
&&ll_m68krun_addib, &&ll_m68krun_addiw, &&ll_m68krun_addil, &&ll_m68krun_illegalop, &&ll_m68krun_btstd, &&ll_m68krun_bchgd, &&ll_m68krun_bclrd, &&ll_m68krun_bsetd,
&&ll_m68krun_btsti, &&ll_m68krun_bchgi, &&ll_m68krun_bclri, &&ll_m68krun_bseti, &&ll_m68krun_btstd, &&ll_m68krun_bchgd, &&ll_m68krun_bclrd, &&ll_m68krun_bsetd,
&&ll_m68krun_eorib, &&ll_m68krun_eoriw, &&ll_m68krun_eoril, &&ll_m68krun_illegalop, &&ll_m68krun_btstd, &&ll_m68krun_bchgd, &&ll_m68krun_bclrd, &&ll_m68krun_bsetd,
&&ll_m68krun_cmpib, &&ll_m68krun_cmpiw, &&ll_m68krun_cmpil, &&ll_m68krun_illegalop, &&ll_m68krun_btstd, &&ll_m68krun_bchgd, &&ll_m68krun_bclrd, &&ll_m68krun_bsetd,
&&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_btstd, &&ll_m68krun_bchgd, &&ll_m68krun_bclrd, &&ll_m68krun_bsetd,
&&ll_m68krun_moveb0, &&ll_m68krun_illegalop, &&ll_m68krun_moveb2, &&ll_m68krun_moveb3, &&ll_m68krun_moveb4, &&ll_m68krun_moveb5, &&ll_m68krun_moveb6, &&ll_m68krun_moveb70,
&&ll_m68krun_moveb0, &&ll_m68krun_illegalop, &&ll_m68krun_moveb2, &&ll_m68krun_moveb3, &&ll_m68krun_moveb4, &&ll_m68krun_moveb5, &&ll_m68krun_moveb6, &&ll_m68krun_moveb71,
&&ll_m68krun_moveb0, &&ll_m68krun_illegalop, &&ll_m68krun_moveb2, &&ll_m68krun_moveb3, &&ll_m68krun_moveb4, &&ll_m68krun_moveb5, &&ll_m68krun_moveb6, &&ll_m68krun_illegalop,
&&ll_m68krun_moveb0, &&ll_m68krun_illegalop, &&ll_m68krun_moveb2, &&ll_m68krun_moveb3, &&ll_m68krun_moveb4, &&ll_m68krun_moveb5, &&ll_m68krun_moveb6, &&ll_m68krun_illegalop,
&&ll_m68krun_moveb0, &&ll_m68krun_illegalop, &&ll_m68krun_moveb2, &&ll_m68krun_moveb3, &&ll_m68krun_moveb4, &&ll_m68krun_moveb5, &&ll_m68krun_moveb6, &&ll_m68krun_illegalop,
&&ll_m68krun_moveb0, &&ll_m68krun_illegalop, &&ll_m68krun_moveb2, &&ll_m68krun_moveb3, &&ll_m68krun_moveb4, &&ll_m68krun_moveb5, &&ll_m68krun_moveb6, &&ll_m68krun_illegalop,
&&ll_m68krun_moveb0, &&ll_m68krun_illegalop, &&ll_m68krun_moveb2, &&ll_m68krun_moveb3, &&ll_m68krun_moveb4, &&ll_m68krun_moveb5, &&ll_m68krun_moveb6, &&ll_m68krun_illegalop,
&&ll_m68krun_moveb0, &&ll_m68krun_illegalop, &&ll_m68krun_moveb2, &&ll_m68krun_moveb3, &&ll_m68krun_moveb4, &&ll_m68krun_moveb5, &&ll_m68krun_moveb6, &&ll_m68krun_illegalop,
&&ll_m68krun_movel0, &&ll_m68krun_movel1, &&ll_m68krun_movel2, &&ll_m68krun_movel3, &&ll_m68krun_movel4, &&ll_m68krun_movel5, &&ll_m68krun_movel6, &&ll_m68krun_movel70,
&&ll_m68krun_movel0, &&ll_m68krun_movel1, &&ll_m68krun_movel2, &&ll_m68krun_movel3, &&ll_m68krun_movel4, &&ll_m68krun_movel5, &&ll_m68krun_movel6, &&ll_m68krun_movel71,
&&ll_m68krun_movel0, &&ll_m68krun_movel1, &&ll_m68krun_movel2, &&ll_m68krun_movel3, &&ll_m68krun_movel4, &&ll_m68krun_movel5, &&ll_m68krun_movel6, &&ll_m68krun_illegalop,
&&ll_m68krun_movel0, &&ll_m68krun_movel1, &&ll_m68krun_movel2, &&ll_m68krun_movel3, &&ll_m68krun_movel4, &&ll_m68krun_movel5, &&ll_m68krun_movel6, &&ll_m68krun_illegalop,
&&ll_m68krun_movel0, &&ll_m68krun_movel1, &&ll_m68krun_movel2, &&ll_m68krun_movel3, &&ll_m68krun_movel4, &&ll_m68krun_movel5, &&ll_m68krun_movel6, &&ll_m68krun_illegalop,
&&ll_m68krun_movel0, &&ll_m68krun_movel1, &&ll_m68krun_movel2, &&ll_m68krun_movel3, &&ll_m68krun_movel4, &&ll_m68krun_movel5, &&ll_m68krun_movel6, &&ll_m68krun_illegalop,
&&ll_m68krun_movel0, &&ll_m68krun_movel1, &&ll_m68krun_movel2, &&ll_m68krun_movel3, &&ll_m68krun_movel4, &&ll_m68krun_movel5, &&ll_m68krun_movel6, &&ll_m68krun_illegalop,
&&ll_m68krun_movel0, &&ll_m68krun_movel1, &&ll_m68krun_movel2, &&ll_m68krun_movel3, &&ll_m68krun_movel4, &&ll_m68krun_movel5, &&ll_m68krun_movel6, &&ll_m68krun_illegalop,
&&ll_m68krun_movew0, &&ll_m68krun_movew1, &&ll_m68krun_movew2, &&ll_m68krun_movew3, &&ll_m68krun_movew4, &&ll_m68krun_movew5, &&ll_m68krun_movew6, &&ll_m68krun_movew70,
&&ll_m68krun_movew0, &&ll_m68krun_movew1, &&ll_m68krun_movew2, &&ll_m68krun_movew3, &&ll_m68krun_movew4, &&ll_m68krun_movew5, &&ll_m68krun_movew6, &&ll_m68krun_movew71,
&&ll_m68krun_movew0, &&ll_m68krun_movew1, &&ll_m68krun_movew2, &&ll_m68krun_movew3, &&ll_m68krun_movew4, &&ll_m68krun_movew5, &&ll_m68krun_movew6, &&ll_m68krun_illegalop,
&&ll_m68krun_movew0, &&ll_m68krun_movew1, &&ll_m68krun_movew2, &&ll_m68krun_movew3, &&ll_m68krun_movew4, &&ll_m68krun_movew5, &&ll_m68krun_movew6, &&ll_m68krun_illegalop,
&&ll_m68krun_movew0, &&ll_m68krun_movew1, &&ll_m68krun_movew2, &&ll_m68krun_movew3, &&ll_m68krun_movew4, &&ll_m68krun_movew5, &&ll_m68krun_movew6, &&ll_m68krun_illegalop,
&&ll_m68krun_movew0, &&ll_m68krun_movew1, &&ll_m68krun_movew2, &&ll_m68krun_movew3, &&ll_m68krun_movew4, &&ll_m68krun_movew5, &&ll_m68krun_movew6, &&ll_m68krun_illegalop,
&&ll_m68krun_movew0, &&ll_m68krun_movew1, &&ll_m68krun_movew2, &&ll_m68krun_movew3, &&ll_m68krun_movew4, &&ll_m68krun_movew5, &&ll_m68krun_movew6, &&ll_m68krun_illegalop,
&&ll_m68krun_movew0, &&ll_m68krun_movew1, &&ll_m68krun_movew2, &&ll_m68krun_movew3, &&ll_m68krun_movew4, &&ll_m68krun_movew5, &&ll_m68krun_movew6, &&ll_m68krun_illegalop,
&&ll_m68krun_negxb, &&ll_m68krun_negxw, &&ll_m68krun_negxl, &&ll_m68krun_movefromsr, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_chk, &&ll_m68krun_lea,
&&ll_m68krun_clrb, &&ll_m68krun_clrw, &&ll_m68krun_clrl, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_chk, &&ll_m68krun_lea,
&&ll_m68krun_negb, &&ll_m68krun_negw, &&ll_m68krun_negl, &&ll_m68krun_movetoccr, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_chk, &&ll_m68krun_lea,
&&ll_m68krun_notb, &&ll_m68krun_notw, &&ll_m68krun_notl, &&ll_m68krun_movetosr, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_chk, &&ll_m68krun_lea,
&&ll_m68krun_nbcd, &&ll_m68krun_swappea, &&ll_m68krun_extwmovemw, &&ll_m68krun_extlmoveml, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_chk, &&ll_m68krun_lea,
&&ll_m68krun_tstb, &&ll_m68krun_tstw, &&ll_m68krun_tstl, &&ll_m68krun_tas, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_chk, &&ll_m68krun_lea,
&&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_movemmw, &&ll_m68krun_movemml, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_chk, &&ll_m68krun_lea,
&&ll_m68krun_illegalop, &&ll_m68krun_misc4e, &&ll_m68krun_jsr, &&ll_m68krun_jmp, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_chk, &&ll_m68krun_lea,
&&ll_m68krun_addqb, &&ll_m68krun_addqw, &&ll_m68krun_addql, &&ll_m68krun_st, &&ll_m68krun_subqb, &&ll_m68krun_subqw, &&ll_m68krun_subql, &&ll_m68krun_sf,
&&ll_m68krun_addqb, &&ll_m68krun_addqw, &&ll_m68krun_addql, &&ll_m68krun_shi, &&ll_m68krun_subqb, &&ll_m68krun_subqw, &&ll_m68krun_subql, &&ll_m68krun_sls,
&&ll_m68krun_addqb, &&ll_m68krun_addqw, &&ll_m68krun_addql, &&ll_m68krun_scc, &&ll_m68krun_subqb, &&ll_m68krun_subqw, &&ll_m68krun_subql, &&ll_m68krun_scs,
&&ll_m68krun_addqb, &&ll_m68krun_addqw, &&ll_m68krun_addql, &&ll_m68krun_sne, &&ll_m68krun_subqb, &&ll_m68krun_subqw, &&ll_m68krun_subql, &&ll_m68krun_seq,
&&ll_m68krun_addqb, &&ll_m68krun_addqw, &&ll_m68krun_addql, &&ll_m68krun_svc, &&ll_m68krun_subqb, &&ll_m68krun_subqw, &&ll_m68krun_subql, &&ll_m68krun_svs,
&&ll_m68krun_addqb, &&ll_m68krun_addqw, &&ll_m68krun_addql, &&ll_m68krun_spl, &&ll_m68krun_subqb, &&ll_m68krun_subqw, &&ll_m68krun_subql, &&ll_m68krun_smi,
&&ll_m68krun_addqb, &&ll_m68krun_addqw, &&ll_m68krun_addql, &&ll_m68krun_sge, &&ll_m68krun_subqb, &&ll_m68krun_subqw, &&ll_m68krun_subql, &&ll_m68krun_slt,
&&ll_m68krun_addqb, &&ll_m68krun_addqw, &&ll_m68krun_addql, &&ll_m68krun_sgt, &&ll_m68krun_subqb, &&ll_m68krun_subqw, &&ll_m68krun_subql, &&ll_m68krun_sle,
&&ll_m68krun_bra, &&ll_m68krun_bra, &&ll_m68krun_bra, &&ll_m68krun_bra, &&ll_m68krun_bsr, &&ll_m68krun_bsr, &&ll_m68krun_bsr, &&ll_m68krun_bsr,
&&ll_m68krun_bhi, &&ll_m68krun_bhi, &&ll_m68krun_bhi, &&ll_m68krun_bhi, &&ll_m68krun_bls, &&ll_m68krun_bls, &&ll_m68krun_bls, &&ll_m68krun_bls,
&&ll_m68krun_bcc, &&ll_m68krun_bcc, &&ll_m68krun_bcc, &&ll_m68krun_bcc, &&ll_m68krun_bcs, &&ll_m68krun_bcs, &&ll_m68krun_bcs, &&ll_m68krun_bcs,
&&ll_m68krun_bne, &&ll_m68krun_bne, &&ll_m68krun_bne, &&ll_m68krun_bne, &&ll_m68krun_beq, &&ll_m68krun_beq, &&ll_m68krun_beq, &&ll_m68krun_beq,
&&ll_m68krun_bvc, &&ll_m68krun_bvc, &&ll_m68krun_bvc, &&ll_m68krun_bvc, &&ll_m68krun_bvs, &&ll_m68krun_bvs, &&ll_m68krun_bvs, &&ll_m68krun_bvs,
&&ll_m68krun_bpl, &&ll_m68krun_bpl, &&ll_m68krun_bpl, &&ll_m68krun_bpl, &&ll_m68krun_bmi, &&ll_m68krun_bmi, &&ll_m68krun_bmi, &&ll_m68krun_bmi,
&&ll_m68krun_bge, &&ll_m68krun_bge, &&ll_m68krun_bge, &&ll_m68krun_bge, &&ll_m68krun_blt, &&ll_m68krun_blt, &&ll_m68krun_blt, &&ll_m68krun_blt,
&&ll_m68krun_bgt, &&ll_m68krun_bgt, &&ll_m68krun_bgt, &&ll_m68krun_bgt, &&ll_m68krun_ble, &&ll_m68krun_ble, &&ll_m68krun_ble, &&ll_m68krun_ble,
&&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop,
&&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop,
&&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop,
&&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop,
&&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop,
&&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop,
&&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop,
&&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_moveq, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop, &&ll_m68krun_illegalop,
&&ll_m68krun_orbeadn, &&ll_m68krun_orweadn, &&ll_m68krun_orleadn, &&ll_m68krun_divu, &&ll_m68krun_orbdnea, &&ll_m68krun_orwdnea, &&ll_m68krun_orldnea, &&ll_m68krun_divs,
&&ll_m68krun_orbeadn, &&ll_m68krun_orweadn, &&ll_m68krun_orleadn, &&ll_m68krun_divu, &&ll_m68krun_orbdnea, &&ll_m68krun_orwdnea, &&ll_m68krun_orldnea, &&ll_m68krun_divs,
&&ll_m68krun_orbeadn, &&ll_m68krun_orweadn, &&ll_m68krun_orleadn, &&ll_m68krun_divu, &&ll_m68krun_orbdnea, &&ll_m68krun_orwdnea, &&ll_m68krun_orldnea, &&ll_m68krun_divs,
&&ll_m68krun_orbeadn, &&ll_m68krun_orweadn, &&ll_m68krun_orleadn, &&ll_m68krun_divu, &&ll_m68krun_orbdnea, &&ll_m68krun_orwdnea, &&ll_m68krun_orldnea, &&ll_m68krun_divs,
&&ll_m68krun_orbeadn, &&ll_m68krun_orweadn, &&ll_m68krun_orleadn, &&ll_m68krun_divu, &&ll_m68krun_orbdnea, &&ll_m68krun_orwdnea, &&ll_m68krun_orldnea, &&ll_m68krun_divs,
&&ll_m68krun_orbeadn, &&ll_m68krun_orweadn, &&ll_m68krun_orleadn, &&ll_m68krun_divu, &&ll_m68krun_orbdnea, &&ll_m68krun_orwdnea, &&ll_m68krun_orldnea, &&ll_m68krun_divs,
&&ll_m68krun_orbeadn, &&ll_m68krun_orweadn, &&ll_m68krun_orleadn, &&ll_m68krun_divu, &&ll_m68krun_orbdnea, &&ll_m68krun_orwdnea, &&ll_m68krun_orldnea, &&ll_m68krun_divs,
&&ll_m68krun_orbeadn, &&ll_m68krun_orweadn, &&ll_m68krun_orleadn, &&ll_m68krun_divu, &&ll_m68krun_orbdnea, &&ll_m68krun_orwdnea, &&ll_m68krun_orldnea, &&ll_m68krun_divs,
&&ll_m68krun_subbeadn, &&ll_m68krun_subweadn, &&ll_m68krun_subleadn, &&ll_m68krun_subaw, &&ll_m68krun_subbdnea, &&ll_m68krun_subwdnea, &&ll_m68krun_subldnea, &&ll_m68krun_subal,
&&ll_m68krun_subbeadn, &&ll_m68krun_subweadn, &&ll_m68krun_subleadn, &&ll_m68krun_subaw, &&ll_m68krun_subbdnea, &&ll_m68krun_subwdnea, &&ll_m68krun_subldnea, &&ll_m68krun_subal,
&&ll_m68krun_subbeadn, &&ll_m68krun_subweadn, &&ll_m68krun_subleadn, &&ll_m68krun_subaw, &&ll_m68krun_subbdnea, &&ll_m68krun_subwdnea, &&ll_m68krun_subldnea, &&ll_m68krun_subal,
&&ll_m68krun_subbeadn, &&ll_m68krun_subweadn, &&ll_m68krun_subleadn, &&ll_m68krun_subaw, &&ll_m68krun_subbdnea, &&ll_m68krun_subwdnea, &&ll_m68krun_subldnea, &&ll_m68krun_subal,
&&ll_m68krun_subbeadn, &&ll_m68krun_subweadn, &&ll_m68krun_subleadn, &&ll_m68krun_subaw, &&ll_m68krun_subbdnea, &&ll_m68krun_subwdnea, &&ll_m68krun_subldnea, &&ll_m68krun_subal,
&&ll_m68krun_subbeadn, &&ll_m68krun_subweadn, &&ll_m68krun_subleadn, &&ll_m68krun_subaw, &&ll_m68krun_subbdnea, &&ll_m68krun_subwdnea, &&ll_m68krun_subldnea, &&ll_m68krun_subal,
&&ll_m68krun_subbeadn, &&ll_m68krun_subweadn, &&ll_m68krun_subleadn, &&ll_m68krun_subaw, &&ll_m68krun_subbdnea, &&ll_m68krun_subwdnea, &&ll_m68krun_subldnea, &&ll_m68krun_subal,
&&ll_m68krun_subbeadn, &&ll_m68krun_subweadn, &&ll_m68krun_subleadn, &&ll_m68krun_subaw, &&ll_m68krun_subbdnea, &&ll_m68krun_subwdnea, &&ll_m68krun_subldnea, &&ll_m68krun_subal,
&&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea,
&&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea,
&&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea,
&&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea,
&&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea,
&&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea,
&&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea,
&&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea, &&ll_m68krun_linea,
&&ll_m68krun_cmpbeadn, &&ll_m68krun_cmpweadn, &&ll_m68krun_cmpleadn, &&ll_m68krun_cmpaw, &&ll_m68krun_cmpbdnea, &&ll_m68krun_cmpwdnea, &&ll_m68krun_cmpldnea, &&ll_m68krun_cmpal,
&&ll_m68krun_cmpbeadn, &&ll_m68krun_cmpweadn, &&ll_m68krun_cmpleadn, &&ll_m68krun_cmpaw, &&ll_m68krun_cmpbdnea, &&ll_m68krun_cmpwdnea, &&ll_m68krun_cmpldnea, &&ll_m68krun_cmpal,
&&ll_m68krun_cmpbeadn, &&ll_m68krun_cmpweadn, &&ll_m68krun_cmpleadn, &&ll_m68krun_cmpaw, &&ll_m68krun_cmpbdnea, &&ll_m68krun_cmpwdnea, &&ll_m68krun_cmpldnea, &&ll_m68krun_cmpal,
&&ll_m68krun_cmpbeadn, &&ll_m68krun_cmpweadn, &&ll_m68krun_cmpleadn, &&ll_m68krun_cmpaw, &&ll_m68krun_cmpbdnea, &&ll_m68krun_cmpwdnea, &&ll_m68krun_cmpldnea, &&ll_m68krun_cmpal,
&&ll_m68krun_cmpbeadn, &&ll_m68krun_cmpweadn, &&ll_m68krun_cmpleadn, &&ll_m68krun_cmpaw, &&ll_m68krun_cmpbdnea, &&ll_m68krun_cmpwdnea, &&ll_m68krun_cmpldnea, &&ll_m68krun_cmpal,
&&ll_m68krun_cmpbeadn, &&ll_m68krun_cmpweadn, &&ll_m68krun_cmpleadn, &&ll_m68krun_cmpaw, &&ll_m68krun_cmpbdnea, &&ll_m68krun_cmpwdnea, &&ll_m68krun_cmpldnea, &&ll_m68krun_cmpal,
&&ll_m68krun_cmpbeadn, &&ll_m68krun_cmpweadn, &&ll_m68krun_cmpleadn, &&ll_m68krun_cmpaw, &&ll_m68krun_cmpbdnea, &&ll_m68krun_cmpwdnea, &&ll_m68krun_cmpldnea, &&ll_m68krun_cmpal,
&&ll_m68krun_cmpbeadn, &&ll_m68krun_cmpweadn, &&ll_m68krun_cmpleadn, &&ll_m68krun_cmpaw, &&ll_m68krun_cmpbdnea, &&ll_m68krun_cmpwdnea, &&ll_m68krun_cmpldnea, &&ll_m68krun_cmpal,
&&ll_m68krun_andbeadn, &&ll_m68krun_andweadn, &&ll_m68krun_andleadn, &&ll_m68krun_mulu, &&ll_m68krun_andbdnea, &&ll_m68krun_andwdnea, &&ll_m68krun_andldnea, &&ll_m68krun_muls,
&&ll_m68krun_andbeadn, &&ll_m68krun_andweadn, &&ll_m68krun_andleadn, &&ll_m68krun_mulu, &&ll_m68krun_andbdnea, &&ll_m68krun_andwdnea, &&ll_m68krun_andldnea, &&ll_m68krun_muls,
&&ll_m68krun_andbeadn, &&ll_m68krun_andweadn, &&ll_m68krun_andleadn, &&ll_m68krun_mulu, &&ll_m68krun_andbdnea, &&ll_m68krun_andwdnea, &&ll_m68krun_andldnea, &&ll_m68krun_muls,
&&ll_m68krun_andbeadn, &&ll_m68krun_andweadn, &&ll_m68krun_andleadn, &&ll_m68krun_mulu, &&ll_m68krun_andbdnea, &&ll_m68krun_andwdnea, &&ll_m68krun_andldnea, &&ll_m68krun_muls,
&&ll_m68krun_andbeadn, &&ll_m68krun_andweadn, &&ll_m68krun_andleadn, &&ll_m68krun_mulu, &&ll_m68krun_andbdnea, &&ll_m68krun_andwdnea, &&ll_m68krun_andldnea, &&ll_m68krun_muls,
&&ll_m68krun_andbeadn, &&ll_m68krun_andweadn, &&ll_m68krun_andleadn, &&ll_m68krun_mulu, &&ll_m68krun_andbdnea, &&ll_m68krun_andwdnea, &&ll_m68krun_andldnea, &&ll_m68krun_muls,
&&ll_m68krun_andbeadn, &&ll_m68krun_andweadn, &&ll_m68krun_andleadn, &&ll_m68krun_mulu, &&ll_m68krun_andbdnea, &&ll_m68krun_andwdnea, &&ll_m68krun_andldnea, &&ll_m68krun_muls,
&&ll_m68krun_andbeadn, &&ll_m68krun_andweadn, &&ll_m68krun_andleadn, &&ll_m68krun_mulu, &&ll_m68krun_andbdnea, &&ll_m68krun_andwdnea, &&ll_m68krun_andldnea, &&ll_m68krun_muls,
&&ll_m68krun_addbeadn, &&ll_m68krun_addweadn, &&ll_m68krun_addleadn, &&ll_m68krun_addaw, &&ll_m68krun_addbdnea, &&ll_m68krun_addwdnea, &&ll_m68krun_addldnea, &&ll_m68krun_addal,
&&ll_m68krun_addbeadn, &&ll_m68krun_addweadn, &&ll_m68krun_addleadn, &&ll_m68krun_addaw, &&ll_m68krun_addbdnea, &&ll_m68krun_addwdnea, &&ll_m68krun_addldnea, &&ll_m68krun_addal,
&&ll_m68krun_addbeadn, &&ll_m68krun_addweadn, &&ll_m68krun_addleadn, &&ll_m68krun_addaw, &&ll_m68krun_addbdnea, &&ll_m68krun_addwdnea, &&ll_m68krun_addldnea, &&ll_m68krun_addal,
&&ll_m68krun_addbeadn, &&ll_m68krun_addweadn, &&ll_m68krun_addleadn, &&ll_m68krun_addaw, &&ll_m68krun_addbdnea, &&ll_m68krun_addwdnea, &&ll_m68krun_addldnea, &&ll_m68krun_addal,
&&ll_m68krun_addbeadn, &&ll_m68krun_addweadn, &&ll_m68krun_addleadn, &&ll_m68krun_addaw, &&ll_m68krun_addbdnea, &&ll_m68krun_addwdnea, &&ll_m68krun_addldnea, &&ll_m68krun_addal,
&&ll_m68krun_addbeadn, &&ll_m68krun_addweadn, &&ll_m68krun_addleadn, &&ll_m68krun_addaw, &&ll_m68krun_addbdnea, &&ll_m68krun_addwdnea, &&ll_m68krun_addldnea, &&ll_m68krun_addal,
&&ll_m68krun_addbeadn, &&ll_m68krun_addweadn, &&ll_m68krun_addleadn, &&ll_m68krun_addaw, &&ll_m68krun_addbdnea, &&ll_m68krun_addwdnea, &&ll_m68krun_addldnea, &&ll_m68krun_addal,
&&ll_m68krun_addbeadn, &&ll_m68krun_addweadn, &&ll_m68krun_addleadn, &&ll_m68krun_addaw, &&ll_m68krun_addbdnea, &&ll_m68krun_addwdnea, &&ll_m68krun_addldnea, &&ll_m68krun_addal,
&&ll_m68krun_shlb, &&ll_m68krun_shlw, &&ll_m68krun_shll, &&ll_m68krun_shm0l, &&ll_m68krun_shrb, &&ll_m68krun_shrw, &&ll_m68krun_shrl, &&ll_m68krun_shm0r,
&&ll_m68krun_shlb, &&ll_m68krun_shlw, &&ll_m68krun_shll, &&ll_m68krun_shm1l, &&ll_m68krun_shrb, &&ll_m68krun_shrw, &&ll_m68krun_shrl, &&ll_m68krun_shm1r,
&&ll_m68krun_shlb, &&ll_m68krun_shlw, &&ll_m68krun_shll, &&ll_m68krun_shm2l, &&ll_m68krun_shrb, &&ll_m68krun_shrw, &&ll_m68krun_shrl, &&ll_m68krun_shm2r,
&&ll_m68krun_shlb, &&ll_m68krun_shlw, &&ll_m68krun_shll, &&ll_m68krun_shm3l, &&ll_m68krun_shrb, &&ll_m68krun_shrw, &&ll_m68krun_shrl, &&ll_m68krun_shm3r,
&&ll_m68krun_shlb, &&ll_m68krun_shlw, &&ll_m68krun_shll, &&ll_m68krun_illegalop, &&ll_m68krun_shrb, &&ll_m68krun_shrw, &&ll_m68krun_shrl, &&ll_m68krun_illegalop,
&&ll_m68krun_shlb, &&ll_m68krun_shlw, &&ll_m68krun_shll, &&ll_m68krun_illegalop, &&ll_m68krun_shrb, &&ll_m68krun_shrw, &&ll_m68krun_shrl, &&ll_m68krun_illegalop,
&&ll_m68krun_shlb, &&ll_m68krun_shlw, &&ll_m68krun_shll, &&ll_m68krun_illegalop, &&ll_m68krun_shrb, &&ll_m68krun_shrw, &&ll_m68krun_shrl, &&ll_m68krun_illegalop,
&&ll_m68krun_shlb, &&ll_m68krun_shlw, &&ll_m68krun_shll, &&ll_m68krun_illegalop, &&ll_m68krun_shrb, &&ll_m68krun_shrw, &&ll_m68krun_shrl, &&ll_m68krun_illegalop,
&&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef,
&&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef,
&&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef,
&&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef,
&&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef,
&&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef,
&&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef,
&&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef, &&ll_m68krun_linef,
};
static void *const m68k_srcb[64] = {
&&ll_m68krun_srcb00, &&ll_m68krun_srcb01, &&ll_m68krun_srcb02, &&ll_m68krun_srcb03, &&ll_m68krun_srcb04, &&ll_m68krun_srcb05, &&ll_m68krun_srcb06, &&ll_m68krun_srcb07,
&&ll_m68krun_srcb08, &&ll_m68krun_srcb09, &&ll_m68krun_srcb0a, &&ll_m68krun_srcb0b, &&ll_m68krun_srcb0c, &&ll_m68krun_srcb0d, &&ll_m68krun_srcb0e, &&ll_m68krun_srcb0f,
&&ll_m68krun_srcb10, &&ll_m68krun_srcb11, &&ll_m68krun_srcb12, &&ll_m68krun_srcb13, &&ll_m68krun_srcb14, &&ll_m68krun_srcb15, &&ll_m68krun_srcb16, &&ll_m68krun_srcb17,
&&ll_m68krun_srcb18, &&ll_m68krun_srcb19, &&ll_m68krun_srcb1a, &&ll_m68krun_srcb1b, &&ll_m68krun_srcb1c, &&ll_m68krun_srcb1d, &&ll_m68krun_srcb1e, &&ll_m68krun_srcb1f,
&&ll_m68krun_srcb20, &&ll_m68krun_srcb21, &&ll_m68krun_srcb22, &&ll_m68krun_srcb23, &&ll_m68krun_srcb24, &&ll_m68krun_srcb25, &&ll_m68krun_srcb26, &&ll_m68krun_srcb27,
&&ll_m68krun_srcb28, &&ll_m68krun_srcb29, &&ll_m68krun_srcb2a, &&ll_m68krun_srcb2b, &&ll_m68krun_srcb2c, &&ll_m68krun_srcb2d, &&ll_m68krun_srcb2e, &&ll_m68krun_srcb2f,
&&ll_m68krun_srcb30, &&ll_m68krun_srcb31, &&ll_m68krun_srcb32, &&ll_m68krun_srcb33, &&ll_m68krun_srcb34, &&ll_m68krun_srcb35, &&ll_m68krun_srcb36, &&ll_m68krun_srcb37,
&&ll_m68krun_srcb38, &&ll_m68krun_srcb39, &&ll_m68krun_srcb3a, &&ll_m68krun_srcb3b, &&ll_m68krun_srcb3c, &&ll_m68krun_srcb3d, &&ll_m68krun_srcb3e, &&ll_m68krun_srcb3f,
};
static void *const m68k_srcw[64] = {
&&ll_m68krun_srcw00, &&ll_m68krun_srcw01, &&ll_m68krun_srcw02, &&ll_m68krun_srcw03, &&ll_m68krun_srcw04, &&ll_m68krun_srcw05, &&ll_m68krun_srcw06, &&ll_m68krun_srcw07,
&&ll_m68krun_srcw08, &&ll_m68krun_srcw09, &&ll_m68krun_srcw0a, &&ll_m68krun_srcw0b, &&ll_m68krun_srcw0c, &&ll_m68krun_srcw0d, &&ll_m68krun_srcw0e, &&ll_m68krun_srcw0f,
&&ll_m68krun_srcw10, &&ll_m68krun_srcw11, &&ll_m68krun_srcw12, &&ll_m68krun_srcw13, &&ll_m68krun_srcw14, &&ll_m68krun_srcw15, &&ll_m68krun_srcw16, &&ll_m68krun_srcw17,
&&ll_m68krun_srcw18, &&ll_m68krun_srcw19, &&ll_m68krun_srcw1a, &&ll_m68krun_srcw1b, &&ll_m68krun_srcw1c, &&ll_m68krun_srcw1d, &&ll_m68krun_srcw1e, &&ll_m68krun_srcw1f,
&&ll_m68krun_srcw20, &&ll_m68krun_srcw21, &&ll_m68krun_srcw22, &&ll_m68krun_srcw23, &&ll_m68krun_srcw24, &&ll_m68krun_srcw25, &&ll_m68krun_srcw26, &&ll_m68krun_srcw27,
&&ll_m68krun_srcw28, &&ll_m68krun_srcw29, &&ll_m68krun_srcw2a, &&ll_m68krun_srcw2b, &&ll_m68krun_srcw2c, &&ll_m68krun_srcw2d, &&ll_m68krun_srcw2e, &&ll_m68krun_srcw2f,
&&ll_m68krun_srcw30, &&ll_m68krun_srcw31, &&ll_m68krun_srcw32, &&ll_m68krun_srcw33, &&ll_m68krun_srcw34, &&ll_m68krun_srcw35, &&ll_m68krun_srcw36, &&ll_m68krun_srcw37,
&&ll_m68krun_srcw38, &&ll_m68krun_srcw39, &&ll_m68krun_srcw3a, &&ll_m68krun_srcw3b, &&ll_m68krun_srcw3c, &&ll_m68krun_srcw3d, &&ll_m68krun_srcw3e, &&ll_m68krun_srcw3f,
};
static void *const m68k_srcl[64] = {
&&ll_m68krun_srcl00, &&ll_m68krun_srcl01, &&ll_m68krun_srcl02, &&ll_m68krun_srcl03, &&ll_m68krun_srcl04, &&ll_m68krun_srcl05, &&ll_m68krun_srcl06, &&ll_m68krun_srcl07,
&&ll_m68krun_srcl08, &&ll_m68krun_srcl09, &&ll_m68krun_srcl0a, &&ll_m68krun_srcl0b, &&ll_m68krun_srcl0c, &&ll_m68krun_srcl0d, &&ll_m68krun_srcl0e, &&ll_m68krun_srcl0f,
&&ll_m68krun_srcl10, &&ll_m68krun_srcl11, &&ll_m68krun_srcl12, &&ll_m68krun_srcl13, &&ll_m68krun_srcl14, &&ll_m68krun_srcl15, &&ll_m68krun_srcl16, &&ll_m68krun_srcl17,
&&ll_m68krun_srcl18, &&ll_m68krun_srcl19, &&ll_m68krun_srcl1a, &&ll_m68krun_srcl1b, &&ll_m68krun_srcl1c, &&ll_m68krun_srcl1d, &&ll_m68krun_srcl1e, &&ll_m68krun_srcl1f,
&&ll_m68krun_srcl20, &&ll_m68krun_srcl21, &&ll_m68krun_srcl22, &&ll_m68krun_srcl23, &&ll_m68krun_srcl24, &&ll_m68krun_srcl25, &&ll_m68krun_srcl26, &&ll_m68krun_srcl27,
&&ll_m68krun_srcl28, &&ll_m68krun_srcl29, &&ll_m68krun_srcl2a, &&ll_m68krun_srcl2b, &&ll_m68krun_srcl2c, &&ll_m68krun_srcl2d, &&ll_m68krun_srcl2e, &&ll_m68krun_srcl2f,
&&ll_m68krun_srcl30, &&ll_m68krun_srcl31, &&ll_m68krun_srcl32, &&ll_m68krun_srcl33, &&ll_m68krun_srcl34, &&ll_m68krun_srcl35, &&ll_m68krun_srcl36, &&ll_m68krun_srcl37,
&&ll_m68krun_srcl38, &&ll_m68krun_srcl39, &&ll_m68krun_srcl3a, &&ll_m68krun_srcl3b, &&ll_m68krun_srcl3c, &&ll_m68krun_srcl3d, &&ll_m68krun_srcl3e, &&ll_m68krun_srcl3f,
};
static void *const m68k_altb[64] = {
&&ll_m68krun_altb00, &&ll_m68krun_altb01, &&ll_m68krun_altb02, &&ll_m68krun_altb03, &&ll_m68krun_altb04, &&ll_m68krun_altb05, &&ll_m68krun_altb06, &&ll_m68krun_altb07,
&&ll_m68krun_altb08, &&ll_m68krun_altb09, &&ll_m68krun_altb0a, &&ll_m68krun_altb0b, &&ll_m68krun_altb0c, &&ll_m68krun_altb0d, &&ll_m68krun_altb0e, &&ll_m68krun_altb0f,
&&ll_m68krun_altb10, &&ll_m68krun_altb11, &&ll_m68krun_altb12, &&ll_m68krun_altb13, &&ll_m68krun_altb14, &&ll_m68krun_altb15, &&ll_m68krun_altb16, &&ll_m68krun_altb17,
&&ll_m68krun_altb18, &&ll_m68krun_altb19, &&ll_m68krun_altb1a, &&ll_m68krun_altb1b, &&ll_m68krun_altb1c, &&ll_m68krun_altb1d, &&ll_m68krun_altb1e, &&ll_m68krun_altb1f,
&&ll_m68krun_altb20, &&ll_m68krun_altb21, &&ll_m68krun_altb22, &&ll_m68krun_altb23, &&ll_m68krun_altb24, &&ll_m68krun_altb25, &&ll_m68krun_altb26, &&ll_m68krun_altb27,
&&ll_m68krun_altb28, &&ll_m68krun_altb29, &&ll_m68krun_altb2a, &&ll_m68krun_altb2b, &&ll_m68krun_altb2c, &&ll_m68krun_altb2d, &&ll_m68krun_altb2e, &&ll_m68krun_altb2f,
&&ll_m68krun_altb30, &&ll_m68krun_altb31, &&ll_m68krun_altb32, &&ll_m68krun_altb33, &&ll_m68krun_altb34, &&ll_m68krun_altb35, &&ll_m68krun_altb36, &&ll_m68krun_altb37,
&&ll_m68krun_altb38, &&ll_m68krun_altb39, &&ll_m68krun_altb3a, &&ll_m68krun_altb3b, &&ll_m68krun_altb3c, &&ll_m68krun_altb3d, &&ll_m68krun_altb3e, &&ll_m68krun_altb3f,
};
static void *const m68k_altw[64] = {
&&ll_m68krun_altw00, &&ll_m68krun_altw01, &&ll_m68krun_altw02, &&ll_m68krun_altw03, &&ll_m68krun_altw04, &&ll_m68krun_altw05, &&ll_m68krun_altw06, &&ll_m68krun_altw07,
&&ll_m68krun_altw08, &&ll_m68krun_altw09, &&ll_m68krun_altw0a, &&ll_m68krun_altw0b, &&ll_m68krun_altw0c, &&ll_m68krun_altw0d, &&ll_m68krun_altw0e, &&ll_m68krun_altw0f,
&&ll_m68krun_altw10, &&ll_m68krun_altw11, &&ll_m68krun_altw12, &&ll_m68krun_altw13, &&ll_m68krun_altw14, &&ll_m68krun_altw15, &&ll_m68krun_altw16, &&ll_m68krun_altw17,
&&ll_m68krun_altw18, &&ll_m68krun_altw19, &&ll_m68krun_altw1a, &&ll_m68krun_altw1b, &&ll_m68krun_altw1c, &&ll_m68krun_altw1d, &&ll_m68krun_altw1e, &&ll_m68krun_altw1f,
&&ll_m68krun_altw20, &&ll_m68krun_altw21, &&ll_m68krun_altw22, &&ll_m68krun_altw23, &&ll_m68krun_altw24, &&ll_m68krun_altw25, &&ll_m68krun_altw26, &&ll_m68krun_altw27,
&&ll_m68krun_altw28, &&ll_m68krun_altw29, &&ll_m68krun_altw2a, &&ll_m68krun_altw2b, &&ll_m68krun_altw2c, &&ll_m68krun_altw2d, &&ll_m68krun_altw2e, &&ll_m68krun_altw2f,
&&ll_m68krun_altw30, &&ll_m68krun_altw31, &&ll_m68krun_altw32, &&ll_m68krun_altw33, &&ll_m68krun_altw34, &&ll_m68krun_altw35, &&ll_m68krun_altw36, &&ll_m68krun_altw37,
&&ll_m68krun_altw38, &&ll_m68krun_altw39, &&ll_m68krun_altw3a, &&ll_m68krun_altw3b, &&ll_m68krun_altw3c, &&ll_m68krun_altw3d, &&ll_m68krun_altw3e, &&ll_m68krun_altw3f,
};
static void *const m68k_altl[64] = {
&&ll_m68krun_altl00, &&ll_m68krun_altl01, &&ll_m68krun_altl02, &&ll_m68krun_altl03, &&ll_m68krun_altl04, &&ll_m68krun_altl05, &&ll_m68krun_altl06, &&ll_m68krun_altl07,
&&ll_m68krun_altl08, &&ll_m68krun_altl09, &&ll_m68krun_altl0a, &&ll_m68krun_altl0b, &&ll_m68krun_altl0c, &&ll_m68krun_altl0d, &&ll_m68krun_altl0e, &&ll_m68krun_altl0f,
&&ll_m68krun_altl10, &&ll_m68krun_altl11, &&ll_m68krun_altl12, &&ll_m68krun_altl13, &&ll_m68krun_altl14, &&ll_m68krun_altl15, &&ll_m68krun_altl16, &&ll_m68krun_altl17,
&&ll_m68krun_altl18, &&ll_m68krun_altl19, &&ll_m68krun_altl1a, &&ll_m68krun_altl1b, &&ll_m68krun_altl1c, &&ll_m68krun_altl1d, &&ll_m68krun_altl1e, &&ll_m68krun_altl1f,
&&ll_m68krun_altl20, &&ll_m68krun_altl21, &&ll_m68krun_altl22, &&ll_m68krun_altl23, &&ll_m68krun_altl24, &&ll_m68krun_altl25, &&ll_m68krun_altl26, &&ll_m68krun_altl27,
&&ll_m68krun_altl28, &&ll_m68krun_altl29, &&ll_m68krun_altl2a, &&ll_m68krun_altl2b, &&ll_m68krun_altl2c, &&ll_m68krun_altl2d, &&ll_m68krun_altl2e, &&ll_m68krun_altl2f,
&&ll_m68krun_altl30, &&ll_m68krun_altl31, &&ll_m68krun_altl32, &&ll_m68krun_altl33, &&ll_m68krun_altl34, &&ll_m68krun_altl35, &&ll_m68krun_altl36, &&ll_m68krun_altl37,
&&ll_m68krun_altl38, &&ll_m68krun_altl39, &&ll_m68krun_altl3a, &&ll_m68krun_altl3b, &&ll_m68krun_altl3c, &&ll_m68krun_altl3d, &&ll_m68krun_altl3e, &&ll_m68krun_altl3f,
};
static void *const m68k_ctl[64] = {
&&ll_m68krun_ctl00, &&ll_m68krun_ctl01, &&ll_m68krun_ctl02, &&ll_m68krun_ctl03, &&ll_m68krun_ctl04, &&ll_m68krun_ctl05, &&ll_m68krun_ctl06, &&ll_m68krun_ctl07,
&&ll_m68krun_ctl08, &&ll_m68krun_ctl09, &&ll_m68krun_ctl0a, &&ll_m68krun_ctl0b, &&ll_m68krun_ctl0c, &&ll_m68krun_ctl0d, &&ll_m68krun_ctl0e, &&ll_m68krun_ctl0f,
&&ll_m68krun_ctl10, &&ll_m68krun_ctl11, &&ll_m68krun_ctl12, &&ll_m68krun_ctl13, &&ll_m68krun_ctl14, &&ll_m68krun_ctl15, &&ll_m68krun_ctl16, &&ll_m68krun_ctl17,
&&ll_m68krun_ctl18, &&ll_m68krun_ctl19, &&ll_m68krun_ctl1a, &&ll_m68krun_ctl1b, &&ll_m68krun_ctl1c, &&ll_m68krun_ctl1d, &&ll_m68krun_ctl1e, &&ll_m68krun_ctl1f,
&&ll_m68krun_ctl20, &&ll_m68krun_ctl21, &&ll_m68krun_ctl22, &&ll_m68krun_ctl23, &&ll_m68krun_ctl24, &&ll_m68krun_ctl25, &&ll_m68krun_ctl26, &&ll_m68krun_ctl27,
&&ll_m68krun_ctl28, &&ll_m68krun_ctl29, &&ll_m68krun_ctl2a, &&ll_m68krun_ctl2b, &&ll_m68krun_ctl2c, &&ll_m68krun_ctl2d, &&ll_m68krun_ctl2e, &&ll_m68krun_ctl2f,
&&ll_m68krun_ctl30, &&ll_m68krun_ctl31, &&ll_m68krun_ctl32, &&ll_m68krun_ctl33, &&ll_m68krun_ctl34, &&ll_m68krun_ctl35, &&ll_m68krun_ctl36, &&ll_m68krun_ctl37,
&&ll_m68krun_ctl38, &&ll_m68krun_ctl39, &&ll_m68krun_ctl3a, &&ll_m68krun_ctl3b, &&ll_m68krun_ctl3c, &&ll_m68krun_ctl3d, &&ll_m68krun_ctl3e, &&ll_m68krun_ctl3f,
};
void *m68k_earet;
if((Ready==0)){
M68kInitCyc();
Ready=1;
}
if((n<=0)){
return 0;
}
Budget=n;
CLeft=n;
goto ll_m68krun_resync;
ll_m68krun_resync:;
if(Halted){
CLeft=0;
goto ll_m68krun_done;
}
if((TracePend||Stopped||(IplLine>(((intptr_t)SrHi>>8)&7))||(SrHi&32768))){
if((M68kEvents()==0)){
if((CLeft>0)){
CLeft=0;
}
goto ll_m68krun_done;
}
if(Halted){
goto ll_m68krun_done;
}
}
if((CLeft<=0)){
goto ll_m68krun_done;
}
M68kRemap();
if((SrHi&32768)){
TracePend=1;
PEnd=0;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_srcb00:;
vs=PeekA((((intptr_t)&Reg[0])+0));
goto *m68k_earet;
ll_m68krun_srcb01:;
vs=PeekA((((intptr_t)&Reg[0])+4));
goto *m68k_earet;
ll_m68krun_srcb02:;
vs=PeekA((((intptr_t)&Reg[0])+8));
goto *m68k_earet;
ll_m68krun_srcb03:;
vs=PeekA((((intptr_t)&Reg[0])+12));
goto *m68k_earet;
ll_m68krun_srcb04:;
vs=PeekA((((intptr_t)&Reg[0])+16));
goto *m68k_earet;
ll_m68krun_srcb05:;
vs=PeekA((((intptr_t)&Reg[0])+20));
goto *m68k_earet;
ll_m68krun_srcb06:;
vs=PeekA((((intptr_t)&Reg[0])+24));
goto *m68k_earet;
ll_m68krun_srcb07:;
vs=PeekA((((intptr_t)&Reg[0])+28));
goto *m68k_earet;
ll_m68krun_srcb08:;
goto ll_m68krun_illegalop;
ll_m68krun_srcb09:;
goto ll_m68krun_illegalop;
ll_m68krun_srcb0a:;
goto ll_m68krun_illegalop;
ll_m68krun_srcb0b:;
goto ll_m68krun_illegalop;
ll_m68krun_srcb0c:;
goto ll_m68krun_illegalop;
ll_m68krun_srcb0d:;
goto ll_m68krun_illegalop;
ll_m68krun_srcb0e:;
goto ll_m68krun_illegalop;
ll_m68krun_srcb0f:;
goto ll_m68krun_illegalop;
ll_m68krun_srcb10:;
ea=Reg[8];
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb11:;
ea=Reg[9];
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb12:;
ea=Reg[10];
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb13:;
ea=Reg[11];
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb14:;
ea=Reg[12];
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb15:;
ea=Reg[13];
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb16:;
ea=Reg[14];
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb17:;
ea=Reg[15];
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb18:;
ea=Reg[8];
Reg[8]=(ea+1);
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb19:;
ea=Reg[9];
Reg[9]=(ea+1);
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb1a:;
ea=Reg[10];
Reg[10]=(ea+1);
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb1b:;
ea=Reg[11];
Reg[11]=(ea+1);
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb1c:;
ea=Reg[12];
Reg[12]=(ea+1);
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb1d:;
ea=Reg[13];
Reg[13]=(ea+1);
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb1e:;
ea=Reg[14];
Reg[14]=(ea+1);
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb1f:;
ea=Reg[15];
Reg[15]=(ea+2);
CLeft=(CLeft-4);
goto ll_m68krun_rdb;
ll_m68krun_srcb20:;
ea=(Reg[8]-1);
Reg[8]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdb;
ll_m68krun_srcb21:;
ea=(Reg[9]-1);
Reg[9]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdb;
ll_m68krun_srcb22:;
ea=(Reg[10]-1);
Reg[10]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdb;
ll_m68krun_srcb23:;
ea=(Reg[11]-1);
Reg[11]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdb;
ll_m68krun_srcb24:;
ea=(Reg[12]-1);
Reg[12]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdb;
ll_m68krun_srcb25:;
ea=(Reg[13]-1);
Reg[13]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdb;
ll_m68krun_srcb26:;
ea=(Reg[14]-1);
Reg[14]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdb;
ll_m68krun_srcb27:;
ea=(Reg[15]-2);
Reg[15]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdb;
ll_m68krun_srcb28:;
ea=(Reg[8]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdb;
ll_m68krun_srcb29:;
ea=(Reg[9]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdb;
ll_m68krun_srcb2a:;
ea=(Reg[10]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdb;
ll_m68krun_srcb2b:;
ea=(Reg[11]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdb;
ll_m68krun_srcb2c:;
ea=(Reg[12]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdb;
ll_m68krun_srcb2d:;
ea=(Reg[13]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdb;
ll_m68krun_srcb2e:;
ea=(Reg[14]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdb;
ll_m68krun_srcb2f:;
ea=(Reg[15]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdb;
ll_m68krun_srcb30:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[8]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdb;
ll_m68krun_srcb31:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[9]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdb;
ll_m68krun_srcb32:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[10]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdb;
ll_m68krun_srcb33:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[11]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdb;
ll_m68krun_srcb34:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[12]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdb;
ll_m68krun_srcb35:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[13]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdb;
ll_m68krun_srcb36:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[14]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdb;
ll_m68krun_srcb37:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[15]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdb;
ll_m68krun_srcb38:;
ea=PeekW((PIP+xo));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdb;
ll_m68krun_srcb39:;
ea=(((intptr_t)((uintptr_t)PeekU((PIP+xo))<<16))|PeekU(((PIP+xo)+2)));
xo=(xo+4);
CLeft=(CLeft-12);
goto ll_m68krun_rdb;
ll_m68krun_srcb3a:;
ea=(((PIP-PBase)+xo)+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdb;
ll_m68krun_srcb3b:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((((PIP-PBase)+xo)+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdb;
ll_m68krun_srcb3c:;
vs=PeekA((PIP+xo));
xo=(xo+2);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_srcb3d:;
goto ll_m68krun_illegalop;
ll_m68krun_srcb3e:;
goto ll_m68krun_illegalop;
ll_m68krun_srcb3f:;
goto ll_m68krun_illegalop;
ll_m68krun_rdb:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vs=PeekA((t+((ea&1048575)^1)));
}else{
vs=M68kRd8(ea);
}
goto *m68k_earet;
ll_m68krun_srcw00:;
vs=PeekU((((intptr_t)&Reg[0])+0));
goto *m68k_earet;
ll_m68krun_srcw01:;
vs=PeekU((((intptr_t)&Reg[0])+4));
goto *m68k_earet;
ll_m68krun_srcw02:;
vs=PeekU((((intptr_t)&Reg[0])+8));
goto *m68k_earet;
ll_m68krun_srcw03:;
vs=PeekU((((intptr_t)&Reg[0])+12));
goto *m68k_earet;
ll_m68krun_srcw04:;
vs=PeekU((((intptr_t)&Reg[0])+16));
goto *m68k_earet;
ll_m68krun_srcw05:;
vs=PeekU((((intptr_t)&Reg[0])+20));
goto *m68k_earet;
ll_m68krun_srcw06:;
vs=PeekU((((intptr_t)&Reg[0])+24));
goto *m68k_earet;
ll_m68krun_srcw07:;
vs=PeekU((((intptr_t)&Reg[0])+28));
goto *m68k_earet;
ll_m68krun_srcw08:;
vs=PeekU((((intptr_t)&Reg[0])+32));
goto *m68k_earet;
ll_m68krun_srcw09:;
vs=PeekU((((intptr_t)&Reg[0])+36));
goto *m68k_earet;
ll_m68krun_srcw0a:;
vs=PeekU((((intptr_t)&Reg[0])+40));
goto *m68k_earet;
ll_m68krun_srcw0b:;
vs=PeekU((((intptr_t)&Reg[0])+44));
goto *m68k_earet;
ll_m68krun_srcw0c:;
vs=PeekU((((intptr_t)&Reg[0])+48));
goto *m68k_earet;
ll_m68krun_srcw0d:;
vs=PeekU((((intptr_t)&Reg[0])+52));
goto *m68k_earet;
ll_m68krun_srcw0e:;
vs=PeekU((((intptr_t)&Reg[0])+56));
goto *m68k_earet;
ll_m68krun_srcw0f:;
vs=PeekU((((intptr_t)&Reg[0])+60));
goto *m68k_earet;
ll_m68krun_srcw10:;
ea=Reg[8];
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw11:;
ea=Reg[9];
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw12:;
ea=Reg[10];
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw13:;
ea=Reg[11];
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw14:;
ea=Reg[12];
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw15:;
ea=Reg[13];
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw16:;
ea=Reg[14];
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw17:;
ea=Reg[15];
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw18:;
ea=Reg[8];
Reg[8]=(ea+2);
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw19:;
ea=Reg[9];
Reg[9]=(ea+2);
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw1a:;
ea=Reg[10];
Reg[10]=(ea+2);
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw1b:;
ea=Reg[11];
Reg[11]=(ea+2);
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw1c:;
ea=Reg[12];
Reg[12]=(ea+2);
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw1d:;
ea=Reg[13];
Reg[13]=(ea+2);
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw1e:;
ea=Reg[14];
Reg[14]=(ea+2);
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw1f:;
ea=Reg[15];
Reg[15]=(ea+2);
CLeft=(CLeft-4);
goto ll_m68krun_rdw;
ll_m68krun_srcw20:;
ea=(Reg[8]-2);
Reg[8]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdw;
ll_m68krun_srcw21:;
ea=(Reg[9]-2);
Reg[9]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdw;
ll_m68krun_srcw22:;
ea=(Reg[10]-2);
Reg[10]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdw;
ll_m68krun_srcw23:;
ea=(Reg[11]-2);
Reg[11]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdw;
ll_m68krun_srcw24:;
ea=(Reg[12]-2);
Reg[12]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdw;
ll_m68krun_srcw25:;
ea=(Reg[13]-2);
Reg[13]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdw;
ll_m68krun_srcw26:;
ea=(Reg[14]-2);
Reg[14]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdw;
ll_m68krun_srcw27:;
ea=(Reg[15]-2);
Reg[15]=ea;
CLeft=(CLeft-6);
goto ll_m68krun_rdw;
ll_m68krun_srcw28:;
ea=(Reg[8]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdw;
ll_m68krun_srcw29:;
ea=(Reg[9]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdw;
ll_m68krun_srcw2a:;
ea=(Reg[10]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdw;
ll_m68krun_srcw2b:;
ea=(Reg[11]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdw;
ll_m68krun_srcw2c:;
ea=(Reg[12]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdw;
ll_m68krun_srcw2d:;
ea=(Reg[13]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdw;
ll_m68krun_srcw2e:;
ea=(Reg[14]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdw;
ll_m68krun_srcw2f:;
ea=(Reg[15]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdw;
ll_m68krun_srcw30:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[8]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdw;
ll_m68krun_srcw31:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[9]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdw;
ll_m68krun_srcw32:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[10]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdw;
ll_m68krun_srcw33:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[11]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdw;
ll_m68krun_srcw34:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[12]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdw;
ll_m68krun_srcw35:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[13]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdw;
ll_m68krun_srcw36:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[14]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdw;
ll_m68krun_srcw37:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[15]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdw;
ll_m68krun_srcw38:;
ea=PeekW((PIP+xo));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdw;
ll_m68krun_srcw39:;
ea=(((intptr_t)((uintptr_t)PeekU((PIP+xo))<<16))|PeekU(((PIP+xo)+2)));
xo=(xo+4);
CLeft=(CLeft-12);
goto ll_m68krun_rdw;
ll_m68krun_srcw3a:;
ea=(((PIP-PBase)+xo)+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto ll_m68krun_rdw;
ll_m68krun_srcw3b:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((((PIP-PBase)+xo)+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto ll_m68krun_rdw;
ll_m68krun_srcw3c:;
vs=PeekU((PIP+xo));
xo=(xo+2);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_srcw3d:;
goto ll_m68krun_illegalop;
ll_m68krun_srcw3e:;
goto ll_m68krun_illegalop;
ll_m68krun_srcw3f:;
goto ll_m68krun_illegalop;
ll_m68krun_rdw:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vs=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vs=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
goto *m68k_earet;
ll_m68krun_srcl00:;
vs=Reg[0];
goto *m68k_earet;
ll_m68krun_srcl01:;
vs=Reg[1];
goto *m68k_earet;
ll_m68krun_srcl02:;
vs=Reg[2];
goto *m68k_earet;
ll_m68krun_srcl03:;
vs=Reg[3];
goto *m68k_earet;
ll_m68krun_srcl04:;
vs=Reg[4];
goto *m68k_earet;
ll_m68krun_srcl05:;
vs=Reg[5];
goto *m68k_earet;
ll_m68krun_srcl06:;
vs=Reg[6];
goto *m68k_earet;
ll_m68krun_srcl07:;
vs=Reg[7];
goto *m68k_earet;
ll_m68krun_srcl08:;
vs=Reg[8];
goto *m68k_earet;
ll_m68krun_srcl09:;
vs=Reg[9];
goto *m68k_earet;
ll_m68krun_srcl0a:;
vs=Reg[10];
goto *m68k_earet;
ll_m68krun_srcl0b:;
vs=Reg[11];
goto *m68k_earet;
ll_m68krun_srcl0c:;
vs=Reg[12];
goto *m68k_earet;
ll_m68krun_srcl0d:;
vs=Reg[13];
goto *m68k_earet;
ll_m68krun_srcl0e:;
vs=Reg[14];
goto *m68k_earet;
ll_m68krun_srcl0f:;
vs=Reg[15];
goto *m68k_earet;
ll_m68krun_srcl10:;
ea=Reg[8];
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl11:;
ea=Reg[9];
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl12:;
ea=Reg[10];
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl13:;
ea=Reg[11];
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl14:;
ea=Reg[12];
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl15:;
ea=Reg[13];
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl16:;
ea=Reg[14];
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl17:;
ea=Reg[15];
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl18:;
ea=Reg[8];
Reg[8]=(ea+4);
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl19:;
ea=Reg[9];
Reg[9]=(ea+4);
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl1a:;
ea=Reg[10];
Reg[10]=(ea+4);
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl1b:;
ea=Reg[11];
Reg[11]=(ea+4);
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl1c:;
ea=Reg[12];
Reg[12]=(ea+4);
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl1d:;
ea=Reg[13];
Reg[13]=(ea+4);
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl1e:;
ea=Reg[14];
Reg[14]=(ea+4);
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl1f:;
ea=Reg[15];
Reg[15]=(ea+4);
CLeft=(CLeft-8);
goto ll_m68krun_rdl;
ll_m68krun_srcl20:;
ea=(Reg[8]-4);
Reg[8]=ea;
CLeft=(CLeft-10);
goto ll_m68krun_rdl;
ll_m68krun_srcl21:;
ea=(Reg[9]-4);
Reg[9]=ea;
CLeft=(CLeft-10);
goto ll_m68krun_rdl;
ll_m68krun_srcl22:;
ea=(Reg[10]-4);
Reg[10]=ea;
CLeft=(CLeft-10);
goto ll_m68krun_rdl;
ll_m68krun_srcl23:;
ea=(Reg[11]-4);
Reg[11]=ea;
CLeft=(CLeft-10);
goto ll_m68krun_rdl;
ll_m68krun_srcl24:;
ea=(Reg[12]-4);
Reg[12]=ea;
CLeft=(CLeft-10);
goto ll_m68krun_rdl;
ll_m68krun_srcl25:;
ea=(Reg[13]-4);
Reg[13]=ea;
CLeft=(CLeft-10);
goto ll_m68krun_rdl;
ll_m68krun_srcl26:;
ea=(Reg[14]-4);
Reg[14]=ea;
CLeft=(CLeft-10);
goto ll_m68krun_rdl;
ll_m68krun_srcl27:;
ea=(Reg[15]-4);
Reg[15]=ea;
CLeft=(CLeft-10);
goto ll_m68krun_rdl;
ll_m68krun_srcl28:;
ea=(Reg[8]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto ll_m68krun_rdl;
ll_m68krun_srcl29:;
ea=(Reg[9]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto ll_m68krun_rdl;
ll_m68krun_srcl2a:;
ea=(Reg[10]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto ll_m68krun_rdl;
ll_m68krun_srcl2b:;
ea=(Reg[11]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto ll_m68krun_rdl;
ll_m68krun_srcl2c:;
ea=(Reg[12]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto ll_m68krun_rdl;
ll_m68krun_srcl2d:;
ea=(Reg[13]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto ll_m68krun_rdl;
ll_m68krun_srcl2e:;
ea=(Reg[14]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto ll_m68krun_rdl;
ll_m68krun_srcl2f:;
ea=(Reg[15]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto ll_m68krun_rdl;
ll_m68krun_srcl30:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[8]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto ll_m68krun_rdl;
ll_m68krun_srcl31:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[9]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto ll_m68krun_rdl;
ll_m68krun_srcl32:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[10]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto ll_m68krun_rdl;
ll_m68krun_srcl33:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[11]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto ll_m68krun_rdl;
ll_m68krun_srcl34:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[12]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto ll_m68krun_rdl;
ll_m68krun_srcl35:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[13]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto ll_m68krun_rdl;
ll_m68krun_srcl36:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[14]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto ll_m68krun_rdl;
ll_m68krun_srcl37:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[15]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto ll_m68krun_rdl;
ll_m68krun_srcl38:;
ea=PeekW((PIP+xo));
xo=(xo+2);
CLeft=(CLeft-12);
goto ll_m68krun_rdl;
ll_m68krun_srcl39:;
ea=(((intptr_t)((uintptr_t)PeekU((PIP+xo))<<16))|PeekU(((PIP+xo)+2)));
xo=(xo+4);
CLeft=(CLeft-16);
goto ll_m68krun_rdl;
ll_m68krun_srcl3a:;
ea=(((PIP-PBase)+xo)+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto ll_m68krun_rdl;
ll_m68krun_srcl3b:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((((PIP-PBase)+xo)+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto ll_m68krun_rdl;
ll_m68krun_srcl3c:;
vs=(((intptr_t)((uintptr_t)PeekU((PIP+xo))<<16))|PeekU(((PIP+xo)+2)));
xo=(xo+4);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_srcl3d:;
goto ll_m68krun_illegalop;
ll_m68krun_srcl3e:;
goto ll_m68krun_illegalop;
ll_m68krun_srcl3f:;
goto ll_m68krun_illegalop;
ll_m68krun_rdl:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vs=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vs=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
goto *m68k_earet;
ll_m68krun_altb00:;
goto ll_m68krun_illegalop;
ll_m68krun_altb01:;
goto ll_m68krun_illegalop;
ll_m68krun_altb02:;
goto ll_m68krun_illegalop;
ll_m68krun_altb03:;
goto ll_m68krun_illegalop;
ll_m68krun_altb04:;
goto ll_m68krun_illegalop;
ll_m68krun_altb05:;
goto ll_m68krun_illegalop;
ll_m68krun_altb06:;
goto ll_m68krun_illegalop;
ll_m68krun_altb07:;
goto ll_m68krun_illegalop;
ll_m68krun_altb08:;
goto ll_m68krun_illegalop;
ll_m68krun_altb09:;
goto ll_m68krun_illegalop;
ll_m68krun_altb0a:;
goto ll_m68krun_illegalop;
ll_m68krun_altb0b:;
goto ll_m68krun_illegalop;
ll_m68krun_altb0c:;
goto ll_m68krun_illegalop;
ll_m68krun_altb0d:;
goto ll_m68krun_illegalop;
ll_m68krun_altb0e:;
goto ll_m68krun_illegalop;
ll_m68krun_altb0f:;
goto ll_m68krun_illegalop;
ll_m68krun_altb10:;
ea=Reg[8];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb11:;
ea=Reg[9];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb12:;
ea=Reg[10];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb13:;
ea=Reg[11];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb14:;
ea=Reg[12];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb15:;
ea=Reg[13];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb16:;
ea=Reg[14];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb17:;
ea=Reg[15];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb18:;
ea=Reg[8];
Reg[8]=(ea+1);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb19:;
ea=Reg[9];
Reg[9]=(ea+1);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb1a:;
ea=Reg[10];
Reg[10]=(ea+1);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb1b:;
ea=Reg[11];
Reg[11]=(ea+1);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb1c:;
ea=Reg[12];
Reg[12]=(ea+1);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb1d:;
ea=Reg[13];
Reg[13]=(ea+1);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb1e:;
ea=Reg[14];
Reg[14]=(ea+1);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb1f:;
ea=Reg[15];
Reg[15]=(ea+2);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altb20:;
ea=(Reg[8]-1);
Reg[8]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altb21:;
ea=(Reg[9]-1);
Reg[9]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altb22:;
ea=(Reg[10]-1);
Reg[10]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altb23:;
ea=(Reg[11]-1);
Reg[11]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altb24:;
ea=(Reg[12]-1);
Reg[12]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altb25:;
ea=(Reg[13]-1);
Reg[13]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altb26:;
ea=(Reg[14]-1);
Reg[14]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altb27:;
ea=(Reg[15]-2);
Reg[15]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altb28:;
ea=(Reg[8]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altb29:;
ea=(Reg[9]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altb2a:;
ea=(Reg[10]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altb2b:;
ea=(Reg[11]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altb2c:;
ea=(Reg[12]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altb2d:;
ea=(Reg[13]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altb2e:;
ea=(Reg[14]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altb2f:;
ea=(Reg[15]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altb30:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[8]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altb31:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[9]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altb32:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[10]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altb33:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[11]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altb34:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[12]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altb35:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[13]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altb36:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[14]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altb37:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[15]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altb38:;
ea=PeekW((PIP+xo));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altb39:;
ea=(((intptr_t)((uintptr_t)PeekU((PIP+xo))<<16))|PeekU(((PIP+xo)+2)));
xo=(xo+4);
CLeft=(CLeft-12);
goto *m68k_earet;
ll_m68krun_altb3a:;
goto ll_m68krun_illegalop;
ll_m68krun_altb3b:;
goto ll_m68krun_illegalop;
ll_m68krun_altb3c:;
goto ll_m68krun_illegalop;
ll_m68krun_altb3d:;
goto ll_m68krun_illegalop;
ll_m68krun_altb3e:;
goto ll_m68krun_illegalop;
ll_m68krun_altb3f:;
goto ll_m68krun_illegalop;
ll_m68krun_altw00:;
goto ll_m68krun_illegalop;
ll_m68krun_altw01:;
goto ll_m68krun_illegalop;
ll_m68krun_altw02:;
goto ll_m68krun_illegalop;
ll_m68krun_altw03:;
goto ll_m68krun_illegalop;
ll_m68krun_altw04:;
goto ll_m68krun_illegalop;
ll_m68krun_altw05:;
goto ll_m68krun_illegalop;
ll_m68krun_altw06:;
goto ll_m68krun_illegalop;
ll_m68krun_altw07:;
goto ll_m68krun_illegalop;
ll_m68krun_altw08:;
goto ll_m68krun_illegalop;
ll_m68krun_altw09:;
goto ll_m68krun_illegalop;
ll_m68krun_altw0a:;
goto ll_m68krun_illegalop;
ll_m68krun_altw0b:;
goto ll_m68krun_illegalop;
ll_m68krun_altw0c:;
goto ll_m68krun_illegalop;
ll_m68krun_altw0d:;
goto ll_m68krun_illegalop;
ll_m68krun_altw0e:;
goto ll_m68krun_illegalop;
ll_m68krun_altw0f:;
goto ll_m68krun_illegalop;
ll_m68krun_altw10:;
ea=Reg[8];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw11:;
ea=Reg[9];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw12:;
ea=Reg[10];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw13:;
ea=Reg[11];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw14:;
ea=Reg[12];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw15:;
ea=Reg[13];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw16:;
ea=Reg[14];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw17:;
ea=Reg[15];
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw18:;
ea=Reg[8];
Reg[8]=(ea+2);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw19:;
ea=Reg[9];
Reg[9]=(ea+2);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw1a:;
ea=Reg[10];
Reg[10]=(ea+2);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw1b:;
ea=Reg[11];
Reg[11]=(ea+2);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw1c:;
ea=Reg[12];
Reg[12]=(ea+2);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw1d:;
ea=Reg[13];
Reg[13]=(ea+2);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw1e:;
ea=Reg[14];
Reg[14]=(ea+2);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw1f:;
ea=Reg[15];
Reg[15]=(ea+2);
CLeft=(CLeft-4);
goto *m68k_earet;
ll_m68krun_altw20:;
ea=(Reg[8]-2);
Reg[8]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altw21:;
ea=(Reg[9]-2);
Reg[9]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altw22:;
ea=(Reg[10]-2);
Reg[10]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altw23:;
ea=(Reg[11]-2);
Reg[11]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altw24:;
ea=(Reg[12]-2);
Reg[12]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altw25:;
ea=(Reg[13]-2);
Reg[13]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altw26:;
ea=(Reg[14]-2);
Reg[14]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altw27:;
ea=(Reg[15]-2);
Reg[15]=ea;
CLeft=(CLeft-6);
goto *m68k_earet;
ll_m68krun_altw28:;
ea=(Reg[8]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altw29:;
ea=(Reg[9]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altw2a:;
ea=(Reg[10]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altw2b:;
ea=(Reg[11]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altw2c:;
ea=(Reg[12]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altw2d:;
ea=(Reg[13]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altw2e:;
ea=(Reg[14]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altw2f:;
ea=(Reg[15]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altw30:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[8]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altw31:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[9]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altw32:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[10]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altw33:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[11]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altw34:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[12]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altw35:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[13]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altw36:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[14]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altw37:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[15]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altw38:;
ea=PeekW((PIP+xo));
xo=(xo+2);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altw39:;
ea=(((intptr_t)((uintptr_t)PeekU((PIP+xo))<<16))|PeekU(((PIP+xo)+2)));
xo=(xo+4);
CLeft=(CLeft-12);
goto *m68k_earet;
ll_m68krun_altw3a:;
goto ll_m68krun_illegalop;
ll_m68krun_altw3b:;
goto ll_m68krun_illegalop;
ll_m68krun_altw3c:;
goto ll_m68krun_illegalop;
ll_m68krun_altw3d:;
goto ll_m68krun_illegalop;
ll_m68krun_altw3e:;
goto ll_m68krun_illegalop;
ll_m68krun_altw3f:;
goto ll_m68krun_illegalop;
ll_m68krun_altl00:;
goto ll_m68krun_illegalop;
ll_m68krun_altl01:;
goto ll_m68krun_illegalop;
ll_m68krun_altl02:;
goto ll_m68krun_illegalop;
ll_m68krun_altl03:;
goto ll_m68krun_illegalop;
ll_m68krun_altl04:;
goto ll_m68krun_illegalop;
ll_m68krun_altl05:;
goto ll_m68krun_illegalop;
ll_m68krun_altl06:;
goto ll_m68krun_illegalop;
ll_m68krun_altl07:;
goto ll_m68krun_illegalop;
ll_m68krun_altl08:;
goto ll_m68krun_illegalop;
ll_m68krun_altl09:;
goto ll_m68krun_illegalop;
ll_m68krun_altl0a:;
goto ll_m68krun_illegalop;
ll_m68krun_altl0b:;
goto ll_m68krun_illegalop;
ll_m68krun_altl0c:;
goto ll_m68krun_illegalop;
ll_m68krun_altl0d:;
goto ll_m68krun_illegalop;
ll_m68krun_altl0e:;
goto ll_m68krun_illegalop;
ll_m68krun_altl0f:;
goto ll_m68krun_illegalop;
ll_m68krun_altl10:;
ea=Reg[8];
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl11:;
ea=Reg[9];
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl12:;
ea=Reg[10];
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl13:;
ea=Reg[11];
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl14:;
ea=Reg[12];
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl15:;
ea=Reg[13];
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl16:;
ea=Reg[14];
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl17:;
ea=Reg[15];
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl18:;
ea=Reg[8];
Reg[8]=(ea+4);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl19:;
ea=Reg[9];
Reg[9]=(ea+4);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl1a:;
ea=Reg[10];
Reg[10]=(ea+4);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl1b:;
ea=Reg[11];
Reg[11]=(ea+4);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl1c:;
ea=Reg[12];
Reg[12]=(ea+4);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl1d:;
ea=Reg[13];
Reg[13]=(ea+4);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl1e:;
ea=Reg[14];
Reg[14]=(ea+4);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl1f:;
ea=Reg[15];
Reg[15]=(ea+4);
CLeft=(CLeft-8);
goto *m68k_earet;
ll_m68krun_altl20:;
ea=(Reg[8]-4);
Reg[8]=ea;
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altl21:;
ea=(Reg[9]-4);
Reg[9]=ea;
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altl22:;
ea=(Reg[10]-4);
Reg[10]=ea;
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altl23:;
ea=(Reg[11]-4);
Reg[11]=ea;
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altl24:;
ea=(Reg[12]-4);
Reg[12]=ea;
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altl25:;
ea=(Reg[13]-4);
Reg[13]=ea;
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altl26:;
ea=(Reg[14]-4);
Reg[14]=ea;
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altl27:;
ea=(Reg[15]-4);
Reg[15]=ea;
CLeft=(CLeft-10);
goto *m68k_earet;
ll_m68krun_altl28:;
ea=(Reg[8]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto *m68k_earet;
ll_m68krun_altl29:;
ea=(Reg[9]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto *m68k_earet;
ll_m68krun_altl2a:;
ea=(Reg[10]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto *m68k_earet;
ll_m68krun_altl2b:;
ea=(Reg[11]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto *m68k_earet;
ll_m68krun_altl2c:;
ea=(Reg[12]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto *m68k_earet;
ll_m68krun_altl2d:;
ea=(Reg[13]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto *m68k_earet;
ll_m68krun_altl2e:;
ea=(Reg[14]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto *m68k_earet;
ll_m68krun_altl2f:;
ea=(Reg[15]+PeekW((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-12);
goto *m68k_earet;
ll_m68krun_altl30:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[8]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto *m68k_earet;
ll_m68krun_altl31:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[9]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto *m68k_earet;
ll_m68krun_altl32:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[10]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto *m68k_earet;
ll_m68krun_altl33:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[11]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto *m68k_earet;
ll_m68krun_altl34:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[12]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto *m68k_earet;
ll_m68krun_altl35:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[13]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto *m68k_earet;
ll_m68krun_altl36:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[14]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto *m68k_earet;
ll_m68krun_altl37:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[15]+t)+PeekB((PIP+xo)));
xo=(xo+2);
CLeft=(CLeft-14);
goto *m68k_earet;
ll_m68krun_altl38:;
ea=PeekW((PIP+xo));
xo=(xo+2);
CLeft=(CLeft-12);
goto *m68k_earet;
ll_m68krun_altl39:;
ea=(((intptr_t)((uintptr_t)PeekU((PIP+xo))<<16))|PeekU(((PIP+xo)+2)));
xo=(xo+4);
CLeft=(CLeft-16);
goto *m68k_earet;
ll_m68krun_altl3a:;
goto ll_m68krun_illegalop;
ll_m68krun_altl3b:;
goto ll_m68krun_illegalop;
ll_m68krun_altl3c:;
goto ll_m68krun_illegalop;
ll_m68krun_altl3d:;
goto ll_m68krun_illegalop;
ll_m68krun_altl3e:;
goto ll_m68krun_illegalop;
ll_m68krun_altl3f:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl00:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl01:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl02:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl03:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl04:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl05:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl06:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl07:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl08:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl09:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl0a:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl0b:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl0c:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl0d:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl0e:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl0f:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl10:;
ea=Reg[8];
goto *m68k_earet;
ll_m68krun_ctl11:;
ea=Reg[9];
goto *m68k_earet;
ll_m68krun_ctl12:;
ea=Reg[10];
goto *m68k_earet;
ll_m68krun_ctl13:;
ea=Reg[11];
goto *m68k_earet;
ll_m68krun_ctl14:;
ea=Reg[12];
goto *m68k_earet;
ll_m68krun_ctl15:;
ea=Reg[13];
goto *m68k_earet;
ll_m68krun_ctl16:;
ea=Reg[14];
goto *m68k_earet;
ll_m68krun_ctl17:;
ea=Reg[15];
goto *m68k_earet;
ll_m68krun_ctl18:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl19:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl1a:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl1b:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl1c:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl1d:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl1e:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl1f:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl20:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl21:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl22:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl23:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl24:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl25:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl26:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl27:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl28:;
ea=(Reg[8]+PeekW((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl29:;
ea=(Reg[9]+PeekW((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl2a:;
ea=(Reg[10]+PeekW((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl2b:;
ea=(Reg[11]+PeekW((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl2c:;
ea=(Reg[12]+PeekW((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl2d:;
ea=(Reg[13]+PeekW((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl2e:;
ea=(Reg[14]+PeekW((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl2f:;
ea=(Reg[15]+PeekW((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl30:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[8]+t)+PeekB((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl31:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[9]+t)+PeekB((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl32:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[10]+t)+PeekB((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl33:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[11]+t)+PeekB((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl34:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[12]+t)+PeekB((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl35:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[13]+t)+PeekB((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl36:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[14]+t)+PeekB((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl37:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[15]+t)+PeekB((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl38:;
ea=PeekW((PIP+xo));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl39:;
ea=(((intptr_t)((uintptr_t)PeekU((PIP+xo))<<16))|PeekU(((PIP+xo)+2)));
xo=(xo+4);
goto *m68k_earet;
ll_m68krun_ctl3a:;
ea=(((PIP-PBase)+xo)+PeekW((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl3b:;
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((((PIP-PBase)+xo)+t)+PeekB((PIP+xo)));
xo=(xo+2);
goto *m68k_earet;
ll_m68krun_ctl3c:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl3d:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl3e:;
goto ll_m68krun_illegalop;
ll_m68krun_ctl3f:;
goto ll_m68krun_illegalop;
ll_m68krun_moveb0:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s1;
}
m68k_earet = &&ll_m68krun_s1;
goto *m68k_srcb[op & 63];
ll_m68krun_s1:;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vs);
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_moveb2:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s2;
}
m68k_earet = &&ll_m68krun_s2;
goto *m68k_srcb[op & 63];
ll_m68krun_s2:;
rg=(8+(((intptr_t)op>>9)&7));
ea=Reg[rg];
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vs);
}else{
M68kWr8(ea,vs);
}
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me3:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-4);
FN=((intptr_t)((uintptr_t)(((intptr_t)vs>>15)&1)<<31));
FZ=(vs&65535);
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_moveb3:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s4;
}
m68k_earet = &&ll_m68krun_s4;
goto *m68k_srcb[op & 63];
ll_m68krun_s4:;
rg=(8+(((intptr_t)op>>9)&7));
ea=Reg[rg];
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vs);
}else{
M68kWr8(ea,vs);
}
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
if((rg==15)){
Reg[rg]=(ea+2);
}else{
Reg[rg]=(ea+1);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me5:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-4);
FN=((intptr_t)((uintptr_t)(((intptr_t)vs>>15)&1)<<31));
FZ=(vs&65535);
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_moveb4:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s6;
}
m68k_earet = &&ll_m68krun_s6;
goto *m68k_srcb[op & 63];
ll_m68krun_s6:;
rg=(8+(((intptr_t)op>>9)&7));
if((rg==15)){
ea=(Reg[rg]-2);
}else{
ea=(Reg[rg]-1);
}
Reg[rg]=ea;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vs);
}else{
M68kWr8(ea,vs);
}
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me7:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-6);
AePc=(AePc+2);
if((((SrHi&8192)==0)&&(FC>=0))){
AeCode=(AeCode|8);
}
CLeft=(CLeft-2);
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_moveb5:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s8;
}
m68k_earet = &&ll_m68krun_s8;
goto *m68k_srcb[op & 63];
ll_m68krun_s8:;
rg=(8+(((intptr_t)op>>9)&7));
ea=(Reg[rg]+PeekW((PIP+xo)));
xo=(xo+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vs);
}else{
M68kWr8(ea,vs);
}
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me9:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-8);
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_moveb6:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s10;
}
m68k_earet = &&ll_m68krun_s10;
goto *m68k_srcb[op & 63];
ll_m68krun_s10:;
rg=(8+(((intptr_t)op>>9)&7));
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[rg]+t)+PeekB((PIP+xo)));
xo=(xo+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vs);
}else{
M68kWr8(ea,vs);
}
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me11:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-10);
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_moveb70:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s12;
}
m68k_earet = &&ll_m68krun_s12;
goto *m68k_srcb[op & 63];
ll_m68krun_s12:;
rg=(8+(((intptr_t)op>>9)&7));
ea=PeekW((PIP+xo));
xo=(xo+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vs);
}else{
M68kWr8(ea,vs);
}
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me13:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-8);
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_moveb71:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s14;
}
m68k_earet = &&ll_m68krun_s14;
goto *m68k_srcb[op & 63];
ll_m68krun_s14:;
rg=(8+(((intptr_t)op>>9)&7));
ea=(((intptr_t)((uintptr_t)PeekU((PIP+xo))<<16))|PeekU(((PIP+xo)+2)));
xo=(xo+4);
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vs);
}else{
M68kWr8(ea,vs);
}
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me15:;
AePc=(((PIP-PBase)+xo)-2);
if((((op&56)>=16)&&((op&63)!=60))){
CLeft=(CLeft-8);
}else{
CLeft=(CLeft-12);
}
if((((op&56)>=16)&&((op&63)!=60))){
AePc=(AePc-2);
FN=((intptr_t)((uintptr_t)(((intptr_t)vs>>15)&1)<<31));
FZ=(vs&65535);
FV=0;
FC=0;
}else{
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
}
goto ll_m68krun_addrerrp;
ll_m68krun_movew0:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s16;
}
m68k_earet = &&ll_m68krun_s16;
goto *m68k_srcw[op & 63];
ll_m68krun_s16:;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vs);
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movew1:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s17;
}
m68k_earet = &&ll_m68krun_s17;
goto *m68k_srcw[op & 63];
ll_m68krun_s17:;
Reg[(8+(((intptr_t)op>>9)&7))]=((intptr_t)((intptr_t)((uintptr_t)vs<<16))>>16);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movew2:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s18;
}
m68k_earet = &&ll_m68krun_s18;
goto *m68k_srcw[op & 63];
ll_m68krun_s18:;
rg=(8+(((intptr_t)op>>9)&7));
ea=Reg[rg];
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vs);
}else{
AeAddr=ea;
M68kWr16(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me19;
}
}
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me19:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-4);
FN=((intptr_t)((uintptr_t)(((intptr_t)vs>>15)&1)<<31));
FZ=(vs&65535);
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movew3:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s20;
}
m68k_earet = &&ll_m68krun_s20;
goto *m68k_srcw[op & 63];
ll_m68krun_s20:;
rg=(8+(((intptr_t)op>>9)&7));
ea=Reg[rg];
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vs);
}else{
AeAddr=ea;
M68kWr16(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me21;
}
}
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
Reg[rg]=(ea+2);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me21:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-4);
FN=((intptr_t)((uintptr_t)(((intptr_t)vs>>15)&1)<<31));
FZ=(vs&65535);
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movew4:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s22;
}
m68k_earet = &&ll_m68krun_s22;
goto *m68k_srcw[op & 63];
ll_m68krun_s22:;
rg=(8+(((intptr_t)op>>9)&7));
ea=(Reg[rg]-2);
Reg[rg]=ea;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vs);
}else{
AeAddr=ea;
M68kWr16(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me23;
}
}
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me23:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-6);
AePc=(AePc+2);
if((((SrHi&8192)==0)&&(FC>=0))){
AeCode=(AeCode|8);
}
CLeft=(CLeft-2);
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movew5:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s24;
}
m68k_earet = &&ll_m68krun_s24;
goto *m68k_srcw[op & 63];
ll_m68krun_s24:;
rg=(8+(((intptr_t)op>>9)&7));
ea=(Reg[rg]+PeekW((PIP+xo)));
xo=(xo+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vs);
}else{
AeAddr=ea;
M68kWr16(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me25;
}
}
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me25:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-8);
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movew6:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s26;
}
m68k_earet = &&ll_m68krun_s26;
goto *m68k_srcw[op & 63];
ll_m68krun_s26:;
rg=(8+(((intptr_t)op>>9)&7));
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[rg]+t)+PeekB((PIP+xo)));
xo=(xo+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vs);
}else{
AeAddr=ea;
M68kWr16(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me27;
}
}
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me27:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-10);
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movew70:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s28;
}
m68k_earet = &&ll_m68krun_s28;
goto *m68k_srcw[op & 63];
ll_m68krun_s28:;
rg=(8+(((intptr_t)op>>9)&7));
ea=PeekW((PIP+xo));
xo=(xo+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vs);
}else{
AeAddr=ea;
M68kWr16(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me29;
}
}
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me29:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-8);
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movew71:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s30;
}
m68k_earet = &&ll_m68krun_s30;
goto *m68k_srcw[op & 63];
ll_m68krun_s30:;
rg=(8+(((intptr_t)op>>9)&7));
ea=(((intptr_t)((uintptr_t)PeekU((PIP+xo))<<16))|PeekU(((PIP+xo)+2)));
xo=(xo+4);
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vs);
}else{
AeAddr=ea;
M68kWr16(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me31;
}
}
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me31:;
AePc=(((PIP-PBase)+xo)-2);
if((((op&56)>=16)&&((op&63)!=60))){
CLeft=(CLeft-8);
}else{
CLeft=(CLeft-12);
}
if((((op&56)>=16)&&((op&63)!=60))){
AePc=(AePc-2);
FN=((intptr_t)((uintptr_t)(((intptr_t)vs>>15)&1)<<31));
FZ=(vs&65535);
FV=0;
FC=0;
}else{
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
}
goto ll_m68krun_addrerrp;
ll_m68krun_movel0:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s32;
}
m68k_earet = &&ll_m68krun_s32;
goto *m68k_srcl[op & 63];
ll_m68krun_s32:;
Reg[(((intptr_t)op>>9)&7)]=vs;
FZ=vs;
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movel1:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s33;
}
m68k_earet = &&ll_m68krun_s33;
goto *m68k_srcl[op & 63];
ll_m68krun_s33:;
Reg[(8+(((intptr_t)op>>9)&7))]=vs;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movel2:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s34;
}
m68k_earet = &&ll_m68krun_s34;
goto *m68k_srcl[op & 63];
ll_m68krun_s34:;
rg=(8+(((intptr_t)op>>9)&7));
ea=Reg[rg];
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vs>>16));
PokeU((u+2),vs);
}else{
AeAddr=ea;
M68kWr32(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me35;
}
}
FZ=vs;
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me35:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-8);
FZ=vs;
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movel3:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s36;
}
m68k_earet = &&ll_m68krun_s36;
goto *m68k_srcl[op & 63];
ll_m68krun_s36:;
rg=(8+(((intptr_t)op>>9)&7));
ea=Reg[rg];
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vs>>16));
PokeU((u+2),vs);
}else{
AeAddr=ea;
M68kWr32(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me37;
}
}
FZ=vs;
FN=FZ;
FV=0;
FC=0;
Reg[rg]=(ea+4);
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me37:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-8);
FZ=vs;
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movel4:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s38;
}
m68k_earet = &&ll_m68krun_s38;
goto *m68k_srcl[op & 63];
ll_m68krun_s38:;
rg=(8+(((intptr_t)op>>9)&7));
ea=(Reg[rg]-4);
Reg[rg]=ea;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vs>>16));
PokeU((u+2),vs);
}else{
AeAddr=ea;
M68kWr32(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me39;
}
}
FZ=vs;
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me39:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-12);
AePc=(AePc+2);
Reg[rg]=(ea+2);
AeAddr=(ea+2);
FZ=vs;
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movel5:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s40;
}
m68k_earet = &&ll_m68krun_s40;
goto *m68k_srcl[op & 63];
ll_m68krun_s40:;
rg=(8+(((intptr_t)op>>9)&7));
ea=(Reg[rg]+PeekW((PIP+xo)));
xo=(xo+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vs>>16));
PokeU((u+2),vs);
}else{
AeAddr=ea;
M68kWr32(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me41;
}
}
FZ=vs;
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me41:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-12);
FZ=vs;
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movel6:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s42;
}
m68k_earet = &&ll_m68krun_s42;
goto *m68k_srcl[op & 63];
ll_m68krun_s42:;
rg=(8+(((intptr_t)op>>9)&7));
u=PeekU((PIP+xo));
if((u&2048)){
t=Reg[(((intptr_t)u>>12)&15)];
}else{
t=PeekW((((intptr_t)&Reg[0])+(((intptr_t)u>>10)&60)));
}
ea=((Reg[rg]+t)+PeekB((PIP+xo)));
xo=(xo+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vs>>16));
PokeU((u+2),vs);
}else{
AeAddr=ea;
M68kWr32(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me43;
}
}
FZ=vs;
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-18);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me43:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-14);
FZ=vs;
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movel70:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s44;
}
m68k_earet = &&ll_m68krun_s44;
goto *m68k_srcl[op & 63];
ll_m68krun_s44:;
rg=(8+(((intptr_t)op>>9)&7));
ea=PeekW((PIP+xo));
xo=(xo+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vs>>16));
PokeU((u+2),vs);
}else{
AeAddr=ea;
M68kWr32(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me45;
}
}
FZ=vs;
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me45:;
AePc=(((PIP-PBase)+xo)-2);
CLeft=(CLeft-12);
FZ=vs;
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_movel71:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s46;
}
m68k_earet = &&ll_m68krun_s46;
goto *m68k_srcl[op & 63];
ll_m68krun_s46:;
rg=(8+(((intptr_t)op>>9)&7));
ea=(((intptr_t)((uintptr_t)PeekU((PIP+xo))<<16))|PeekU(((PIP+xo)+2)));
xo=(xo+4);
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vs>>16));
PokeU((u+2),vs);
}else{
AeAddr=ea;
M68kWr32(ea,vs);
if((AErr!=0)){
goto ll_m68krun_me47;
}
}
FZ=vs;
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-20);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_me47:;
AePc=(((PIP-PBase)+xo)-2);
if((((op&56)>=16)&&((op&63)!=60))){
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-16);
}
if((((op&56)>=16)&&((op&63)!=60))){
AePc=(AePc-2);
}
FZ=vs;
FN=FZ;
FV=0;
FC=0;
goto ll_m68krun_addrerrp;
ll_m68krun_orib:;
op=PeekU(PIP);
xo=2;
if(((op&63)==60)){
goto ll_m68krun_oriccr;
}
vs=PeekA((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m48;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd|vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m48:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a49;
goto *m68k_altb[op & 63];
ll_m68krun_a49:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=(vd|vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_oriccr:;
vs=PeekU((PIP+2));
x=M68kGetSR();
vs=(vs&255);
x=(x|vs);
M68kSetCCR(x);
xo=4;
CLeft=(CLeft-20);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_oriw:;
op=PeekU(PIP);
xo=2;
if(((op&63)==60)){
goto ll_m68krun_orisr;
}
vs=PeekU((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m50;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd|vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m50:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a51;
goto *m68k_altw[op & 63];
ll_m68krun_a51:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd|vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_orisr:;
if(((SrHi&8192)==0)){
goto ll_m68krun_privviol;
}
vs=PeekU((PIP+2));
x=M68kGetSR();
x=(x|vs);
M68kSetSR(x);
xo=4;
CLeft=(CLeft-20);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_oril:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)((uintptr_t)PeekU((PIP+2))<<16))|PeekU((PIP+4)));
xo=6;
if(((op&56)!=0)){
goto ll_m68krun_m52;
}
vd=Reg[(op&7)];
vr=(vd|vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
Reg[(op&7)]=vr;
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m52:;
CLeft=(CLeft-8);
m68k_earet = &&ll_m68krun_a53;
goto *m68k_altl[op & 63];
ll_m68krun_a53:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd|vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_andib:;
op=PeekU(PIP);
xo=2;
if(((op&63)==60)){
goto ll_m68krun_andiccr;
}
vs=PeekA((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m54;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd&vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m54:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a55;
goto *m68k_altb[op & 63];
ll_m68krun_a55:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=(vd&vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_andiccr:;
vs=PeekU((PIP+2));
x=M68kGetSR();
vs=((vs&255)|65280);
x=(x&vs);
M68kSetCCR(x);
xo=4;
CLeft=(CLeft-20);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_andiw:;
op=PeekU(PIP);
xo=2;
if(((op&63)==60)){
goto ll_m68krun_andisr;
}
vs=PeekU((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m56;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd&vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m56:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a57;
goto *m68k_altw[op & 63];
ll_m68krun_a57:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd&vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_andisr:;
if(((SrHi&8192)==0)){
goto ll_m68krun_privviol;
}
vs=PeekU((PIP+2));
x=M68kGetSR();
x=(x&vs);
M68kSetSR(x);
xo=4;
CLeft=(CLeft-20);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_andil:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)((uintptr_t)PeekU((PIP+2))<<16))|PeekU((PIP+4)));
xo=6;
if(((op&56)!=0)){
goto ll_m68krun_m58;
}
vd=Reg[(op&7)];
vr=(vd&vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
Reg[(op&7)]=vr;
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m58:;
CLeft=(CLeft-8);
m68k_earet = &&ll_m68krun_a59;
goto *m68k_altl[op & 63];
ll_m68krun_a59:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd&vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subib:;
op=PeekU(PIP);
xo=2;
vs=PeekA((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m60;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m60:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a61;
goto *m68k_altb[op & 63];
ll_m68krun_a61:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subiw:;
op=PeekU(PIP);
xo=2;
vs=PeekU((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m62;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m62:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a63;
goto *m68k_altw[op & 63];
ll_m68krun_a63:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subil:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)((uintptr_t)PeekU((PIP+2))<<16))|PeekU((PIP+4)));
xo=6;
if(((op&56)!=0)){
goto ll_m68krun_m64;
}
vd=Reg[(op&7)];
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
Reg[(op&7)]=vr;
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m64:;
CLeft=(CLeft-8);
m68k_earet = &&ll_m68krun_a65;
goto *m68k_altl[op & 63];
ll_m68krun_a65:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addib:;
op=PeekU(PIP);
xo=2;
vs=PeekA((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m66;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<24));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<24));
FX=FC;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m66:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a67;
goto *m68k_altb[op & 63];
ll_m68krun_a67:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<24));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<24));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addiw:;
op=PeekU(PIP);
xo=2;
vs=PeekU((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m68;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<16));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<16));
FX=FC;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m68:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a69;
goto *m68k_altw[op & 63];
ll_m68krun_a69:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<16));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<16));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addil:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)((uintptr_t)PeekU((PIP+2))<<16))|PeekU((PIP+4)));
xo=6;
if(((op&56)!=0)){
goto ll_m68krun_m70;
}
vd=Reg[(op&7)];
vr=(vd+vs);
FZ=vr;
FN=FZ;
FV=((vs^vr)&(vd^vr));
FC=((vs&vd)|((vs|vd)&(~vr)));
FX=FC;
Reg[(op&7)]=vr;
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m70:;
CLeft=(CLeft-8);
m68k_earet = &&ll_m68krun_a71;
goto *m68k_altl[op & 63];
ll_m68krun_a71:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd+vs);
FZ=vr;
FN=FZ;
FV=((vs^vr)&(vd^vr));
FC=((vs&vd)|((vs|vd)&(~vr)));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_eorib:;
op=PeekU(PIP);
xo=2;
if(((op&63)==60)){
goto ll_m68krun_eoriccr;
}
vs=PeekA((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m72;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd^vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m72:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a73;
goto *m68k_altb[op & 63];
ll_m68krun_a73:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=(vd^vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_eoriccr:;
vs=PeekU((PIP+2));
x=M68kGetSR();
vs=(vs&255);
x=(x^vs);
M68kSetCCR(x);
xo=4;
CLeft=(CLeft-20);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_eoriw:;
op=PeekU(PIP);
xo=2;
if(((op&63)==60)){
goto ll_m68krun_eorisr;
}
vs=PeekU((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m74;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd^vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m74:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a75;
goto *m68k_altw[op & 63];
ll_m68krun_a75:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd^vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_eorisr:;
if(((SrHi&8192)==0)){
goto ll_m68krun_privviol;
}
vs=PeekU((PIP+2));
x=M68kGetSR();
x=(x^vs);
M68kSetSR(x);
xo=4;
CLeft=(CLeft-20);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_eoril:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)((uintptr_t)PeekU((PIP+2))<<16))|PeekU((PIP+4)));
xo=6;
if(((op&56)!=0)){
goto ll_m68krun_m76;
}
vd=Reg[(op&7)];
vr=(vd^vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
Reg[(op&7)]=vr;
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m76:;
CLeft=(CLeft-8);
m68k_earet = &&ll_m68krun_a77;
goto *m68k_altl[op & 63];
ll_m68krun_a77:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd^vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpib:;
op=PeekU(PIP);
xo=2;
vs=PeekA((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m78;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m78:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a79;
goto *m68k_altb[op & 63];
ll_m68krun_a79:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpiw:;
op=PeekU(PIP);
xo=2;
vs=PeekU((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m80;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m80:;
CLeft=(CLeft-4);
m68k_earet = &&ll_m68krun_a81;
goto *m68k_altw[op & 63];
ll_m68krun_a81:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpil:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)((uintptr_t)PeekU((PIP+2))<<16))|PeekU((PIP+4)));
xo=6;
if(((op&56)!=0)){
goto ll_m68krun_m82;
}
vd=Reg[(op&7)];
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m82:;
CLeft=(CLeft-8);
m68k_earet = &&ll_m68krun_a83;
goto *m68k_altl[op & 63];
ll_m68krun_a83:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_btsti:;
op=PeekU(PIP);
xo=2;
vs=PeekU((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m84;
}
x=(vs&31);
vd=Reg[(op&7)];
FZ=(((intptr_t)vd>>x)&1);
CLeft=(CLeft-10);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m84:;
x=(vs&7);
if(((op&63)==60)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s85;
goto *m68k_srcb[op & 63];
ll_m68krun_s85:;
FZ=(((intptr_t)vs>>x)&1);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bchgi:;
op=PeekU(PIP);
xo=2;
vs=PeekU((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m86;
}
x=(vs&31);
vd=Reg[(op&7)];
FZ=(((intptr_t)vd>>x)&1);
Reg[(op&7)]=(vd^((intptr_t)((uintptr_t)1<<x)));
CLeft=(CLeft-10);
if((x>15)){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m86:;
x=(vs&7);
y=vs;
m68k_earet = &&ll_m68krun_a87;
goto *m68k_altb[op & 63];
ll_m68krun_a87:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
FZ=(((intptr_t)vd>>(y&7))&1);
vr=(vd^((intptr_t)((uintptr_t)1<<(y&7))));
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bclri:;
op=PeekU(PIP);
xo=2;
vs=PeekU((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m88;
}
x=(vs&31);
vd=Reg[(op&7)];
FZ=(((intptr_t)vd>>x)&1);
Reg[(op&7)]=(vd&(~((intptr_t)((uintptr_t)1<<x))));
CLeft=(CLeft-12);
if((x>15)){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m88:;
x=(vs&7);
y=vs;
m68k_earet = &&ll_m68krun_a89;
goto *m68k_altb[op & 63];
ll_m68krun_a89:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
FZ=(((intptr_t)vd>>(y&7))&1);
vr=(vd&(~((intptr_t)((uintptr_t)1<<(y&7)))));
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bseti:;
op=PeekU(PIP);
xo=2;
vs=PeekU((PIP+2));
xo=4;
if(((op&56)!=0)){
goto ll_m68krun_m90;
}
x=(vs&31);
vd=Reg[(op&7)];
FZ=(((intptr_t)vd>>x)&1);
Reg[(op&7)]=(vd|((intptr_t)((uintptr_t)1<<x)));
CLeft=(CLeft-10);
if((x>15)){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m90:;
x=(vs&7);
y=vs;
m68k_earet = &&ll_m68krun_a91;
goto *m68k_altb[op & 63];
ll_m68krun_a91:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
FZ=(((intptr_t)vd>>(y&7))&1);
vr=(vd|((intptr_t)((uintptr_t)1<<(y&7))));
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_btstd:;
op=PeekU(PIP);
xo=2;
if(((op&56)==8)){
goto ll_m68krun_movep92;
}
vs=Reg[(((intptr_t)op>>9)&7)];
if(((op&56)!=0)){
goto ll_m68krun_m93;
}
x=(vs&31);
vd=Reg[(op&7)];
FZ=(((intptr_t)vd>>x)&1);
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m93:;
x=(vs&7);
m68k_earet = &&ll_m68krun_s94;
goto *m68k_srcb[op & 63];
ll_m68krun_s94:;
FZ=(((intptr_t)vs>>x)&1);
CLeft=(CLeft-4);
if(((op&63)==60)){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movep92:;
ea=(Reg[(8+(op&7))]+PeekW((PIP+2)));
xo=4;
rg=(((intptr_t)op>>9)&7);
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
x=PeekA((t+((ea&1048575)^1)));
}else{
x=M68kRd8(ea);
}
ea=(ea+2);
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
y=PeekA((t+((ea&1048575)^1)));
}else{
y=M68kRd8(ea);
}
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)rg<<2))),(((intptr_t)((uintptr_t)x<<8))|y));
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bchgd:;
op=PeekU(PIP);
xo=2;
if(((op&56)==8)){
goto ll_m68krun_movep95;
}
vs=Reg[(((intptr_t)op>>9)&7)];
if(((op&56)!=0)){
goto ll_m68krun_m96;
}
x=(vs&31);
vd=Reg[(op&7)];
FZ=(((intptr_t)vd>>x)&1);
Reg[(op&7)]=(vd^((intptr_t)((uintptr_t)1<<x)));
CLeft=(CLeft-6);
if((x>15)){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m96:;
x=(vs&7);
y=vs;
m68k_earet = &&ll_m68krun_a97;
goto *m68k_altb[op & 63];
ll_m68krun_a97:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
FZ=(((intptr_t)vd>>(y&7))&1);
vr=(vd^((intptr_t)((uintptr_t)1<<(y&7))));
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movep95:;
ea=(Reg[(8+(op&7))]+PeekW((PIP+2)));
xo=4;
rg=(((intptr_t)op>>9)&7);
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
x=PeekA((t+((ea&1048575)^1)));
}else{
x=M68kRd8(ea);
}
ea=(ea+2);
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
y=PeekA((t+((ea&1048575)^1)));
}else{
y=M68kRd8(ea);
}
vr=(((intptr_t)((uintptr_t)x<<8))|y);
ea=(ea+2);
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
x=PeekA((t+((ea&1048575)^1)));
}else{
x=M68kRd8(ea);
}
ea=(ea+2);
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
y=PeekA((t+((ea&1048575)^1)));
}else{
y=M68kRd8(ea);
}
Reg[rg]=((((intptr_t)((uintptr_t)vr<<16))|((intptr_t)((uintptr_t)x<<8)))|y);
CLeft=(CLeft-24);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bclrd:;
op=PeekU(PIP);
xo=2;
if(((op&56)==8)){
goto ll_m68krun_movep98;
}
vs=Reg[(((intptr_t)op>>9)&7)];
if(((op&56)!=0)){
goto ll_m68krun_m99;
}
x=(vs&31);
vd=Reg[(op&7)];
FZ=(((intptr_t)vd>>x)&1);
Reg[(op&7)]=(vd&(~((intptr_t)((uintptr_t)1<<x))));
CLeft=(CLeft-8);
if((x>15)){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m99:;
x=(vs&7);
y=vs;
m68k_earet = &&ll_m68krun_a100;
goto *m68k_altb[op & 63];
ll_m68krun_a100:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
FZ=(((intptr_t)vd>>(y&7))&1);
vr=(vd&(~((intptr_t)((uintptr_t)1<<(y&7)))));
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movep98:;
ea=(Reg[(8+(op&7))]+PeekW((PIP+2)));
xo=4;
rg=(((intptr_t)op>>9)&7);
vs=Reg[rg];
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),((intptr_t)vs>>8));
}else{
M68kWr8(ea,((intptr_t)vs>>8));
}
ea=(ea+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vs);
}else{
M68kWr8(ea,vs);
}
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bsetd:;
op=PeekU(PIP);
xo=2;
if(((op&56)==8)){
goto ll_m68krun_movep101;
}
vs=Reg[(((intptr_t)op>>9)&7)];
if(((op&56)!=0)){
goto ll_m68krun_m102;
}
x=(vs&31);
vd=Reg[(op&7)];
FZ=(((intptr_t)vd>>x)&1);
Reg[(op&7)]=(vd|((intptr_t)((uintptr_t)1<<x)));
CLeft=(CLeft-6);
if((x>15)){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m102:;
x=(vs&7);
y=vs;
m68k_earet = &&ll_m68krun_a103;
goto *m68k_altb[op & 63];
ll_m68krun_a103:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
FZ=(((intptr_t)vd>>(y&7))&1);
vr=(vd|((intptr_t)((uintptr_t)1<<(y&7))));
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movep101:;
ea=(Reg[(8+(op&7))]+PeekW((PIP+2)));
xo=4;
rg=(((intptr_t)op>>9)&7);
vs=Reg[rg];
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),((intptr_t)vs>>24));
}else{
M68kWr8(ea,((intptr_t)vs>>24));
}
ea=(ea+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),((intptr_t)vs>>16));
}else{
M68kWr8(ea,((intptr_t)vs>>16));
}
ea=(ea+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),((intptr_t)vs>>8));
}else{
M68kWr8(ea,((intptr_t)vs>>8));
}
ea=(ea+2);
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vs);
}else{
M68kWr8(ea,vs);
}
CLeft=(CLeft-24);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_negxb:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m104;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vs=vd;
vd=0;
vr=((0-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<24)));
FN=((intptr_t)((uintptr_t)vr<<24));
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m104:;
m68k_earet = &&ll_m68krun_a105;
goto *m68k_altb[op & 63];
ll_m68krun_a105:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vs=vd;
vd=0;
vr=((0-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<24)));
FN=((intptr_t)((uintptr_t)vr<<24));
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_negxw:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m106;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vs=vd;
vd=0;
vr=((0-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<16)));
FN=((intptr_t)((uintptr_t)vr<<16));
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m106:;
m68k_earet = &&ll_m68krun_a107;
goto *m68k_altw[op & 63];
ll_m68krun_a107:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=vd;
vd=0;
vr=((0-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<16)));
FN=((intptr_t)((uintptr_t)vr<<16));
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_negxl:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m108;
}
vd=Reg[(op&7)];
vs=vd;
vd=0;
vr=((0-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|vr);
FN=vr;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
Reg[(op&7)]=vr;
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m108:;
m68k_earet = &&ll_m68krun_a109;
goto *m68k_altl[op & 63];
ll_m68krun_a109:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=vd;
vd=0;
vr=((0-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|vr);
FN=vr;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_clrb:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m110;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=0;
FZ=0;
FN=0;
FV=0;
FC=0;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m110:;
m68k_earet = &&ll_m68krun_a111;
goto *m68k_altb[op & 63];
ll_m68krun_a111:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=0;
FZ=0;
FN=0;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_clrw:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m112;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=0;
FZ=0;
FN=0;
FV=0;
FC=0;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m112:;
m68k_earet = &&ll_m68krun_a113;
goto *m68k_altw[op & 63];
ll_m68krun_a113:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=0;
FZ=0;
FN=0;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_clrl:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m114;
}
vd=Reg[(op&7)];
vr=0;
FZ=0;
FN=0;
FV=0;
FC=0;
Reg[(op&7)]=vr;
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m114:;
m68k_earet = &&ll_m68krun_a115;
goto *m68k_altl[op & 63];
ll_m68krun_a115:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=0;
FZ=0;
FN=0;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_negb:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m116;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vs=vd;
vd=0;
vr=(0-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m116:;
m68k_earet = &&ll_m68krun_a117;
goto *m68k_altb[op & 63];
ll_m68krun_a117:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vs=vd;
vd=0;
vr=(0-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_negw:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m118;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vs=vd;
vd=0;
vr=(0-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m118:;
m68k_earet = &&ll_m68krun_a119;
goto *m68k_altw[op & 63];
ll_m68krun_a119:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=vd;
vd=0;
vr=(0-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_negl:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m120;
}
vd=Reg[(op&7)];
vs=vd;
vd=0;
vr=(0-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
Reg[(op&7)]=vr;
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m120:;
m68k_earet = &&ll_m68krun_a121;
goto *m68k_altl[op & 63];
ll_m68krun_a121:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=vd;
vd=0;
vr=(0-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_notb:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m122;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(~vd);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m122:;
m68k_earet = &&ll_m68krun_a123;
goto *m68k_altb[op & 63];
ll_m68krun_a123:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=(~vd);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_notw:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m124;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(~vd);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m124:;
m68k_earet = &&ll_m68krun_a125;
goto *m68k_altw[op & 63];
ll_m68krun_a125:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(~vd);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_notl:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m126;
}
vd=Reg[(op&7)];
vr=(~vd);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
Reg[(op&7)]=vr;
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m126:;
m68k_earet = &&ll_m68krun_a127;
goto *m68k_altl[op & 63];
ll_m68krun_a127:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(~vd);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movefromsr:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m128;
}
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),M68kGetSR());
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m128:;
m68k_earet = &&ll_m68krun_a129;
goto *m68k_altw[op & 63];
ll_m68krun_a129:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=M68kGetSR();
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movetoccr:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s130;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s130;
goto *m68k_srcw[op & 63];
ll_m68krun_s130:;
M68kSetCCR(vs);
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movetosr:;
op=PeekU(PIP);
xo=2;
if(((SrHi&8192)==0)){
goto ll_m68krun_privviol;
}
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s131;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s131;
goto *m68k_srcw[op & 63];
ll_m68krun_s131:;
M68kSetSR(vs);
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_nbcd:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_m132;
}
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vd=0;
x=(((vd&15)-(vs&15))-(((intptr_t)FX>>31)&1));
y=((vd&240)-(vs&240));
vr=(x+y);
u=vr;
if((x&240)){
vr=(vr-6);
t=Bool((((((vd-vs)-6)-(((intptr_t)FX>>31)&1))&768)>255));
}else{
t=Bool(((((vd-vs)-(((intptr_t)FX>>31)&1))&768)>255));
}
if(((((vd-vs)-t)&256)>255)){
vr=(vr-96);
}
FX=((intptr_t)((uintptr_t)t<<31));
FC=FX;
FV=((intptr_t)((uintptr_t)((u&(~vr))&128)<<24));
FN=((intptr_t)((uintptr_t)(vr&128)<<24));
FZ=(FZ|(vr&255));
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m132:;
m68k_earet = &&ll_m68krun_a133;
goto *m68k_altb[op & 63];
ll_m68krun_a133:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vs=PeekA((t+((ea&1048575)^1)));
}else{
vs=M68kRd8(ea);
}
vd=0;
x=(((vd&15)-(vs&15))-(((intptr_t)FX>>31)&1));
y=((vd&240)-(vs&240));
vr=(x+y);
u=vr;
if((x&240)){
vr=(vr-6);
t=Bool((((((vd-vs)-6)-(((intptr_t)FX>>31)&1))&768)>255));
}else{
t=Bool(((((vd-vs)-(((intptr_t)FX>>31)&1))&768)>255));
}
if(((((vd-vs)-t)&256)>255)){
vr=(vr-96);
}
FX=((intptr_t)((uintptr_t)t<<31));
FC=FX;
FV=((intptr_t)((uintptr_t)((u&(~vr))&128)<<24));
FN=((intptr_t)((uintptr_t)(vr&128)<<24));
FZ=(FZ|(vr&255));
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_swappea:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_pea134;
}
vd=Reg[(op&7)];
vr=(((intptr_t)((uintptr_t)vd<<16))|(((intptr_t)vd>>16)&65535));
Reg[(op&7)]=vr;
FZ=vr;
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_pea134:;
m68k_earet = &&ll_m68krun_c135;
goto *m68k_ctl[op & 63];
ll_m68krun_c135:;
vs=ea;
ea=(Reg[15]-4);
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vs>>16));
PokeU((u+2),vs);
}else{
AeAddr=ea;
M68kWr32(ea,vs);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
Reg[15]=ea;
CLeft=(CLeft-EaCtlCyc[(64+(op&63))]);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_extwmovemw:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_movem136;
}
vr=PeekB((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movem136:;
vs=PeekU((PIP+2));
xo=4;
if(((op&56)==32)){
goto ll_m68krun_pre137;
}
if(((op&56)==24)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_c138;
goto *m68k_ctl[op & 63];
ll_m68krun_c138:;
if(((op&63)>=58)){
goto ll_m68krun_illegalop;
}
if(((ea&1)&&(vs!=0))){
AeAddr=ea;
AeBack=(4-EaCtlCyc[(256+(op&63))]);
AeCode=0;
goto ll_m68krun_addrerr;
}
for(rg=0;rg<=15;rg+=1){
if((vs&((intptr_t)((uintptr_t)1<<rg)))){
vr=Reg[rg];
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
ea=(ea+2);
CLeft=(CLeft-4);
}
}
CLeft=(CLeft-EaCtlCyc[(256+(op&63))]);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_pre137:;
ea=Reg[(8+(op&7))];
y=ea;
if(((ea&1)&&(vs!=0))){
AeAddr=(ea-2);
AeBack=(4-EaCtlCyc[(256+(op&63))]);
AeCode=0;
goto ll_m68krun_addrerr;
}
for(rg=15;rg>=0;rg+=(-1)){
if((vs&((intptr_t)((uintptr_t)1<<(15-rg))))){
ea=(ea-2);
vr=Reg[rg];
if((rg==(8+(op&7)))){
vr=y;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-4);
}
}
Reg[(8+(op&7))]=ea;
CLeft=(CLeft-EaCtlCyc[(256+(op&63))]);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_extlmoveml:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
goto ll_m68krun_movem139;
}
vr=PeekW((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
Reg[(op&7)]=vr;
FZ=vr;
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movem139:;
vs=PeekU((PIP+2));
xo=4;
if(((op&56)==32)){
goto ll_m68krun_pre140;
}
if(((op&56)==24)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_c141;
goto *m68k_ctl[op & 63];
ll_m68krun_c141:;
if(((op&63)>=58)){
goto ll_m68krun_illegalop;
}
if(((ea&1)&&(vs!=0))){
AeAddr=ea;
AeBack=(4-EaCtlCyc[(256+(op&63))]);
AeCode=0;
goto ll_m68krun_addrerr;
}
for(rg=0;rg<=15;rg+=1){
if((vs&((intptr_t)((uintptr_t)1<<rg)))){
vr=Reg[rg];
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
ea=(ea+4);
CLeft=(CLeft-8);
}
}
CLeft=(CLeft-EaCtlCyc[(256+(op&63))]);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_pre140:;
ea=Reg[(8+(op&7))];
y=ea;
if(((ea&1)&&(vs!=0))){
AeAddr=(ea-2);
AeBack=(4-EaCtlCyc[(256+(op&63))]);
AeCode=0;
goto ll_m68krun_addrerr;
}
for(rg=15;rg>=0;rg+=(-1)){
if((vs&((intptr_t)((uintptr_t)1<<(15-rg))))){
ea=(ea-4);
vr=Reg[rg];
if((rg==(8+(op&7)))){
vr=y;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
}
}
Reg[(8+(op&7))]=ea;
CLeft=(CLeft-EaCtlCyc[(256+(op&63))]);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_tstb:;
op=PeekU(PIP);
xo=2;
if(((op&63)>=58)){
goto ll_m68krun_illegalop;
}
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s142;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s142;
goto *m68k_srcb[op & 63];
ll_m68krun_s142:;
FZ=((intptr_t)((uintptr_t)vs<<24));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_tstw:;
op=PeekU(PIP);
xo=2;
if(((op&63)>=58)){
goto ll_m68krun_illegalop;
}
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s143;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s143;
goto *m68k_srcw[op & 63];
ll_m68krun_s143:;
FZ=((intptr_t)((uintptr_t)vs<<16));
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_tstl:;
op=PeekU(PIP);
xo=2;
if(((op&63)>=58)){
goto ll_m68krun_illegalop;
}
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s144;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s144;
goto *m68k_srcl[op & 63];
ll_m68krun_s144:;
FZ=vs;
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_tas:;
op=PeekU(PIP);
xo=2;
if((op==19196)){
goto ll_m68krun_illegalop;
}
if(((op&56)!=0)){
goto ll_m68krun_m145;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
FZ=((intptr_t)((uintptr_t)vd<<24));
FN=FZ;
FV=0;
FC=0;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),(vd|128));
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m145:;
m68k_earet = &&ll_m68krun_a146;
goto *m68k_altb[op & 63];
ll_m68krun_a146:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
FZ=((intptr_t)((uintptr_t)vd<<24));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),(vd|128));
}else{
M68kWr8(ea,(vd|128));
}
CLeft=(CLeft-10);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_movemmw:;
op=PeekU(PIP);
xo=2;
vs=PeekU((PIP+2));
xo=4;
if(((op&56)==24)){
goto ll_m68krun_post147;
}
if(((op&56)==32)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_c148;
goto *m68k_ctl[op & 63];
ll_m68krun_c148:;
ll_m68krun_loop149:;
if(((ea&1)&&(vs!=0))){
AeAddr=ea;
AeBack=(8-EaCtlCyc[(320+(op&63))]);
AeCode=16;
if(((op&56)==24)){
Reg[(8+(op&7))]=(ea+2);
}
goto ll_m68krun_addrerr;
}
for(rg=0;rg<=15;rg+=1){
if((vs&((intptr_t)((uintptr_t)1<<rg)))){
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vr=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vr=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
Reg[rg]=((intptr_t)((intptr_t)((uintptr_t)vr<<16))>>16);
ea=(ea+2);
CLeft=(CLeft-4);
}
}
if(((op&56)==24)){
Reg[(8+(op&7))]=ea;
}
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vr=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vr=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-EaCtlCyc[(320+(op&63))]);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_post147:;
ea=Reg[(8+(op&7))];
goto ll_m68krun_loop149;
ll_m68krun_movemml:;
op=PeekU(PIP);
xo=2;
vs=PeekU((PIP+2));
xo=4;
if(((op&56)==24)){
goto ll_m68krun_post150;
}
if(((op&56)==32)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_c151;
goto *m68k_ctl[op & 63];
ll_m68krun_c151:;
ll_m68krun_loop152:;
if(((ea&1)&&(vs!=0))){
AeAddr=ea;
AeBack=(8-EaCtlCyc[(320+(op&63))]);
AeCode=16;
if(((op&56)==24)){
Reg[(8+(op&7))]=(ea+2);
}
goto ll_m68krun_addrerr;
}
for(rg=0;rg<=15;rg+=1){
if((vs&((intptr_t)((uintptr_t)1<<rg)))){
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vr=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vr=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
Reg[rg]=vr;
ea=(ea+4);
CLeft=(CLeft-8);
}
}
if(((op&56)==24)){
Reg[(8+(op&7))]=ea;
}
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vr=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vr=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-EaCtlCyc[(320+(op&63))]);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_post150:;
ea=Reg[(8+(op&7))];
goto ll_m68krun_loop152;
ll_m68krun_misc4e:;
op=PeekU(PIP);
xo=2;
x=(((intptr_t)op>>3)&7);
if((x==0)){
goto ll_m68krun_optrap;
}
if((x==1)){
goto ll_m68krun_optrap;
}
if((x==2)){
goto ll_m68krun_oplink;
}
if((x==3)){
goto ll_m68krun_opunlk;
}
if((x==4)){
goto ll_m68krun_opmovetousp;
}
if((x==5)){
goto ll_m68krun_opmovefromusp;
}
if((op==20080)){
goto ll_m68krun_opreset;
}
if((op==20081)){
goto ll_m68krun_opnop;
}
if((op==20082)){
goto ll_m68krun_opstop;
}
if((op==20083)){
goto ll_m68krun_oprte;
}
if((op==20085)){
goto ll_m68krun_oprts;
}
if((op==20086)){
goto ll_m68krun_optrapv;
}
if((op==20087)){
goto ll_m68krun_oprtr;
}
goto ll_m68krun_illegalop;
ll_m68krun_optrap:;
ExcPc=((PIP-PBase)+2);
ExcVec=(32+(op&15));
ExcCyc=34;
goto ll_m68krun_takeexc;
ll_m68krun_oplink:;
rg=(8+(op&7));
vs=Reg[rg];
ea=(Reg[15]-4);
if((rg==15)){
vs=ea;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vs>>16));
PokeU((u+2),vs);
}else{
AeAddr=ea;
M68kWr32(ea,vs);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
Reg[15]=ea;
Reg[rg]=ea;
Reg[15]=(Reg[15]+PeekW((PIP+2)));
xo=4;
CLeft=(CLeft-16);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_opunlk:;
ea=Reg[(8+(op&7))];
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vr=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vr=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
Reg[15]=(ea+4);
Reg[(8+(op&7))]=vr;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_opmovetousp:;
if(((SrHi&8192)==0)){
goto ll_m68krun_privviol;
}
USP=Reg[(8+(op&7))];
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_opmovefromusp:;
if(((SrHi&8192)==0)){
goto ll_m68krun_privviol;
}
Reg[(8+(op&7))]=USP;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_opreset:;
if(((SrHi&8192)==0)){
goto ll_m68krun_privviol;
}
M68kResetHook();
CLeft=(CLeft-132);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_opnop:;
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_opstop:;
if(((SrHi&8192)==0)){
goto ll_m68krun_privviol;
}
M68kSetSR(PeekU((PIP+2)));
Stopped=1;
PIP=(PIP+4);
CLeft=(CLeft-4);
goto ll_m68krun_resync;
ll_m68krun_oprte:;
if(((SrHi&8192)==0)){
goto ll_m68krun_privviol;
}
ea=Reg[15];
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vs=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vs=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
ea=(ea+2);
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
Reg[15]=(ea+4);
M68kSetSR(vs);
PBase=0;
PIP=(vd&UINT32_C(4294967295));
PEnd=0;
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-12);
goto ll_m68krun_jumperr;
}
CLeft=(CLeft-20);
goto ll_m68krun_resync;
ll_m68krun_oprts:;
ea=Reg[15];
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
Reg[15]=(ea+4);
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-8);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-16);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_optrapv:;
if((FV<0)){
ExcPc=((PIP-PBase)+2);
ExcVec=7;
ExcCyc=34;
goto ll_m68krun_takeexc;
}
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_oprtr:;
ea=Reg[15];
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vs=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vs=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
ea=(ea+2);
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
Reg[15]=(ea+4);
M68kSetCCR(vs);
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-12);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-20);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_jsr:;
op=PeekU(PIP);
xo=2;
m68k_earet = &&ll_m68krun_c153;
goto *m68k_ctl[op & 63];
ll_m68krun_c153:;
vd=(ea&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(16-EaCtlCyc[(192+(op&63))]);
goto ll_m68krun_jumperr;
}
vs=((PIP-PBase)+xo);
ea=(Reg[15]-4);
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vs>>16));
PokeU((u+2),vs);
}else{
AeAddr=ea;
M68kWr32(ea,vs);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
Reg[15]=ea;
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(8-EaCtlCyc[(192+(op&63))]);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-EaCtlCyc[(192+(op&63))]);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_jmp:;
op=PeekU(PIP);
xo=2;
m68k_earet = &&ll_m68krun_c154;
goto *m68k_ctl[op & 63];
ll_m68krun_c154:;
vd=(ea&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(8-EaCtlCyc[(128+(op&63))]);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-EaCtlCyc[(128+(op&63))]);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_chk:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s155;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s155;
goto *m68k_srcw[op & 63];
ll_m68krun_s155:;
vd=PeekW((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vs=((intptr_t)((intptr_t)((uintptr_t)vs<<16))>>16);
FZ=(vd&65535);
FV=0;
FC=0;
if((vd<0)){
FN=((intptr_t)UINT64_C(2147483648));
if((vd>vs)){
ExcPc=((PIP-PBase)+xo);
ExcVec=6;
ExcCyc=38;
goto ll_m68krun_takeexc;
}
ExcPc=((PIP-PBase)+xo);
ExcVec=6;
ExcCyc=40;
goto ll_m68krun_takeexc;
}
if((vd>vs)){
FN=0;
ExcPc=((PIP-PBase)+xo);
ExcVec=6;
ExcCyc=38;
goto ll_m68krun_takeexc;
}
CLeft=(CLeft-10);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_lea:;
op=PeekU(PIP);
xo=2;
m68k_earet = &&ll_m68krun_c156;
goto *m68k_ctl[op & 63];
ll_m68krun_c156:;
Reg[(8+(((intptr_t)op>>9)&7))]=ea;
CLeft=(CLeft-EaCtlCyc[(0+(op&63))]);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addqb:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)op>>9)&7);
if((vs==0)){
vs=8;
}
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_an158;
}
goto ll_m68krun_m157;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<24));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<24));
FX=FC;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_an158:;
goto ll_m68krun_illegalop;
ll_m68krun_m157:;
m68k_earet = &&ll_m68krun_a159;
goto *m68k_altb[op & 63];
ll_m68krun_a159:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<24));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<24));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subqb:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)op>>9)&7);
if((vs==0)){
vs=8;
}
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_an161;
}
goto ll_m68krun_m160;
}
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_an161:;
goto ll_m68krun_illegalop;
ll_m68krun_m160:;
m68k_earet = &&ll_m68krun_a162;
goto *m68k_altb[op & 63];
ll_m68krun_a162:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addqw:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)op>>9)&7);
if((vs==0)){
vs=8;
}
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_an164;
}
goto ll_m68krun_m163;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<16));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<16));
FX=FC;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_an164:;
Reg[(8+(op&7))]=(Reg[(8+(op&7))]+vs);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m163:;
m68k_earet = &&ll_m68krun_a165;
goto *m68k_altw[op & 63];
ll_m68krun_a165:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<16));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<16));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subqw:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)op>>9)&7);
if((vs==0)){
vs=8;
}
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_an167;
}
goto ll_m68krun_m166;
}
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_an167:;
Reg[(8+(op&7))]=(Reg[(8+(op&7))]-vs);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m166:;
m68k_earet = &&ll_m68krun_a168;
goto *m68k_altw[op & 63];
ll_m68krun_a168:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addql:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)op>>9)&7);
if((vs==0)){
vs=8;
}
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_an170;
}
goto ll_m68krun_m169;
}
vd=Reg[(op&7)];
vr=(vd+vs);
FZ=vr;
FN=FZ;
FV=((vs^vr)&(vd^vr));
FC=((vs&vd)|((vs|vd)&(~vr)));
FX=FC;
Reg[(op&7)]=vr;
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_an170:;
Reg[(8+(op&7))]=(Reg[(8+(op&7))]+vs);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m169:;
m68k_earet = &&ll_m68krun_a171;
goto *m68k_altl[op & 63];
ll_m68krun_a171:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd+vs);
FZ=vr;
FN=FZ;
FV=((vs^vr)&(vd^vr));
FC=((vs&vd)|((vs|vd)&(~vr)));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subql:;
op=PeekU(PIP);
xo=2;
vs=(((intptr_t)op>>9)&7);
if((vs==0)){
vs=8;
}
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_an173;
}
goto ll_m68krun_m172;
}
vd=Reg[(op&7)];
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
Reg[(op&7)]=vr;
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_an173:;
Reg[(8+(op&7))]=(Reg[(8+(op&7))]-vs);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m172:;
m68k_earet = &&ll_m68krun_a174;
goto *m68k_altl[op & 63];
ll_m68krun_a174:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_st:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db175;
}
goto ll_m68krun_m176;
}
vr=255;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m176:;
m68k_earet = &&ll_m68krun_a177;
goto *m68k_altb[op & 63];
ll_m68krun_a177:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=255;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db175:;
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_sf:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db178;
}
goto ll_m68krun_m179;
}
vr=0;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m179:;
m68k_earet = &&ll_m68krun_a180;
goto *m68k_altb[op & 63];
ll_m68krun_a180:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db178:;
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shi:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db181;
}
goto ll_m68krun_m182;
}
if(((FC>=0)&&(FZ!=0))){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m182:;
m68k_earet = &&ll_m68krun_a183;
goto *m68k_altb[op & 63];
ll_m68krun_a183:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if(((FC>=0)&&(FZ!=0))){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db181:;
if(((FC>=0)&&(FZ!=0))){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_sls:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db184;
}
goto ll_m68krun_m185;
}
if(((FC<0)||(FZ==0))){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m185:;
m68k_earet = &&ll_m68krun_a186;
goto *m68k_altb[op & 63];
ll_m68krun_a186:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if(((FC<0)||(FZ==0))){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db184:;
if(((FC<0)||(FZ==0))){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_scc:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db187;
}
goto ll_m68krun_m188;
}
if((FC>=0)){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m188:;
m68k_earet = &&ll_m68krun_a189;
goto *m68k_altb[op & 63];
ll_m68krun_a189:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if((FC>=0)){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db187:;
if((FC>=0)){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_scs:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db190;
}
goto ll_m68krun_m191;
}
if((FC<0)){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m191:;
m68k_earet = &&ll_m68krun_a192;
goto *m68k_altb[op & 63];
ll_m68krun_a192:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if((FC<0)){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db190:;
if((FC<0)){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_sne:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db193;
}
goto ll_m68krun_m194;
}
if((FZ!=0)){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m194:;
m68k_earet = &&ll_m68krun_a195;
goto *m68k_altb[op & 63];
ll_m68krun_a195:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if((FZ!=0)){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db193:;
if((FZ!=0)){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_seq:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db196;
}
goto ll_m68krun_m197;
}
if((FZ==0)){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m197:;
m68k_earet = &&ll_m68krun_a198;
goto *m68k_altb[op & 63];
ll_m68krun_a198:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if((FZ==0)){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db196:;
if((FZ==0)){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_svc:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db199;
}
goto ll_m68krun_m200;
}
if((FV>=0)){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m200:;
m68k_earet = &&ll_m68krun_a201;
goto *m68k_altb[op & 63];
ll_m68krun_a201:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if((FV>=0)){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db199:;
if((FV>=0)){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_svs:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db202;
}
goto ll_m68krun_m203;
}
if((FV<0)){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m203:;
m68k_earet = &&ll_m68krun_a204;
goto *m68k_altb[op & 63];
ll_m68krun_a204:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if((FV<0)){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db202:;
if((FV<0)){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_spl:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db205;
}
goto ll_m68krun_m206;
}
if((FN>=0)){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m206:;
m68k_earet = &&ll_m68krun_a207;
goto *m68k_altb[op & 63];
ll_m68krun_a207:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if((FN>=0)){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db205:;
if((FN>=0)){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_smi:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db208;
}
goto ll_m68krun_m209;
}
if((FN<0)){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m209:;
m68k_earet = &&ll_m68krun_a210;
goto *m68k_altb[op & 63];
ll_m68krun_a210:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if((FN<0)){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db208:;
if((FN<0)){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_sge:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db211;
}
goto ll_m68krun_m212;
}
if(((FN^FV)>=0)){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m212:;
m68k_earet = &&ll_m68krun_a213;
goto *m68k_altb[op & 63];
ll_m68krun_a213:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if(((FN^FV)>=0)){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db211:;
if(((FN^FV)>=0)){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_slt:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db214;
}
goto ll_m68krun_m215;
}
if(((FN^FV)<0)){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m215:;
m68k_earet = &&ll_m68krun_a216;
goto *m68k_altb[op & 63];
ll_m68krun_a216:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if(((FN^FV)<0)){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db214:;
if(((FN^FV)<0)){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_sgt:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db217;
}
goto ll_m68krun_m218;
}
if((((FN^FV)>=0)&&(FZ!=0))){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m218:;
m68k_earet = &&ll_m68krun_a219;
goto *m68k_altb[op & 63];
ll_m68krun_a219:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if((((FN^FV)>=0)&&(FZ!=0))){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db217:;
if((((FN^FV)>=0)&&(FZ!=0))){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_sle:;
op=PeekU(PIP);
xo=2;
if(((op&56)!=0)){
if(((op&56)==8)){
goto ll_m68krun_db220;
}
goto ll_m68krun_m221;
}
if((((FN^FV)<0)||(FZ==0))){
vr=255;
}else{
vr=0;
}
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
if(vr){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_m221:;
m68k_earet = &&ll_m68krun_a222;
goto *m68k_altb[op & 63];
ll_m68krun_a222:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
if((((FN^FV)<0)||(FZ==0))){
vr=255;
}else{
vr=0;
}
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_db220:;
if((((FN^FV)<0)||(FZ==0))){
xo=4;
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
vd=((((PIP-PBase)+2)+PeekW((PIP+2)))&UINT32_C(4294967295));
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))))-1);
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
if(((vr&65535)!=65535)){
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
xo=4;
CLeft=(CLeft-14);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bra:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bsr:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
vs=((PIP-PBase)+xo);
ea=(Reg[15]-4);
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vs>>16));
PokeU((u+2),vs);
}else{
AeAddr=ea;
M68kWr32(ea,vs);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
Reg[15]=ea;
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-10);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-18);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bhi:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!((FC>=0)&&(FZ!=0)))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bls:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!((FC<0)||(FZ==0)))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bcc:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!(FC>=0))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bcs:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!(FC<0))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bne:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!(FZ!=0))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_beq:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!(FZ==0))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bvc:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!(FV>=0))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bvs:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!(FV<0))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bpl:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!(FN>=0))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bmi:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!(FN<0))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bge:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!((FN^FV)>=0))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_blt:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!((FN^FV)<0))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bgt:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!(((FN^FV)>=0)&&(FZ!=0)))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_ble:;
op=PeekU(PIP);
xo=2;
vs=(op&255);
if((!(((FN^FV)<0)||(FZ==0)))){
if((vs==0)){
xo=4;
CLeft=(CLeft-12);
}else{
CLeft=(CLeft-8);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
}
if((vs==0)){
vd=(((PIP-PBase)+2)+PeekW((PIP+2)));
xo=4;
}else{
vd=(((PIP-PBase)+2)+((intptr_t)((intptr_t)((uintptr_t)vs<<24))>>24));
}
vd=(vd&UINT32_C(4294967295));
if((vd&1)){
AeAddr=vd;
AePc=(vd-4);
AeBack=(-2);
goto ll_m68krun_jumperr;
}
PIP=(PBase+vd);
if((PIP<PStart)){
PEnd=0;
}
CLeft=(CLeft-10);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_moveq:;
op=PeekU(PIP);
xo=2;
vr=((intptr_t)((intptr_t)((uintptr_t)(op&255)<<24))>>24);
Reg[(((intptr_t)op>>9)&7)]=vr;
FZ=vr;
FN=FZ;
FV=0;
FC=0;
CLeft=(CLeft-4);
PIP=(PIP+2);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_orbeadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s223;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s223;
goto *m68k_srcb[op & 63];
ll_m68krun_s223:;
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd|vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_orbdnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x224;
}
m68k_earet = &&ll_m68krun_a225;
goto *m68k_altb[op & 63];
ll_m68krun_a225:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd|vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x224:;
if(((op&56)==8)){
goto ll_m68krun_bm226;
}
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
x=(((vd&15)-(vs&15))-(((intptr_t)FX>>31)&1));
y=((vd&240)-(vs&240));
vr=(x+y);
u=vr;
if((x&240)){
vr=(vr-6);
t=Bool((((((vd-vs)-6)-(((intptr_t)FX>>31)&1))&768)>255));
}else{
t=Bool(((((vd-vs)-(((intptr_t)FX>>31)&1))&768)>255));
}
if(((((vd-vs)-t)&256)>255)){
vr=(vr-96);
}
FX=((intptr_t)((uintptr_t)t<<31));
FC=FX;
FV=((intptr_t)((uintptr_t)((u&(~vr))&128)<<24));
FN=((intptr_t)((uintptr_t)(vr&128)<<24));
FZ=(FZ|(vr&255));
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bm226:;
x=(8+(op&7));
y=(8+(((intptr_t)op>>9)&7));
if((x==15)){
ea=(Reg[x]-2);
}else{
ea=(Reg[x]-1);
}
Reg[x]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vs=PeekA((t+((ea&1048575)^1)));
}else{
vs=M68kRd8(ea);
}
if((y==15)){
ea=(Reg[y]-2);
}else{
ea=(Reg[y]-1);
}
Reg[y]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
x=(((vd&15)-(vs&15))-(((intptr_t)FX>>31)&1));
y=((vd&240)-(vs&240));
vr=(x+y);
u=vr;
if((x&240)){
vr=(vr-6);
t=Bool((((((vd-vs)-6)-(((intptr_t)FX>>31)&1))&768)>255));
}else{
t=Bool(((((vd-vs)-(((intptr_t)FX>>31)&1))&768)>255));
}
if(((((vd-vs)-t)&256)>255)){
vr=(vr-96);
}
FX=((intptr_t)((uintptr_t)t<<31));
FC=FX;
FV=((intptr_t)((uintptr_t)((u&(~vr))&128)<<24));
FN=((intptr_t)((uintptr_t)(vr&128)<<24));
FZ=(FZ|(vr&255));
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-18);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_orweadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s227;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s227;
goto *m68k_srcw[op & 63];
ll_m68krun_s227:;
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd|vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_orwdnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x228;
}
m68k_earet = &&ll_m68krun_a229;
goto *m68k_altw[op & 63];
ll_m68krun_a229:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd|vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x228:;
goto ll_m68krun_illegalop;
ll_m68krun_orleadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s230;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s230;
goto *m68k_srcl[op & 63];
ll_m68krun_s230:;
vd=Reg[(((intptr_t)op>>9)&7)];
vr=(vd|vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
Reg[(((intptr_t)op>>9)&7)]=vr;
CLeft=(CLeft-6);
if((((op&48)==0)||((op&63)==60))){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_orldnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x231;
}
m68k_earet = &&ll_m68krun_a232;
goto *m68k_altl[op & 63];
ll_m68krun_a232:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=Reg[(((intptr_t)op>>9)&7)];
vr=(vd|vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x231:;
goto ll_m68krun_illegalop;
ll_m68krun_subbeadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s233;
}
m68k_earet = &&ll_m68krun_s233;
goto *m68k_srcb[op & 63];
ll_m68krun_s233:;
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subbdnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x234;
}
m68k_earet = &&ll_m68krun_a235;
goto *m68k_altb[op & 63];
ll_m68krun_a235:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x234:;
if(((op&56)==8)){
goto ll_m68krun_xm236;
}
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=((vd-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<24)));
FN=((intptr_t)((uintptr_t)vr<<24));
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_xm236:;
x=(8+(op&7));
y=(8+(((intptr_t)op>>9)&7));
CLeft=(CLeft-6);
if((x==15)){
ea=(Reg[x]-2);
}else{
ea=(Reg[x]-1);
}
Reg[x]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vs=PeekA((t+((ea&1048575)^1)));
}else{
vs=M68kRd8(ea);
}
CLeft=(CLeft-4);
if((y==15)){
ea=(Reg[y]-2);
}else{
ea=(Reg[y]-1);
}
Reg[y]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=((vd-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<24)));
FN=((intptr_t)((uintptr_t)vr<<24));
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subweadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s237;
}
m68k_earet = &&ll_m68krun_s237;
goto *m68k_srcw[op & 63];
ll_m68krun_s237:;
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subwdnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x238;
}
m68k_earet = &&ll_m68krun_a239;
goto *m68k_altw[op & 63];
ll_m68krun_a239:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x238:;
if(((op&56)==8)){
goto ll_m68krun_xm240;
}
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=((vd-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<16)));
FN=((intptr_t)((uintptr_t)vr<<16));
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_xm240:;
x=(8+(op&7));
y=(8+(((intptr_t)op>>9)&7));
CLeft=(CLeft-6);
ea=(Reg[x]-2);
Reg[x]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vs=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vs=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-4);
ea=(Reg[y]-2);
Reg[y]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=((vd-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<16)));
FN=((intptr_t)((uintptr_t)vr<<16));
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subleadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s241;
}
m68k_earet = &&ll_m68krun_s241;
goto *m68k_srcl[op & 63];
ll_m68krun_s241:;
vd=Reg[(((intptr_t)op>>9)&7)];
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
Reg[(((intptr_t)op>>9)&7)]=vr;
CLeft=(CLeft-6);
if((((op&48)==0)||((op&63)==60))){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subldnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x242;
}
m68k_earet = &&ll_m68krun_a243;
goto *m68k_altl[op & 63];
ll_m68krun_a243:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=Reg[(((intptr_t)op>>9)&7)];
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x242:;
if(((op&56)==8)){
goto ll_m68krun_xm244;
}
vs=Reg[(op&7)];
vd=Reg[(((intptr_t)op>>9)&7)];
vr=((vd-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|vr);
FN=vr;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
Reg[(((intptr_t)op>>9)&7)]=vr;
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_xm244:;
x=(8+(op&7));
y=(8+(((intptr_t)op>>9)&7));
CLeft=(CLeft-2);
ea=(Reg[x]-2);
if((ea&1)){
Reg[x]=ea;
AeAddr=ea;
AeBack=0;
AeCode=16;
goto ll_m68krun_addrerr;
}
ea=(ea-2);
Reg[x]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vs=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vs=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
ea=(Reg[y]-2);
if((ea&1)){
Reg[y]=ea;
AeAddr=ea;
AeBack=0;
AeCode=16;
goto ll_m68krun_addrerr;
}
ea=(ea-2);
Reg[y]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=((vd-vs)-(((intptr_t)FX>>31)&1));
FZ=(FZ|vr);
FN=vr;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-20);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpbeadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s245;
}
m68k_earet = &&ll_m68krun_s245;
goto *m68k_srcb[op & 63];
ll_m68krun_s245:;
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpbdnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x246;
}
m68k_earet = &&ll_m68krun_a247;
goto *m68k_altb[op & 63];
ll_m68krun_a247:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd^vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x246:;
if(((op&56)==8)){
goto ll_m68krun_cmpm248;
}
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd^vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpm248:;
x=(8+(op&7));
y=(8+(((intptr_t)op>>9)&7));
ea=Reg[x];
if((x==15)){
Reg[x]=(ea+2);
}else{
Reg[x]=(ea+1);
}
CLeft=(CLeft-4);
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vs=PeekA((t+((ea&1048575)^1)));
}else{
vs=M68kRd8(ea);
}
CLeft=(CLeft-4);
ea=Reg[y];
if((y==15)){
Reg[y]=(ea+2);
}else{
Reg[y]=(ea+1);
}
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<24));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<24));
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpweadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s249;
}
m68k_earet = &&ll_m68krun_s249;
goto *m68k_srcw[op & 63];
ll_m68krun_s249:;
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpwdnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x250;
}
m68k_earet = &&ll_m68krun_a251;
goto *m68k_altw[op & 63];
ll_m68krun_a251:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd^vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x250:;
if(((op&56)==8)){
goto ll_m68krun_cmpm252;
}
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vr=(vd^vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpm252:;
x=(8+(op&7));
y=(8+(((intptr_t)op>>9)&7));
ea=Reg[x];
Reg[x]=(ea+2);
CLeft=(CLeft-4);
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vs=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vs=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-4);
ea=Reg[y];
Reg[y]=(ea+2);
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd-vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vd)&(vr^vd))<<16));
FC=((intptr_t)((uintptr_t)(((vs&(~vd))|(vr&(~vd)))|(vs&vr))<<16));
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpleadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s253;
}
m68k_earet = &&ll_m68krun_s253;
goto *m68k_srcl[op & 63];
ll_m68krun_s253:;
vd=Reg[(((intptr_t)op>>9)&7)];
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpldnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x254;
}
m68k_earet = &&ll_m68krun_a255;
goto *m68k_altl[op & 63];
ll_m68krun_a255:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=Reg[(((intptr_t)op>>9)&7)];
vr=(vd^vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x254:;
if(((op&56)==8)){
goto ll_m68krun_cmpm256;
}
vs=Reg[(((intptr_t)op>>9)&7)];
vd=Reg[(op&7)];
vr=(vd^vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
Reg[(op&7)]=vr;
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpm256:;
x=(8+(op&7));
y=(8+(((intptr_t)op>>9)&7));
ea=Reg[x];
Reg[x]=(ea+4);
CLeft=(CLeft-8);
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vs=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vs=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
ea=Reg[y];
Reg[y]=(ea+4);
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_andbeadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s257;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s257;
goto *m68k_srcb[op & 63];
ll_m68krun_s257:;
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd&vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_andbdnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x258;
}
m68k_earet = &&ll_m68krun_a259;
goto *m68k_altb[op & 63];
ll_m68krun_a259:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd&vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x258:;
if(((op&56)==8)){
goto ll_m68krun_bm260;
}
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
x=(((vs&15)+(vd&15))+(((intptr_t)FX>>31)&1));
y=((vs&240)+(vd&240));
vr=(x+y);
u=vr;
if((x>9)){
vr=(vr+6);
}
if(((vr&1008)>144)){
vr=(vr+96);
FX=((intptr_t)((uintptr_t)1<<31));
}else{
FX=0;
}
FC=FX;
FV=((intptr_t)((uintptr_t)(((~u)&vr)&128)<<24));
FN=((intptr_t)((uintptr_t)(vr&128)<<24));
FZ=(FZ|(vr&255));
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_bm260:;
x=(8+(op&7));
y=(8+(((intptr_t)op>>9)&7));
if((x==15)){
ea=(Reg[x]-2);
}else{
ea=(Reg[x]-1);
}
Reg[x]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vs=PeekA((t+((ea&1048575)^1)));
}else{
vs=M68kRd8(ea);
}
if((y==15)){
ea=(Reg[y]-2);
}else{
ea=(Reg[y]-1);
}
Reg[y]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
x=(((vs&15)+(vd&15))+(((intptr_t)FX>>31)&1));
y=((vs&240)+(vd&240));
vr=(x+y);
u=vr;
if((x>9)){
vr=(vr+6);
}
if(((vr&1008)>144)){
vr=(vr+96);
FX=((intptr_t)((uintptr_t)1<<31));
}else{
FX=0;
}
FC=FX;
FV=((intptr_t)((uintptr_t)(((~u)&vr)&128)<<24));
FN=((intptr_t)((uintptr_t)(vr&128)<<24));
FZ=(FZ|(vr&255));
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-18);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_andweadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s261;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s261;
goto *m68k_srcw[op & 63];
ll_m68krun_s261:;
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd&vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_andwdnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x262;
}
m68k_earet = &&ll_m68krun_a263;
goto *m68k_altw[op & 63];
ll_m68krun_a263:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd&vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x262:;
if(((op&56)==8)){
goto ll_m68krun_exga264;
}
x=(((intptr_t)op>>9)&7);
y=(op&7);
vs=Reg[x];
Reg[x]=Reg[y];
Reg[y]=vs;
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_exga264:;
x=(8+(((intptr_t)op>>9)&7));
y=(8+(op&7));
vs=Reg[x];
Reg[x]=Reg[y];
Reg[y]=vs;
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_andleadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s265;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s265;
goto *m68k_srcl[op & 63];
ll_m68krun_s265:;
vd=Reg[(((intptr_t)op>>9)&7)];
vr=(vd&vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
Reg[(((intptr_t)op>>9)&7)]=vr;
CLeft=(CLeft-6);
if((((op&48)==0)||((op&63)==60))){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_andldnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x266;
}
m68k_earet = &&ll_m68krun_a267;
goto *m68k_altl[op & 63];
ll_m68krun_a267:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=Reg[(((intptr_t)op>>9)&7)];
vr=(vd&vs);
FZ=vr;
FN=FZ;
FV=0;
FC=0;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x266:;
if(((op&56)==0)){
goto ll_m68krun_illegalop;
}
x=(((intptr_t)op>>9)&7);
y=(8+(op&7));
vs=Reg[x];
Reg[x]=Reg[y];
Reg[y]=vs;
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addbeadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s268;
}
m68k_earet = &&ll_m68krun_s268;
goto *m68k_srcb[op & 63];
ll_m68krun_s268:;
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<24));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<24));
FX=FC;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addbdnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x269;
}
m68k_earet = &&ll_m68krun_a270;
goto *m68k_altb[op & 63];
ll_m68krun_a270:;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<24));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<24));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x269:;
if(((op&56)==8)){
goto ll_m68krun_xm271;
}
vs=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=((vd+vs)+(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<24)));
FN=((intptr_t)((uintptr_t)vr<<24));
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<24));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<24));
FX=FC;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_xm271:;
x=(8+(op&7));
y=(8+(((intptr_t)op>>9)&7));
CLeft=(CLeft-6);
if((x==15)){
ea=(Reg[x]-2);
}else{
ea=(Reg[x]-1);
}
Reg[x]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vs=PeekA((t+((ea&1048575)^1)));
}else{
vs=M68kRd8(ea);
}
CLeft=(CLeft-4);
if((y==15)){
ea=(Reg[y]-2);
}else{
ea=(Reg[y]-1);
}
Reg[y]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if((t!=0)){
vd=PeekA((t+((ea&1048575)^1)));
}else{
vd=M68kRd8(ea);
}
vr=((vd+vs)+(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<24)));
FN=((intptr_t)((uintptr_t)vr<<24));
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<24));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<24));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if((t!=0)){
PokeA((t+((ea&1048575)^1)),vr);
}else{
M68kWr8(ea,vr);
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addweadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s272;
}
m68k_earet = &&ll_m68krun_s272;
goto *m68k_srcw[op & 63];
ll_m68krun_s272:;
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<16));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<16));
FX=FC;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addwdnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x273;
}
m68k_earet = &&ll_m68krun_a274;
goto *m68k_altw[op & 63];
ll_m68krun_a274:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=(vd+vs);
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<16));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<16));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x273:;
if(((op&56)==8)){
goto ll_m68krun_xm275;
}
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))));
vr=((vd+vs)+(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<16)));
FN=((intptr_t)((uintptr_t)vr<<16));
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<16));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<16));
FX=FC;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))),vr);
CLeft=(CLeft-4);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_xm275:;
x=(8+(op&7));
y=(8+(((intptr_t)op>>9)&7));
CLeft=(CLeft-6);
ea=(Reg[x]-2);
Reg[x]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vs=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vs=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-4);
ea=(Reg[y]-2);
Reg[y]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=((vd+vs)+(((intptr_t)FX>>31)&1));
FZ=(FZ|((intptr_t)((uintptr_t)vr<<16)));
FN=((intptr_t)((uintptr_t)vr<<16));
FV=((intptr_t)((uintptr_t)((vs^vr)&(vd^vr))<<16));
FC=((intptr_t)((uintptr_t)((vs&vd)|((vs|vd)&(~vr)))<<16));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addleadn:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s276;
}
m68k_earet = &&ll_m68krun_s276;
goto *m68k_srcl[op & 63];
ll_m68krun_s276:;
vd=Reg[(((intptr_t)op>>9)&7)];
vr=(vd+vs);
FZ=vr;
FN=FZ;
FV=((vs^vr)&(vd^vr));
FC=((vs&vd)|((vs|vd)&(~vr)));
FX=FC;
Reg[(((intptr_t)op>>9)&7)]=vr;
CLeft=(CLeft-6);
if((((op&48)==0)||((op&63)==60))){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addldnea:;
op=PeekU(PIP);
xo=2;
if(((op&48)==0)){
goto ll_m68krun_x277;
}
m68k_earet = &&ll_m68krun_a278;
goto *m68k_altl[op & 63];
ll_m68krun_a278:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vs=Reg[(((intptr_t)op>>9)&7)];
vr=(vd+vs);
FZ=vr;
FN=FZ;
FV=((vs^vr)&(vd^vr));
FC=((vs&vd)|((vs|vd)&(~vr)));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-12);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_x277:;
if(((op&56)==8)){
goto ll_m68krun_xm279;
}
vs=Reg[(op&7)];
vd=Reg[(((intptr_t)op>>9)&7)];
vr=((vd+vs)+(((intptr_t)FX>>31)&1));
FZ=(FZ|vr);
FN=vr;
FV=((vs^vr)&(vd^vr));
FC=((vs&vd)|((vs|vd)&(~vr)));
FX=FC;
Reg[(((intptr_t)op>>9)&7)]=vr;
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_xm279:;
x=(8+(op&7));
y=(8+(((intptr_t)op>>9)&7));
CLeft=(CLeft-2);
ea=(Reg[x]-2);
if((ea&1)){
Reg[x]=ea;
AeAddr=ea;
AeBack=0;
AeCode=16;
goto ll_m68krun_addrerr;
}
ea=(ea-2);
Reg[x]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vs=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vs=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
ea=(Reg[y]-2);
if((ea&1)){
Reg[y]=ea;
AeAddr=ea;
AeBack=0;
AeCode=16;
goto ll_m68krun_addrerr;
}
ea=(ea-2);
Reg[y]=ea;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
vd=(((intptr_t)((uintptr_t)PeekU(u)<<16))|PeekU((u+2)));
}else{
AeAddr=ea;
vd=M68kRd32(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
vr=((vd+vs)+(((intptr_t)FX>>31)&1));
FZ=(FZ|vr);
FN=vr;
FV=((vs^vr)&(vd^vr));
FC=((vs&vd)|((vs|vd)&(~vr)));
FX=FC;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0)&&((ea&4094)!=4094))){
u=(t+(ea&1048575));
PokeU(u,((intptr_t)vr>>16));
PokeU((u+2),vr);
}else{
AeAddr=ea;
M68kWr32(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-20);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subaw:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s280;
}
m68k_earet = &&ll_m68krun_s280;
goto *m68k_srcw[op & 63];
ll_m68krun_s280:;
vs=((intptr_t)((intptr_t)((uintptr_t)vs<<16))>>16);
rg=(8+(((intptr_t)op>>9)&7));
Reg[rg]=(Reg[rg]-vs);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_subal:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s281;
}
m68k_earet = &&ll_m68krun_s281;
goto *m68k_srcl[op & 63];
ll_m68krun_s281:;
rg=(8+(((intptr_t)op>>9)&7));
Reg[rg]=(Reg[rg]-vs);
CLeft=(CLeft-6);
if((((op&48)==0)||((op&63)==60))){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpaw:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s282;
}
m68k_earet = &&ll_m68krun_s282;
goto *m68k_srcw[op & 63];
ll_m68krun_s282:;
vs=((intptr_t)((intptr_t)((uintptr_t)vs<<16))>>16);
rg=(8+(((intptr_t)op>>9)&7));
vd=Reg[rg];
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_cmpal:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s283;
}
m68k_earet = &&ll_m68krun_s283;
goto *m68k_srcl[op & 63];
ll_m68krun_s283:;
rg=(8+(((intptr_t)op>>9)&7));
vd=Reg[rg];
vr=(vd-vs);
FZ=vr;
FN=FZ;
FV=((vs^vd)&(vr^vd));
FC=(((vs&(~vd))|(vr&(~vd)))|(vs&vr));
CLeft=(CLeft-6);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addaw:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s284;
}
m68k_earet = &&ll_m68krun_s284;
goto *m68k_srcw[op & 63];
ll_m68krun_s284:;
vs=((intptr_t)((intptr_t)((uintptr_t)vs<<16))>>16);
rg=(8+(((intptr_t)op>>9)&7));
Reg[rg]=(Reg[rg]+vs);
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_addal:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=Reg[(op&7)];
goto ll_m68krun_s285;
}
m68k_earet = &&ll_m68krun_s285;
goto *m68k_srcl[op & 63];
ll_m68krun_s285:;
rg=(8+(((intptr_t)op>>9)&7));
Reg[rg]=(Reg[rg]+vs);
CLeft=(CLeft-6);
if((((op&48)==0)||((op&63)==60))){
CLeft=(CLeft-2);
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_mulu:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s286;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s286;
goto *m68k_srcw[op & 63];
ll_m68krun_s286:;
vr=(PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))))*vs);
x=vs;
Reg[(((intptr_t)op>>9)&7)]=vr;
FZ=vr;
FN=FZ;
FV=0;
FC=0;
y=38;
while(x){
y=(y+((intptr_t)((uintptr_t)(x&1)<<1)));
x=((intptr_t)x>>1);
}
CLeft=(CLeft-y);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_muls:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s287;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s287;
goto *m68k_srcw[op & 63];
ll_m68krun_s287:;
vr=(PeekW((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(((intptr_t)op>>9)&7)<<2))))*((intptr_t)((intptr_t)((uintptr_t)vs<<16))>>16));
x=((((intptr_t)((uintptr_t)vs<<1))^vs)&65535);
Reg[(((intptr_t)op>>9)&7)]=vr;
FZ=vr;
FN=FZ;
FV=0;
FC=0;
y=38;
while(x){
y=(y+((intptr_t)((uintptr_t)(x&1)<<1)));
x=((intptr_t)x>>1);
}
CLeft=(CLeft-y);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_divu:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s288;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s288;
goto *m68k_srcw[op & 63];
ll_m68krun_s288:;
if(M68kDivU((((intptr_t)op>>9)&7),vs)){
ExcPc=((PIP-PBase)+xo);
ExcVec=5;
ExcCyc=38;
goto ll_m68krun_takeexc;
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_divs:;
op=PeekU(PIP);
xo=2;
if(((op&56)==0)){
vs=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
goto ll_m68krun_s289;
}
if(((op&56)==8)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_s289;
goto *m68k_srcw[op & 63];
ll_m68krun_s289:;
if(M68kDivS((((intptr_t)op>>9)&7),vs)){
ExcPc=((PIP-PBase)+xo);
ExcVec=5;
ExcCyc=38;
goto ll_m68krun_takeexc;
}
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shlb:;
op=PeekU(PIP);
xo=2;
x=(((intptr_t)op>>9)&7);
if((op&32)){
x=(Reg[x]&63);
}else if((x==0)){
x=8;
}
rg=x;
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
y=(((intptr_t)op>>3)&3);
if((y==0)){
goto ll_m68krun_t290;
}
if((y==1)){
goto ll_m68krun_t291;
}
if((y==2)){
goto ll_m68krun_t292;
}
ll_m68krun_t293:;
if((rg==0)){
goto ll_m68krun_z295;
}
x=(rg&7);
vr=((((intptr_t)vd>>x)|((intptr_t)((uintptr_t)vd<<(8-x))))&255);
if((x==0)){
vr=vd;
}
FC=((intptr_t)((uintptr_t)(((intptr_t)vr>>7)&1)<<31));
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
goto ll_m68krun_d296;
ll_m68krun_z295:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
ll_m68krun_d296:;
goto ll_m68krun_o294;
ll_m68krun_t290:;
if((rg==0)){
goto ll_m68krun_z297;
}
if((rg<8)){
vr=(((intptr_t)((intptr_t)((intptr_t)((uintptr_t)vd<<24))>>24)>>rg)&255);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(rg-1))&1)<<31));
}else{
if((vd&128)){
vr=255;
FC=((intptr_t)UINT64_C(2147483648));
}else{
vr=0;
FC=0;
}
}
FX=FC;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
goto ll_m68krun_d298;
ll_m68krun_z297:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
ll_m68krun_d298:;
goto ll_m68krun_o294;
ll_m68krun_t291:;
if((rg==0)){
goto ll_m68krun_z299;
}
if((rg<=8)){
vr=((intptr_t)vd>>rg);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(rg-1))&1)<<31));
}else{
vr=0;
FC=0;
}
FX=FC;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
goto ll_m68krun_d300;
ll_m68krun_z299:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
ll_m68krun_d300:;
goto ll_m68krun_o294;
ll_m68krun_t292:;
if((rg==0)){
goto ll_m68krun_z301;
}
x=rg;
while((x>8)){
x=(x-9);
}
vr=vd;
y=(((intptr_t)FX>>31)&1);
while((x>0)){
u=(vr&1);
vr=(((intptr_t)vr>>1)|((intptr_t)((uintptr_t)y<<7)));
y=u;
x=(x-1);
}
FX=((intptr_t)((uintptr_t)y<<31));
FC=FX;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
goto ll_m68krun_d302;
ll_m68krun_z301:;
vr=vd;
FV=0;
FC=FX;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
ll_m68krun_d302:;
goto ll_m68krun_o294;
ll_m68krun_o294:;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-(6+((intptr_t)((uintptr_t)rg<<1))));
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shlw:;
op=PeekU(PIP);
xo=2;
x=(((intptr_t)op>>9)&7);
if((op&32)){
x=(Reg[x]&63);
}else if((x==0)){
x=8;
}
rg=x;
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
y=(((intptr_t)op>>3)&3);
if((y==0)){
goto ll_m68krun_t303;
}
if((y==1)){
goto ll_m68krun_t304;
}
if((y==2)){
goto ll_m68krun_t305;
}
ll_m68krun_t306:;
if((rg==0)){
goto ll_m68krun_z308;
}
x=(rg&15);
vr=((((intptr_t)vd>>x)|((intptr_t)((uintptr_t)vd<<(16-x))))&65535);
if((x==0)){
vr=vd;
}
FC=((intptr_t)((uintptr_t)(((intptr_t)vr>>15)&1)<<31));
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d309;
ll_m68krun_z308:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d309:;
goto ll_m68krun_o307;
ll_m68krun_t303:;
if((rg==0)){
goto ll_m68krun_z310;
}
if((rg<16)){
vr=(((intptr_t)((intptr_t)((intptr_t)((uintptr_t)vd<<16))>>16)>>rg)&65535);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(rg-1))&1)<<31));
}else{
if((vd&32768)){
vr=65535;
FC=((intptr_t)UINT64_C(2147483648));
}else{
vr=0;
FC=0;
}
}
FX=FC;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d311;
ll_m68krun_z310:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d311:;
goto ll_m68krun_o307;
ll_m68krun_t304:;
if((rg==0)){
goto ll_m68krun_z312;
}
if((rg<=16)){
vr=((intptr_t)vd>>rg);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(rg-1))&1)<<31));
}else{
vr=0;
FC=0;
}
FX=FC;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d313;
ll_m68krun_z312:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d313:;
goto ll_m68krun_o307;
ll_m68krun_t305:;
if((rg==0)){
goto ll_m68krun_z314;
}
x=rg;
while((x>16)){
x=(x-17);
}
vr=vd;
y=(((intptr_t)FX>>31)&1);
while((x>0)){
u=(vr&1);
vr=(((intptr_t)vr>>1)|((intptr_t)((uintptr_t)y<<15)));
y=u;
x=(x-1);
}
FX=((intptr_t)((uintptr_t)y<<31));
FC=FX;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d315;
ll_m68krun_z314:;
vr=vd;
FV=0;
FC=FX;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d315:;
goto ll_m68krun_o307;
ll_m68krun_o307:;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-(6+((intptr_t)((uintptr_t)rg<<1))));
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shll:;
op=PeekU(PIP);
xo=2;
x=(((intptr_t)op>>9)&7);
if((op&32)){
x=(Reg[x]&63);
}else if((x==0)){
x=8;
}
rg=x;
vd=Reg[(op&7)];
y=(((intptr_t)op>>3)&3);
if((y==0)){
goto ll_m68krun_t316;
}
if((y==1)){
goto ll_m68krun_t317;
}
if((y==2)){
goto ll_m68krun_t318;
}
ll_m68krun_t319:;
if((rg==0)){
goto ll_m68krun_z321;
}
x=(rg&31);
vr=((((intptr_t)vd>>x)&(~((intptr_t)((uintptr_t)((intptr_t)((intptr_t)UINT64_C(2147483648))>>x)<<1))))|((intptr_t)((uintptr_t)vd<<(32-x))));
if((x==0)){
vr=vd;
}
FC=((intptr_t)((uintptr_t)(((intptr_t)vr>>31)&1)<<31));
FV=0;
FZ=vr;
FN=FZ;
goto ll_m68krun_d322;
ll_m68krun_z321:;
vr=vd;
FV=0;
FC=0;
FZ=vr;
FN=FZ;
ll_m68krun_d322:;
goto ll_m68krun_o320;
ll_m68krun_t316:;
if((rg==0)){
goto ll_m68krun_z323;
}
if((rg<32)){
vr=((intptr_t)vd>>rg);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(rg-1))&1)<<31));
}else{
if((vd&((intptr_t)UINT64_C(2147483648)))){
vr=(-1);
FC=((intptr_t)UINT64_C(2147483648));
}else{
vr=0;
FC=0;
}
}
FX=FC;
FV=0;
FZ=vr;
FN=FZ;
goto ll_m68krun_d324;
ll_m68krun_z323:;
vr=vd;
FV=0;
FC=0;
FZ=vr;
FN=FZ;
ll_m68krun_d324:;
goto ll_m68krun_o320;
ll_m68krun_t317:;
if((rg==0)){
goto ll_m68krun_z325;
}
if((rg<=32)){
vr=(((intptr_t)vd>>rg)&(~((intptr_t)((uintptr_t)((intptr_t)((intptr_t)UINT64_C(2147483648))>>rg)<<1))));
FC=((intptr_t)((uintptr_t)((((intptr_t)vd>>(rg-1))&(~((intptr_t)((uintptr_t)((intptr_t)((intptr_t)UINT64_C(2147483648))>>(rg-1))<<1))))&1)<<31));
if((rg==32)){
vr=0;
}
}else{
vr=0;
FC=0;
}
FX=FC;
FV=0;
FZ=vr;
FN=FZ;
goto ll_m68krun_d326;
ll_m68krun_z325:;
vr=vd;
FV=0;
FC=0;
FZ=vr;
FN=FZ;
ll_m68krun_d326:;
goto ll_m68krun_o320;
ll_m68krun_t318:;
if((rg==0)){
goto ll_m68krun_z327;
}
x=rg;
while((x>32)){
x=(x-33);
}
vr=vd;
y=(((intptr_t)FX>>31)&1);
while((x>0)){
u=(vr&1);
vr=((((intptr_t)vr>>1)&(~((intptr_t)((uintptr_t)((intptr_t)((intptr_t)UINT64_C(2147483648))>>1)<<1))))|((intptr_t)((uintptr_t)y<<31)));
y=u;
x=(x-1);
}
FX=((intptr_t)((uintptr_t)y<<31));
FC=FX;
FV=0;
FZ=vr;
FN=FZ;
goto ll_m68krun_d328;
ll_m68krun_z327:;
vr=vd;
FV=0;
FC=FX;
FZ=vr;
FN=FZ;
ll_m68krun_d328:;
goto ll_m68krun_o320;
ll_m68krun_o320:;
Reg[(op&7)]=vr;
CLeft=(CLeft-(8+((intptr_t)((uintptr_t)rg<<1))));
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shrb:;
op=PeekU(PIP);
xo=2;
x=(((intptr_t)op>>9)&7);
if((op&32)){
x=(Reg[x]&63);
}else if((x==0)){
x=8;
}
rg=x;
vd=PeekA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
y=(((intptr_t)op>>3)&3);
if((y==0)){
goto ll_m68krun_t329;
}
if((y==1)){
goto ll_m68krun_t330;
}
if((y==2)){
goto ll_m68krun_t331;
}
ll_m68krun_t332:;
if((rg==0)){
goto ll_m68krun_z334;
}
x=(rg&7);
vr=((((intptr_t)((uintptr_t)vd<<x))|((intptr_t)vd>>(8-x)))&255);
if((x==0)){
vr=vd;
}
FC=((intptr_t)((uintptr_t)(vr&1)<<31));
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
goto ll_m68krun_d335;
ll_m68krun_z334:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
ll_m68krun_d335:;
goto ll_m68krun_o333;
ll_m68krun_t329:;
if((rg==0)){
goto ll_m68krun_z336;
}
if((rg<8)){
vr=(((intptr_t)((uintptr_t)vd<<rg))&255);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(8-rg))&1)<<31));
x=((intptr_t)((intptr_t)((intptr_t)((uintptr_t)vd<<24))>>24)>>(7-rg));
if(((x==0)||(x==(-1)))){
FV=0;
}else{
FV=((intptr_t)UINT64_C(2147483648));
}
}else{
vr=0;
if((rg==8)){
FC=((intptr_t)((uintptr_t)(vd&1)<<31));
}else{
FC=0;
}
if((vd!=0)){
FV=((intptr_t)UINT64_C(2147483648));
}else{
FV=0;
}
}
FX=FC;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
goto ll_m68krun_d337;
ll_m68krun_z336:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
ll_m68krun_d337:;
goto ll_m68krun_o333;
ll_m68krun_t330:;
if((rg==0)){
goto ll_m68krun_z338;
}
if((rg<=8)){
vr=(((intptr_t)((uintptr_t)vd<<rg))&255);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(8-rg))&1)<<31));
}else{
vr=0;
FC=0;
}
FX=FC;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
goto ll_m68krun_d339;
ll_m68krun_z338:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
ll_m68krun_d339:;
goto ll_m68krun_o333;
ll_m68krun_t331:;
if((rg==0)){
goto ll_m68krun_z340;
}
x=rg;
while((x>8)){
x=(x-9);
}
vr=vd;
y=(((intptr_t)FX>>31)&1);
while((x>0)){
u=(((intptr_t)vr>>7)&1);
vr=((((intptr_t)((uintptr_t)vr<<1))|y)&255);
y=u;
x=(x-1);
}
FX=((intptr_t)((uintptr_t)y<<31));
FC=FX;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
goto ll_m68krun_d341;
ll_m68krun_z340:;
vr=vd;
FV=0;
FC=FX;
FZ=((intptr_t)((uintptr_t)vr<<24));
FN=FZ;
ll_m68krun_d341:;
goto ll_m68krun_o333;
ll_m68krun_o333:;
PokeA((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-(6+((intptr_t)((uintptr_t)rg<<1))));
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shrw:;
op=PeekU(PIP);
xo=2;
x=(((intptr_t)op>>9)&7);
if((op&32)){
x=(Reg[x]&63);
}else if((x==0)){
x=8;
}
rg=x;
vd=PeekU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))));
y=(((intptr_t)op>>3)&3);
if((y==0)){
goto ll_m68krun_t342;
}
if((y==1)){
goto ll_m68krun_t343;
}
if((y==2)){
goto ll_m68krun_t344;
}
ll_m68krun_t345:;
if((rg==0)){
goto ll_m68krun_z347;
}
x=(rg&15);
vr=((((intptr_t)((uintptr_t)vd<<x))|((intptr_t)vd>>(16-x)))&65535);
if((x==0)){
vr=vd;
}
FC=((intptr_t)((uintptr_t)(vr&1)<<31));
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d348;
ll_m68krun_z347:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d348:;
goto ll_m68krun_o346;
ll_m68krun_t342:;
if((rg==0)){
goto ll_m68krun_z349;
}
if((rg<16)){
vr=(((intptr_t)((uintptr_t)vd<<rg))&65535);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(16-rg))&1)<<31));
x=((intptr_t)((intptr_t)((intptr_t)((uintptr_t)vd<<16))>>16)>>(15-rg));
if(((x==0)||(x==(-1)))){
FV=0;
}else{
FV=((intptr_t)UINT64_C(2147483648));
}
}else{
vr=0;
if((rg==16)){
FC=((intptr_t)((uintptr_t)(vd&1)<<31));
}else{
FC=0;
}
if((vd!=0)){
FV=((intptr_t)UINT64_C(2147483648));
}else{
FV=0;
}
}
FX=FC;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d350;
ll_m68krun_z349:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d350:;
goto ll_m68krun_o346;
ll_m68krun_t343:;
if((rg==0)){
goto ll_m68krun_z351;
}
if((rg<=16)){
vr=(((intptr_t)((uintptr_t)vd<<rg))&65535);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(16-rg))&1)<<31));
}else{
vr=0;
FC=0;
}
FX=FC;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d352;
ll_m68krun_z351:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d352:;
goto ll_m68krun_o346;
ll_m68krun_t344:;
if((rg==0)){
goto ll_m68krun_z353;
}
x=rg;
while((x>16)){
x=(x-17);
}
vr=vd;
y=(((intptr_t)FX>>31)&1);
while((x>0)){
u=(((intptr_t)vr>>15)&1);
vr=((((intptr_t)((uintptr_t)vr<<1))|y)&65535);
y=u;
x=(x-1);
}
FX=((intptr_t)((uintptr_t)y<<31));
FC=FX;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d354;
ll_m68krun_z353:;
vr=vd;
FV=0;
FC=FX;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d354:;
goto ll_m68krun_o346;
ll_m68krun_o346:;
PokeU((((intptr_t)&Reg[0])+((intptr_t)((uintptr_t)(op&7)<<2))),vr);
CLeft=(CLeft-(6+((intptr_t)((uintptr_t)rg<<1))));
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shrl:;
op=PeekU(PIP);
xo=2;
x=(((intptr_t)op>>9)&7);
if((op&32)){
x=(Reg[x]&63);
}else if((x==0)){
x=8;
}
rg=x;
vd=Reg[(op&7)];
y=(((intptr_t)op>>3)&3);
if((y==0)){
goto ll_m68krun_t355;
}
if((y==1)){
goto ll_m68krun_t356;
}
if((y==2)){
goto ll_m68krun_t357;
}
ll_m68krun_t358:;
if((rg==0)){
goto ll_m68krun_z360;
}
x=(rg&31);
vr=(((intptr_t)((uintptr_t)vd<<x))|(((intptr_t)vd>>(32-x))&(~((intptr_t)((uintptr_t)((intptr_t)((intptr_t)UINT64_C(2147483648))>>(32-x))<<1)))));
if((x==0)){
vr=vd;
}
FC=((intptr_t)((uintptr_t)(vr&1)<<31));
FV=0;
FZ=vr;
FN=FZ;
goto ll_m68krun_d361;
ll_m68krun_z360:;
vr=vd;
FV=0;
FC=0;
FZ=vr;
FN=FZ;
ll_m68krun_d361:;
goto ll_m68krun_o359;
ll_m68krun_t355:;
if((rg==0)){
goto ll_m68krun_z362;
}
if((rg<32)){
vr=((intptr_t)((uintptr_t)vd<<rg));
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(32-rg))&1)<<31));
x=((intptr_t)vd>>(31-rg));
if(((x==0)||(x==(-1)))){
FV=0;
}else{
FV=((intptr_t)UINT64_C(2147483648));
}
}else{
vr=0;
if((rg==32)){
FC=((intptr_t)((uintptr_t)(vd&1)<<31));
}else{
FC=0;
}
if((vd!=0)){
FV=((intptr_t)UINT64_C(2147483648));
}else{
FV=0;
}
}
FX=FC;
FZ=vr;
FN=FZ;
goto ll_m68krun_d363;
ll_m68krun_z362:;
vr=vd;
FV=0;
FC=0;
FZ=vr;
FN=FZ;
ll_m68krun_d363:;
goto ll_m68krun_o359;
ll_m68krun_t356:;
if((rg==0)){
goto ll_m68krun_z364;
}
if((rg<=32)){
vr=((intptr_t)((uintptr_t)vd<<rg));
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(32-rg))&1)<<31));
if((rg==32)){
vr=0;
FC=((intptr_t)((uintptr_t)(vd&1)<<31));
}
}else{
vr=0;
FC=0;
}
FX=FC;
FV=0;
FZ=vr;
FN=FZ;
goto ll_m68krun_d365;
ll_m68krun_z364:;
vr=vd;
FV=0;
FC=0;
FZ=vr;
FN=FZ;
ll_m68krun_d365:;
goto ll_m68krun_o359;
ll_m68krun_t357:;
if((rg==0)){
goto ll_m68krun_z366;
}
x=rg;
while((x>32)){
x=(x-33);
}
vr=vd;
y=(((intptr_t)FX>>31)&1);
while((x>0)){
u=((((intptr_t)vr>>31)&(~((intptr_t)((uintptr_t)((intptr_t)((intptr_t)UINT64_C(2147483648))>>31)<<1))))&1);
vr=(((intptr_t)((uintptr_t)vr<<1))|y);
y=u;
x=(x-1);
}
FX=((intptr_t)((uintptr_t)y<<31));
FC=FX;
FV=0;
FZ=vr;
FN=FZ;
goto ll_m68krun_d367;
ll_m68krun_z366:;
vr=vd;
FV=0;
FC=FX;
FZ=vr;
FN=FZ;
ll_m68krun_d367:;
goto ll_m68krun_o359;
ll_m68krun_o359:;
Reg[(op&7)]=vr;
CLeft=(CLeft-(8+((intptr_t)((uintptr_t)rg<<1))));
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shm0l:;
op=PeekU(PIP);
xo=2;
if((op&2048)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_a368;
goto *m68k_altw[op & 63];
ll_m68krun_a368:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
rg=1;
if((rg==0)){
goto ll_m68krun_z369;
}
if((rg<16)){
vr=(((intptr_t)((intptr_t)((intptr_t)((uintptr_t)vd<<16))>>16)>>rg)&65535);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(rg-1))&1)<<31));
}else{
if((vd&32768)){
vr=65535;
FC=((intptr_t)UINT64_C(2147483648));
}else{
vr=0;
FC=0;
}
}
FX=FC;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d370;
ll_m68krun_z369:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d370:;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shm0r:;
op=PeekU(PIP);
xo=2;
if((op&2048)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_a371;
goto *m68k_altw[op & 63];
ll_m68krun_a371:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
rg=1;
if((rg==0)){
goto ll_m68krun_z372;
}
if((rg<16)){
vr=(((intptr_t)((uintptr_t)vd<<rg))&65535);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(16-rg))&1)<<31));
x=((intptr_t)((intptr_t)((intptr_t)((uintptr_t)vd<<16))>>16)>>(15-rg));
if(((x==0)||(x==(-1)))){
FV=0;
}else{
FV=((intptr_t)UINT64_C(2147483648));
}
}else{
vr=0;
if((rg==16)){
FC=((intptr_t)((uintptr_t)(vd&1)<<31));
}else{
FC=0;
}
if((vd!=0)){
FV=((intptr_t)UINT64_C(2147483648));
}else{
FV=0;
}
}
FX=FC;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d373;
ll_m68krun_z372:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d373:;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shm1l:;
op=PeekU(PIP);
xo=2;
if((op&2048)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_a374;
goto *m68k_altw[op & 63];
ll_m68krun_a374:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
rg=1;
if((rg==0)){
goto ll_m68krun_z375;
}
if((rg<=16)){
vr=((intptr_t)vd>>rg);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(rg-1))&1)<<31));
}else{
vr=0;
FC=0;
}
FX=FC;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d376;
ll_m68krun_z375:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d376:;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shm1r:;
op=PeekU(PIP);
xo=2;
if((op&2048)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_a377;
goto *m68k_altw[op & 63];
ll_m68krun_a377:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
rg=1;
if((rg==0)){
goto ll_m68krun_z378;
}
if((rg<=16)){
vr=(((intptr_t)((uintptr_t)vd<<rg))&65535);
FC=((intptr_t)((uintptr_t)(((intptr_t)vd>>(16-rg))&1)<<31));
}else{
vr=0;
FC=0;
}
FX=FC;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d379;
ll_m68krun_z378:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d379:;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shm2l:;
op=PeekU(PIP);
xo=2;
if((op&2048)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_a380;
goto *m68k_altw[op & 63];
ll_m68krun_a380:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
rg=1;
if((rg==0)){
goto ll_m68krun_z381;
}
x=rg;
while((x>16)){
x=(x-17);
}
vr=vd;
y=(((intptr_t)FX>>31)&1);
while((x>0)){
u=(vr&1);
vr=(((intptr_t)vr>>1)|((intptr_t)((uintptr_t)y<<15)));
y=u;
x=(x-1);
}
FX=((intptr_t)((uintptr_t)y<<31));
FC=FX;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d382;
ll_m68krun_z381:;
vr=vd;
FV=0;
FC=FX;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d382:;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shm2r:;
op=PeekU(PIP);
xo=2;
if((op&2048)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_a383;
goto *m68k_altw[op & 63];
ll_m68krun_a383:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
rg=1;
if((rg==0)){
goto ll_m68krun_z384;
}
x=rg;
while((x>16)){
x=(x-17);
}
vr=vd;
y=(((intptr_t)FX>>31)&1);
while((x>0)){
u=(((intptr_t)vr>>15)&1);
vr=((((intptr_t)((uintptr_t)vr<<1))|y)&65535);
y=u;
x=(x-1);
}
FX=((intptr_t)((uintptr_t)y<<31));
FC=FX;
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d385;
ll_m68krun_z384:;
vr=vd;
FV=0;
FC=FX;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d385:;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shm3l:;
op=PeekU(PIP);
xo=2;
if((op&2048)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_a386;
goto *m68k_altw[op & 63];
ll_m68krun_a386:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
rg=1;
if((rg==0)){
goto ll_m68krun_z387;
}
x=(rg&15);
vr=((((intptr_t)vd>>x)|((intptr_t)((uintptr_t)vd<<(16-x))))&65535);
if((x==0)){
vr=vd;
}
FC=((intptr_t)((uintptr_t)(((intptr_t)vr>>15)&1)<<31));
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d388;
ll_m68krun_z387:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d388:;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_shm3r:;
op=PeekU(PIP);
xo=2;
if((op&2048)){
goto ll_m68krun_illegalop;
}
m68k_earet = &&ll_m68krun_a389;
goto *m68k_altw[op & 63];
ll_m68krun_a389:;
t=PageR[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
vd=PeekU((t+(ea&1048575)));
}else{
AeAddr=ea;
vd=M68kRd16(ea);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
rg=1;
if((rg==0)){
goto ll_m68krun_z390;
}
x=(rg&15);
vr=((((intptr_t)((uintptr_t)vd<<x))|((intptr_t)vd>>(16-x)))&65535);
if((x==0)){
vr=vd;
}
FC=((intptr_t)((uintptr_t)(vr&1)<<31));
FV=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
goto ll_m68krun_d391;
ll_m68krun_z390:;
vr=vd;
FV=0;
FC=0;
FZ=((intptr_t)((uintptr_t)vr<<16));
FN=FZ;
ll_m68krun_d391:;
t=PageW[(((intptr_t)ea>>12)&255)];
if(((t!=0)&&((ea&1)==0))){
PokeU((t+(ea&1048575)),vr);
}else{
AeAddr=ea;
M68kWr16(ea,vr);
if((AErr!=0)){
goto ll_m68krun_addrerr;
}
}
CLeft=(CLeft-8);
PIP=(PIP+xo);
if((CLeft<=0)){
goto ll_m68krun_done;
}
if((PIP>=PEnd)){
goto ll_m68krun_resync;
}
if(!instructions_left) goto ll_m68krun_done; instructions_left--; goto *m68k_dsp[*(unsigned short*)PIP >> 6];
ll_m68krun_illegalop:;
op=PeekU(PIP);
ExcPc=(PIP-PBase);
ExcVec=4;
ExcCyc=34;
goto ll_m68krun_takeexc;
ll_m68krun_linea:;
ExcPc=(PIP-PBase);
ExcVec=10;
ExcCyc=34;
goto ll_m68krun_takeexc;
ll_m68krun_linef:;
ExcPc=(PIP-PBase);
ExcVec=11;
ExcCyc=34;
goto ll_m68krun_takeexc;
ll_m68krun_privviol:;
ExcPc=(PIP-PBase);
ExcVec=8;
ExcCyc=34;
goto ll_m68krun_takeexc;
ll_m68krun_takeexc:;
M68kException(ExcVec,(ExcPc&UINT32_C(4294967295)));
CLeft=(CLeft-ExcCyc);
goto ll_m68krun_resync;
ll_m68krun_addrerr:;
AePc=(((PIP-PBase)+xo)-2);
ll_m68krun_addrerrp:;
if((SrHi&8192)){
x=5;
}else{
x=1;
}
M68kAddressError(AeAddr,(AePc&UINT32_C(4294967295)),(((((intptr_t)((uintptr_t)op<<16))|(op&65504))|AeCode)|x));
CLeft=((CLeft-50)+AeBack);
goto ll_m68krun_resync;
ll_m68krun_jumperr:;
if((SrHi&8192)){
x=30;
}else{
x=26;
}
M68kAddressError(AeAddr,(AePc&UINT32_C(4294967295)),((((intptr_t)((uintptr_t)op<<16))|(op&65504))|x));
CLeft=((CLeft-50)+AeBack);
goto ll_m68krun_resync;
ll_m68krun_done:;
AjInstructionCount=instruction_limit-instructions_left;
M68kCycles=((M68kCycles+Budget)-CLeft);
return (Budget-CLeft);
}
#include "ajtaji_bridge.inc"
