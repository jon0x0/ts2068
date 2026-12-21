/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
extern uint8_t doom_dock_low[16384],doom_dock_high[16384];
void doom_bus_init(void);
void doom_bus_prepare(void);
void doom_bus_poll(void);
void doom_video_row(unsigned,const uint16_t *);
void doom_video_present(void);
void doom_bus_publish(unsigned mode,unsigned part,unsigned last,unsigned bytes);
void doom_sound_tick(uint32_t now);
void doom_input_poll(void);
void doom_input_sample(void);
void doom_input_commit(void);
#ifdef __cplusplus
}
#endif
