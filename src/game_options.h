#ifndef GAME_OPTIONS_H
#define GAME_OPTIONS_H

#include "xport.h"

typedef struct GAME_OPTIONS
{
    uint8 difficulty;
    sint8 scr_x;
    sint8 scr_y;
} GAME_OPTIONS;

extern GAME_OPTIONS game_options;
void options_apply_video(void);

#endif
