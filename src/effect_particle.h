#ifndef EFFECT_PARTICLE_H
#define EFFECT_PARTICLE_H
#include "object_callback.h"

typedef struct EFFECT_PARTICLE
{
    OBJECT object;
    VECTOR3 velocity;
} EFFECT_PARTICLE;

typedef struct PARTICLE_EMITTER
{
    OBJECT object;
    uint16 timer, period;
    sint32 speed, vertical;
    uint16 template_idx;
    RESOURCE *resource;
} PARTICLE_EMITTER;

extern const OBJECT_TYPE effect_particle_type, particle_emitter_type;
extern const OBJECT_HANDLER effect_particle_handler;

extern const OBJECT_HANDLER particle_emitter_handler, particle_damage_handler;
extern const VECTOR3 effect_origin;
PARTICLE_EMITTER *particle_emitter_create(RESOURCE *resource, uint32 kind, const sint32 *pos);

OBJECT *spiral_emitter_create(RESOURCE *resource, uint32 kind, const sint32 *pos);

#endif
