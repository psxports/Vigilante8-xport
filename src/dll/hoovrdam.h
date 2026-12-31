#ifndef HOOVRDAM_H
#define HOOVRDAM_H

#include "object.h"
#include "terrain.h"

typedef struct HOOVER_CONTROLLER
{
    OBJECT object;
    uint32 water_timer, water_frame;
    TERRAIN_WATER_ANIMATION *water;
    uint32 contact_counter;
} HOOVER_CONTROLLER;

extern const OBJECT_TYPE hoover_controller_type;
extern const OBJECT_HANDLER hoover_vehicle_return_handler;

#endif
