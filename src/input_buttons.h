#ifndef INPUT_BUTTONS_H
#define INPUT_BUTTONS_H

#include "xport.h"

typedef struct INPUT_BUTTONS
{
    uint32 held;
    uint32 pad[2];
} INPUT_BUTTONS;

extern INPUT_BUTTONS input_buttons;

#endif
