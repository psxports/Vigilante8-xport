#include "game_options.h"
#include "psx.h"
#include "xport_trace.h"

GAME_OPTIONS game_options = {1, 0, 0};

void options_apply_video(void)
{
    DISPENV env;
    sint32 x, y;
    FUNCTION_MARKER(0x0000A070u, "SHELL.DLL");
    (void)SetDefDispEnv(&env, 0, 0, 640, 480);
    x = game_options.scr_x;
    y = game_options.scr_y;
    env.screen.x = (sint16)x;
    env.screen.y = (sint16)y;
    (void)PutDispEnv(&env);
}
