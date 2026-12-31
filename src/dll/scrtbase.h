#ifndef SCRTBASE_H
#define SCRTBASE_H

#include "object.h"

typedef struct SECRET_TURRET
{
    OBJECT object;
    OBJECT_REF target;
} SECRET_TURRET;

typedef struct SECRET_GROUND_WAVE
{
    OBJECT object;
    uint32 counter;
    uint16 cur[32][32];
    sint16 prev[32][32];
    uint8 radius[32][32];
} SECRET_GROUND_WAVE;

typedef struct SECRET_ROCKET_SMOKE
{
    OBJECT object;
    VECTOR3 vel;
    uint16 spin;
} SECRET_ROCKET_SMOKE;

typedef struct SECRET_HOMING_ROCKET
{
    OBJECT object;
    OBJECT_REF target;
    VECTOR3 vel;
    uint16 timer;
} SECRET_HOMING_ROCKET;

typedef struct SECRET_MISSILE_SILO
{
    OBJECT object;
    OBJECT *door;
} SECRET_MISSILE_SILO;

typedef struct SECRET_AURORA
{
    RIGID_OBJECT rigid;
    sint32 speed;
} SECRET_AURORA;

extern const OBJECT_TYPE secret_turret_type, secret_ground_wave_type, secret_rocket_smoke_type;
extern const OBJECT_TYPE secret_homing_rocket_type, secret_missile_silo_type, secret_proto_saucer_type, secret_aurora_type;

typedef struct SECRET_BASE_STATE
{
    uint32 rocket_active;
} SECRET_BASE_STATE;

extern SECRET_BASE_STATE secret_base_state;

typedef struct OBJECT OBJECT;
typedef struct VEHICLE VEHICLE;

#endif
