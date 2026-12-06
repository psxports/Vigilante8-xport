#ifndef INPUT_REPLAY_H
#define INPUT_REPLAY_H

#include "match_state.h"

typedef struct REPLAY_FRAME
{
    uint16 ticks;
    uint16 buttons;
} REPLAY_FRAME;

typedef struct REPLAY_FILE
{
    uint8 mode;
    uint8 arena;
    uint8 cars[6];
    REPLAY_FRAME frames[];
} REPLAY_FILE;

typedef struct INPUT_REPLAY
{
    REPLAY_FILE *file;
    uint32 frame_count;
    uint32 cursor;
    uint32 mode;
    uint16 remaining;
} INPUT_REPLAY;

extern INPUT_REPLAY input_replay;

uint32 replay_rec(void);
uint32 replay_start(void);
uint32 replay_start_if(uint32 gate);
uint32 replay_stop(void);
uint32 replay_load(const char *path);
void replay_release(void);

#endif
