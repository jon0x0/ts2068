#pragma once
#include <stdint.h>
class IEC {public:uint8_t Out(uint8_t,bool){return 0x80;}uint8_t OutATN(uint8_t){return 0x80;}uint8_t OutSec(uint8_t){return 0x80;}uint8_t In(uint8_t &v){v=255;return 0x80;}void SetATN(){}void RelATN(){}void Turnaround(){}void Release(){}};
