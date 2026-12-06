#ifndef MATCH_RESULTS_H
#define MATCH_RESULTS_H

#include "font.h"

typedef struct VEHICLE VEHICLE;

typedef struct MATCH_RESULT
{
    uint32 win;
    uint32 objective;
    uint32 ticks;
    uint32 score[2];
    uint8 event_count;
    uint8 unlocked_car;
} MATCH_RESULT;

extern MATCH_RESULT match_result;

uint32 results_append_statistics(uint8 *text, uint32 capacity, const VEHICLE *rec);

FONT_OVERLAY *results_build_overlay(FONT *font);

#endif
