#ifndef DRIVE_CONTROLS_H
#define DRIVE_CONTROLS_H

#include "input_cache.h"

typedef struct VEHICLE VEHICLE;

uint32 weapons_apply_controls(VEHICLE *object, PAD_INPUT *input);

#endif
