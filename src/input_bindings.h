#ifndef INPUT_BINDINGS_H
#define INPUT_BINDINGS_H

#include "xport.h"

typedef struct PAD_BUTTON_MAPPING
{
    uint32 low;
    uint32 high;
} PAD_BUTTON_MAPPING;

typedef struct PAD_BINDINGS
{
    PAD_BUTTON_MAPPING buttons[2][6];
    uint16 axes[2][6];
} PAD_BINDINGS;

extern PAD_BINDINGS input_bindings;

#endif
