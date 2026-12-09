#ifndef EFFECT_H
#define EFFECT_H

#include "object.h"
#include "pickup.h"
#include "fixed_math.h"

typedef struct EFFECT_PARTICLE
{
    OBJECT object;
    VECTOR3 vel;
} EFFECT_PARTICLE;

typedef struct PARTICLE_EMITTER
{
    OBJECT object;
    uint16 timer, period;
    sint32 speed, vertical;
    uint16 tpl;
    RESOURCE *res;
} PARTICLE_EMITTER;

extern const OBJECT_TYPE effect_particle_type, particle_emitter_type;
extern const OBJECT_HANDLER effect_particle_handler;

extern const OBJECT_HANDLER particle_emitter_handler, particle_damage_handler;
extern const VECTOR3 effect_origin;
PARTICLE_EMITTER *particle_emitter_create(RESOURCE *res, uint32 kind, const sint32 *pos);

OBJECT *spiral_emitter_create(RESOURCE *res, uint32 kind, const sint32 *pos);

extern const OBJECT_TYPE debris_type;
extern const OBJECT_HANDLER debris_billboard_handler, debris_handler, weapon_pickup_handler;

OBJECT *object_detach_to_debris(OBJECT *object);

OBJECT *effect_create_chain(RESOURCE *res, uint32 idx, const MATRIX *matrix, uint32 mode);

OBJECT *effect_spawn_at(const sint32 *pos, uint32 kind);
OBJECT *effect_ground_at(const sint32 *pos, uint16 kind, sint32 duration);
void effect_flash_at(const sint32 *pos, uint32 color);

extern const OBJECT_TYPE effect_tumble_type;
extern const OBJECT_HANDLER effect_ground_handler;

OBJECT *effect_spawn_sparks(const sint32 *pos);

extern const OBJECT_HANDLER effect_burst_sparks_handler;

OBJECT *effect_splash_create(uint32 image, const sint32 *point, RESOURCE *asset, uint16 kind, uint16 child_kind, uint16 interval, uint32 lifetime);

#endif
