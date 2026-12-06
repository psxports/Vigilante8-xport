#include "game_clock.h"
#include "psx.h"

GAME_CLOCK game_clock = {0, 0, 0, 1, 0};

static uint16 timer_overflows;

sint32 game_timer_overflow(void)
{
    uint32 next;
    FUNCTION_MARKER(0x80014FF0u, "SLUS_005.10");
    next = timer_overflows + 1u;
    timer_overflows = (uint16)next;
    return next;
}

uint32 game_timer_read(void)
{
    uint32 counter;
    FUNCTION_MARKER(0x80015010u, "SLUS_005.10");
    counter = GetRCnt(0xF2000002u);
    return counter | ((uint32)timer_overflows << 16);
}
