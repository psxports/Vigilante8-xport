#ifndef WILDWEST_H
#define WILDWEST_H

#include "object.h"
#include "navigation.h"

typedef struct WILDWEST_TRAIN
{
    RIGID_OBJECT rigid;
    ROAD_CURVE *curve;
    sint32 speed;
    uint32 forward, phase;
} WILDWEST_TRAIN;

typedef struct WILDWEST_DUST
{
    OBJECT object;
    NAV_PATH_STATE path;
} WILDWEST_DUST;

typedef struct WILDWEST_TUMBLEWEED
{
    OBJECT object;
    VECTOR3 vel;
    SVECTOR spin;
    uint16 spin_scale;
} WILDWEST_TUMBLEWEED;

extern const OBJECT_TYPE wildwest_train_type, wildwest_dust_type, wildwest_tumbleweed_type;

#endif
