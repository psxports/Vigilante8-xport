#ifndef GAME_DIAGNOSTICS_H
#define GAME_DIAGNOSTICS_H

#include <stdio.h>

#ifndef NDEBUG
    #define GAME_DEBUG_PRINTF(...) printf(__VA_ARGS__)
    #define GAME_DEBUG_FPRINTF(...) fprintf(__VA_ARGS__)
    #define GAME_DEBUG_PUTS(...) puts(__VA_ARGS__)
#else
    #define GAME_DEBUG_PRINTF(...) ((void)0)
    #define GAME_DEBUG_FPRINTF(...) ((void)0)
    #define GAME_DEBUG_PUTS(...) ((void)0)
#endif

#endif
