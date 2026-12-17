#pragma once
#include <stdint.h>
#define DISPLAY_X 384
extern uint8_t frodo_scanline[384];
class Display {public:uint8_t *BitmapBase(){return frodo_scanline;}int BitmapXMod(){return 0;}};
