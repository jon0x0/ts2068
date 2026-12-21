/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "pico/time.h"
#include "i_timer.h"
#include "bridge.h"
int I_GetTime(void){return (int)((time_us_64()*TICRATE)/1000000u);}
int I_GetTimeMS(void){return (int)(time_us_64()/1000u);}
void I_Sleep(int ms){if(ms>0)busy_wait_ms((uint32_t)ms);doom_bus_poll();}
void I_WaitVBL(int n){if(n>0)I_Sleep(n*1000/70);}
void I_InitTimer(void){}
