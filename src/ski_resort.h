#ifndef SKI_RESORT_H
#define SKI_RESORT_H

#include "object_registry.h"
#include "psx.h"

typedef struct SKI_CONTROLLER
{
    OBJECT object;
    OBJECT_LIST supports;
    LINE_F2 *cables[2];
    uint32 cable_count, ball_count, pine_count;
    OBJECT *gondola[2];
    uint16 phase, countdown;
} SKI_CONTROLLER;

#endif
