#ifndef EFFECT_DEBRIS_H
#define EFFECT_DEBRIS_H

#include "object_callback.h"
#include "pickup.h"
#include "vector_math.h"

extern const OBJECT_TYPE debris_type;
extern const OBJECT_HANDLER debris_billboard_handler, debris_handler, weapon_pickup_handler;

OBJECT *object_detach_to_debris(OBJECT *object);

#endif
