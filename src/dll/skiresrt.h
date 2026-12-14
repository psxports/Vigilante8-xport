#ifndef SKIRESRT_H
#define SKIRESRT_H

#include "object.h"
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

extern const OBJECT_FACTORY ski_snow_factory;
extern const OBJECT_HANDLER ski_snow_handler;
const OBJECT_LIST *ski_cable_supports(void);

#endif
