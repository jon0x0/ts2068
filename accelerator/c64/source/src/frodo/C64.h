#pragma once
#include "Cartridge.h"
class MOS6510;
class C64 {public:void RequestQuit(uint8_t){} void AutoStartOp(){} int KernalTrap(MOS6510*);};
