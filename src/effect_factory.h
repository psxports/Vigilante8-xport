#ifndef EFFECT_FACTORY_H
#define EFFECT_FACTORY_H

#include "object_lifecycle.h"
#include "effect_debris.h"
#include "effect_particle.h"

OBJECT *effect_create_chain(RESOURCE *resource, uint32 idx, const MATRIX *matrix, uint32 mode);

OBJECT *effect_spawn_at(const sint32 *pos, uint32 kind);
OBJECT *effect_ground_at(const sint32 *pos, uint16 kind, sint32 duration);
void effect_flash_at(const sint32 *pos, uint32 color);

extern const OBJECT_TYPE effect_tumble_type;
extern const OBJECT_HANDLER effect_ground_handler;

OBJECT *effect_spawn_sparks(const sint32 *pos);

extern const OBJECT_HANDLER effect_burst_sparks_handler;

#endif
