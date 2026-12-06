#ifndef EFFECT_SPLASH_H
#define EFFECT_SPLASH_H

#include "object.h"

OBJECT *effect_splash_create(uint32 image, const sint32 *point, RESOURCE *asset, uint16 kind, uint16 child_kind, uint16 interval, uint32 lifetime);

#endif
