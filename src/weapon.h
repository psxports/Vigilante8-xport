#ifndef WEAPON_H
#define WEAPON_H

#include "object.h"
#include "projectile.h"
#include "navigation.h"

typedef struct CLOUD_STRIKE
{
    OBJECT object;
    OBJECT_REF impact;
    uint16 age;
} CLOUD_STRIKE;

typedef struct CRITTER_PROJECTILE
{
    OWNED_PROJECTILE owned;
    OBJECT_REF target;
    sint32 target_id;
    VECTOR3 vel;
    NAV_PATH_STATE navigation;
} CRITTER_PROJECTILE;

// buffers retain signed packed-height deltas for exact restoration
typedef struct QUAKE_EFFECT
{
    OBJECT object;
    OBJECT_REF owner;
    uint32 tick;
    sint16 cur[32][32], prev[32][32];
    uint8 radial[32][32];
} QUAKE_EFFECT;

// collision routing uses the common owned-projectile prefix
typedef struct SCATTER_PROJECTILE
{
    OWNED_PROJECTILE owned;
    VECTOR3 vel;
    uint16 age;
} SCATTER_PROJECTILE;

typedef struct SWARM_PARTICLE
{
    OBJECT object;
    uint8 lifetime;
    VECTOR3 vel;
} SWARM_PARTICLE;

extern const OBJECT_TYPE cloud_strike_type, cloud_impact_type, critter_type;
extern const OBJECT_TYPE quake_type, quake_impact_type, scatter_projectile_type, swarm_particle_type;

typedef struct WEAPON
{
    OBJECT object;
    const OBJECT_TEMPLATE *mount;
} WEAPON;

extern const OBJECT_TYPE weapon_type;

uint32 weapon_update_mount(OBJECT *object, uint32 advance);

const OBJECT_HANDLER *weapon_special_handler(uint32 kind);
extern const OBJECT_HANDLER weapon_type_1_handler;
extern const OBJECT_HANDLER weapon_type_2_handler;
extern const OBJECT_HANDLER weapon_type_3_handler;
extern const OBJECT_HANDLER weapon_type_4_handler;
extern const OBJECT_HANDLER weapon_type_5_handler;
extern const OBJECT_HANDLER weapon_special_0_handler;
extern const OBJECT_HANDLER weapon_special_1_handler;
extern const OBJECT_HANDLER weapon_special_2_handler;
extern const OBJECT_HANDLER weapon_special_3_handler;
extern const OBJECT_HANDLER weapon_special_4_handler;
extern const OBJECT_HANDLER weapon_special_5_handler;
extern const OBJECT_HANDLER weapon_special_6_handler;
extern const OBJECT_HANDLER weapon_special_7_handler;
extern const OBJECT_HANDLER weapon_special_8_handler;
extern const OBJECT_HANDLER weapon_special_9_handler;
extern const OBJECT_HANDLER weapon_special_10_handler;
extern const OBJECT_HANDLER weapon_special_11_handler;
extern const OBJECT_HANDLER weapon_special_12_handler;

extern const OBJECT_HANDLER weapon_primary_handler;

#endif
