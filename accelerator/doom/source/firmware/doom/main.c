/* SPDX-License-Identifier: MIT
 * Dedicated PicoCart application. No VGA, I2S, UART or flash filesystem pins. */
#include "pico/stdlib.h"
#include "bridge.h"
extern void D_DoomMain(void);
int main(void){
 doom_bus_init();
 busy_wait_ms(20); /* Let the independent dock-power monitor settle. */
 D_DoomMain();
 for(;;)doom_bus_poll();
}
