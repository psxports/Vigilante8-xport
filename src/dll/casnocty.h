#ifndef CASNOCTY_H
#define CASNOCTY_H

#include "object.h"
#include "navigation.h"

typedef struct CASINO_BLIMP
{
    OBJECT object;
    VECTOR3 vel;
    OBJECT *dst;
    NAV_PATH_STATE navigation;
    const PSX_RECT *bounds;
    sint16 steering;
    uint16 timer;
} CASINO_BLIMP;

typedef struct CASINO_STEAM
{
    OBJECT object;
    uint16 timer, period;
    uint32 speed, vertical;
} CASINO_STEAM;

typedef struct CASINO_WATER_ENTRY
{
    struct CASINO_WATER_ENTRY *next, *prev;
    OBJECT_REF target;
    uint32 deadline;
} CASINO_WATER_ENTRY;

typedef struct CASINO_WATER
{
    OBJECT object;
    CASINO_WATER_ENTRY *first, *last;
} CASINO_WATER;

extern const OBJECT_TYPE casino_steam_type, blimp_type, casino_water_type;
void casino_water_release(OBJECT *object);

#endif
