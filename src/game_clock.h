#ifndef GAME_CLOCK_H
#define GAME_CLOCK_H

#include "xport.h"

typedef struct GAME_CLOCK
{
    uint32 sim_tick;
    uint16 anim_tick;
    uint32 vblank_tick;
    uint32 use_vblank_ticks;
    uint32 frame_count;
} GAME_CLOCK;

extern GAME_CLOCK game_clock;

sint32 game_timer_overflow(void);
uint32 game_timer_read(void);

#endif
