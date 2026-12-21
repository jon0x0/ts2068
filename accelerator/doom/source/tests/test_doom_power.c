#include "power.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 doom_power_state p={0};
 for(unsigned i=0;i<9;i++)assert(!doom_power_sample(&p,3000));
 assert(!doom_power_sample(&p,2600));assert(!p.good);
 for(unsigned i=0;i<9;i++)assert(!doom_power_sample(&p,3000));
 assert(doom_power_sample(&p,3000));
 assert(doom_power_sample(&p,2600)); /* Existing hysteresis after switch-on. */
 assert(!doom_power_sample(&p,2481));assert(!p.good);
 for(unsigned i=0;i<50;i++){
  assert(!doom_power_sample(&p,3000));
  assert(!doom_power_sample(&p,2730));
 }
 assert(!p.good); /* Scattered good samples must never accumulate. */
 for(unsigned i=0;i<9;i++)assert(!doom_power_sample(&p,2731));
 assert(doom_power_sample(&p,2731));
 assert(doom_power_sample(&p,2482));
 assert(!doom_power_sample(&p,0));
 puts("DOOM power gate: consecutive qualification, threshold boundaries, hysteresis and immediate off PASS");
}
