#ifndef INPUT_RUMBLE_H
#define INPUT_RUMBLE_H

#include "xport.h"

typedef struct PAD_RUMBLE
{
    uint8 output[2];
    uint8 init_state;
    uint8 enabled;
    uint8 frames;
    uint8 strength;
    uint8 delay;
    uint8 decay;
} PAD_RUMBLE;

extern PAD_RUMBLE pad_rumble[2];
void input_rumble_start(uint32 port, uint32 frames, uint32 strength, uint32 delay, uint32 decay);
void input_rumble_set_frames(uint32 port, uint8 frames);
void input_rumble_set_decay(uint32 port, uint32 strength, uint32 delay, uint32 decay);

#endif
