#ifndef FRAME_CALLBACKS_H
#define FRAME_CALLBACKS_H

#include "psx.h"

typedef struct FRAME_CALLBACKS
{
    PsxInterruptCallback flip_prev;
    PsxInterruptCallback transition_prev;
    DISPENV *disp;
    uint32 *ordering;
    uint32 flipped;
    uint32 drawn;
} FRAME_CALLBACKS;

extern FRAME_CALLBACKS frame_callbacks;

void frame_flip(void);
uint32 frame_wait_for_flip(void);
void frame_submit(DISPENV *disp, DRAWENV *draw, uint32 *ordering, uint32 *end);

#endif
