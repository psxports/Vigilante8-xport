#ifndef AIRGRAVE_H
#define AIRGRAVE_H

#include "object.h"

typedef struct AIRGRAVE_BOMBER
{
    RIGID_OBJECT rigid;
    OBJECT_REF target;
} AIRGRAVE_BOMBER;

typedef struct AIRGRAVE_BOMB
{
    OBJECT object;
    VECTOR3 vel;
} AIRGRAVE_BOMB;

extern const OBJECT_TYPE bomber_type, bomb_type;

#endif
