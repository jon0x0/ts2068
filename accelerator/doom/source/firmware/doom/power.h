/* SPDX-License-Identifier: MIT */
#ifndef DOOM_POWER_H
#define DOOM_POWER_H
typedef struct { unsigned good,on; } doom_power_state;
static inline unsigned doom_power_sample(doom_power_state *state,unsigned sample){
 if(sample<2482){state->good=state->on=0;}
 else if(!state->on){
  if(sample<=2730)state->good=0;
  else if(++state->good>=10)state->on=1;
 }
 return state->on;
}
#endif
