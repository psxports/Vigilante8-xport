#include <string.h>

#include "match_state.h"
#include "xport_trace.h"

MATCH_STATE match_state = {0xFFu, 0u, {0, 0xFFu, 0, 1, 2, 3, 0xFFu, 0xFFu}, {1, 1, 1, 1, 1, 1}, 0, 0, 11520u};
MATCH_SETTINGS match_saved_settings;

void match_capture_settings(MATCH_SETTINGS *dst)
{
    FUNCTION_MARKER(0x80011BE4u, "SLUS_005.10");
    dst->mode = match_state.mode;
    dst->arena = match_state.arena;
    memcpy(dst->cars, match_state.cars, sizeof(dst->cars));
    memcpy(dst->opponent_flags, match_state.opponent_flags, sizeof(dst->opponent_flags));
}

void match_restore_settings(const MATCH_SETTINGS *src)
{
    FUNCTION_MARKER(0x80011C58u, "SLUS_005.10");
    match_state.mode = src->mode;
    match_state.arena = src->arena;
    memcpy(match_state.cars, src->cars, sizeof(src->cars));
    memcpy(match_state.opponent_flags, src->opponent_flags, sizeof(src->opponent_flags));
}
