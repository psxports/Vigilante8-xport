#ifndef INPUT_CACHE_H
#define INPUT_CACHE_H

#include "xport.h"

typedef union PAD_AXES
{
    uint32 packed;
    uint8 val[4];
} PAD_AXES;

typedef struct PAD_INPUT
{
    sint16 type;
    uint16 repeat_ticks;
    uint32 dir_history;
    uint32 buttons;
    uint32 raw_buttons;
    PAD_AXES axes;
    PAD_AXES prev_axes;
} PAD_INPUT;

extern PAD_INPUT pad_input[2];

#endif
