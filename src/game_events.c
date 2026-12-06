#include <stdlib.h>

#include "game.h"
#include "psx.h"

void game_bind_events(void)
{
    if (!psx_vblank_bind_host_counter(&game_clock.vblank_tick))
        abort();
}
