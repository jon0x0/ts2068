// Explicit build profiles. GPIO voltage remains 3.3 V; only the core regulator
// target changes. Overclock profiles are hardware-unqualified test candidates.
#ifndef PICOCART_OVERCLOCK_KHZ
#define PICOCART_OVERCLOCK_KHZ 300000
#endif
#if PICOCART_OVERCLOCK_KHZ == 150000
#define PICOCART_PROFILE_VREG VREG_VOLTAGE_1_10
#define PICOCART_PROFILE_NAME "stock150"
#elif PICOCART_OVERCLOCK_KHZ == 200000
#define PICOCART_PROFILE_VREG VREG_VOLTAGE_1_15
#define PICOCART_PROFILE_NAME "oc200-strobed"
#elif PICOCART_OVERCLOCK_KHZ == 252000
#define PICOCART_PROFILE_VREG VREG_VOLTAGE_1_20
#define PICOCART_PROFILE_NAME "oc252-strobed"
#elif PICOCART_OVERCLOCK_KHZ == 300000
#define PICOCART_PROFILE_VREG VREG_VOLTAGE_1_20
#define PICOCART_PROFILE_NAME "oc300-strobed"
#else
#error "Unsupported PicoCart clock profile: use 150000, 200000, 252000 or 300000"
#endif
#include "hardware/vreg.h"
static bool picocart_overclock_running;
static void picocart_clock_startup(void) {
#if PICOCART_OVERCLOCK_KHZ > 150000
    sleep_us(100);
    // MENU selects the cartridge menu only; it does not select a slower clock.
    uint vco,post1,post2;
    if(!check_sys_clock_khz(PICOCART_OVERCLOCK_KHZ,&vco,&post1,&post2))return;
    vreg_set_voltage(PICOCART_PROFILE_VREG);
    sleep_ms(1);
    if(!set_sys_clock_khz(PICOCART_OVERCLOCK_KHZ,false)){
        vreg_set_voltage(VREG_VOLTAGE_1_10);return;
    }
    if(clock_get_hz(clk_sys)/1000!=PICOCART_OVERCLOCK_KHZ){
        set_sys_clock_khz(150000,true);
        vreg_set_voltage(VREG_VOLTAGE_1_10);return;
    }
    picocart_overclock_running=true;
#endif
}
static void picocart_clock_report(void) {
    printf("clock: %lu MHz, core %u mV, server %s, build %s\n",
        (unsigned long)(clock_get_hz(clk_sys)/1000000),
        550+50*(unsigned)vreg_get_voltage(),
        picocart_overclock_running?"strobed":"original-150",PICOCART_PROFILE_NAME);
}
