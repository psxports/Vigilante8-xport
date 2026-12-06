#ifndef MATCH_STATE_H
#define MATCH_STATE_H

#include "xport.h"

typedef struct MATCH_STATE
{
    uint8 mode;
    uint8 arena;
    uint8 cars[8];
    uint8 opponent_flags[6];
    uint32 cheats;
    uint8 campaign_stage;
    uint32 gravity;
} MATCH_STATE;

typedef struct MATCH_SETTINGS
{
    uint8 mode;
    uint8 arena;
    uint8 cars[6];
    uint8 opponent_flags[4];
} MATCH_SETTINGS;

extern MATCH_STATE match_state;
extern MATCH_SETTINGS match_saved_settings;

void match_capture_settings(MATCH_SETTINGS *dst);
void match_restore_settings(const MATCH_SETTINGS *src);

#endif
