#ifndef CANYNLND_H
#define CANYNLND_H

#include "object.h"

typedef struct CANYON_ROCK CANYON_ROCK;

typedef struct CANYON_CONTROLLER
{
    OBJECT object;
    CANYON_ROCK *first, *last;
    uint32 rock_count;
} CANYON_CONTROLLER;

struct CANYON_ROCK
{
    OBJECT object;
    VECTOR3 vel;
    SVECTOR spin;
    uint16 spin_scale;
    CANYON_CONTROLLER *controller;
    CANYON_ROCK *prev, *next;
};

typedef struct CANYON_BEAM
{
    OBJECT object;
    OBJECT_REF anchor, passenger;
} CANYON_BEAM;

extern const OBJECT_TYPE canyon_controller_type, canyon_rock_type, canyon_beam_type;

#endif
