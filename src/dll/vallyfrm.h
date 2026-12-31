#ifndef VALLYFRM_H
#define VALLYFRM_H

#include "xport.h"
#include "terrain.h"

typedef struct VALLEY_CONTROLLER
{
    OBJECT object;
    uint32 water_timer, water_frame;
    TERRAIN_WATER_ANIMATION *water;
    uint32 contact_counter;
} VALLEY_CONTROLLER;

typedef struct VALLEY_FARM_STATE
{
    uint32 wave_count;
} VALLEY_FARM_STATE;

extern const OBJECT_TYPE valley_controller_type;
extern VALLEY_FARM_STATE valley_farm_state;

#endif
