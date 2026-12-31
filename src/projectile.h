#ifndef PROJECTILE_H
#define PROJECTILE_H

#include "object.h"
#include "fixed_math.h"

typedef struct OWNED_PROJECTILE
{
    OBJECT object;
    OBJECT_REF owner;
} OWNED_PROJECTILE;

typedef struct PROJECTILE
{
    OWNED_PROJECTILE owned;
    OBJECT_REF target;
    VECTOR3 vel;
    sint16 timer[2];
} PROJECTILE;

typedef struct MINE_PARTICLE
{
    OBJECT object;
    VECTOR3 vel;
} MINE_PARTICLE;

extern const OBJECT_TYPE mine_particle_type;
extern const OBJECT_TYPE projectile_type;

PROJECTILE *projectile_create(OBJECT *owner, OBJECT *weapon, uint32 kind, OBJECT *effect);
sint32 projectile_handle_impact(PROJECTILE *projectile, OBJECT *target, uint32 has_contact, uint32 effect_kind, uint32 sound);

typedef struct VEHICLE VEHICLE;

PROJECTILE *projectile_spawn_falling(OBJECT *weapon, VEHICLE *owner, sint16 kind);
PROJECTILE *projectile_spawn_launcher(OBJECT *weapon, VEHICLE *owner, sint16 kind, uint16 parameter);

extern const OBJECT_HANDLER projectile_falling_handler, projectile_launcher_handler;
extern const OBJECT_HANDLER projectile_homing_handler, projectile_carrier_handler;

PROJECTILE *projectile_spawn_spinning(OBJECT *weapon, VEHICLE *owner, sint16 kind);

extern const OBJECT_HANDLER projectile_spinning_handler, projectile_attached_handler;

extern const OBJECT_HANDLER projectile_primary_handler;

PROJECTILE *projectile_spawn_ballistic(OBJECT *weapon, VEHICLE *owner, sint16 kind, uint16 trail_kind, uint16 blast_strength);
extern const OBJECT_HANDLER projectile_ballistic_handler;

PROJECTILE *projectile_spawn_mine(OBJECT *weapon, VEHICLE *owner, sint16 kind, const OBJECT_HANDLER *callback);
extern const OBJECT_HANDLER projectile_mine_handler, projectile_pull_mine_handler, projectile_cluster_mine_handler;

extern const OBJECT_HANDLER projectile_trail_handler;

extern const OBJECT_HANDLER projectile_knockback_handler, projectile_stun_mine_handler;

extern const OBJECT_HANDLER projectile_fragment_handler, projectile_smoke_shell_handler;

#endif
