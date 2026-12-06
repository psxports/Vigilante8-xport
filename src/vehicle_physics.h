#ifndef VEHICLE_PHYSICS_H
#define VEHICLE_PHYSICS_H

#include "xport.h"
#include "collision_format.h"
#include "object.h"
#include "vector_math.h"

typedef struct VEHICLE VEHICLE;

typedef struct RIGID_OBJECT
{
    OBJECT object;
    VECTOR3 velocity;
    VECTOR3 angular_velocity;
    VECTOR3_SHORT inverse_inertia;
    uint16 mass;
} RIGID_OBJECT;

typedef struct VEHICLE_WHEEL
{
    OBJECT object;
    sint32 compression_limit;
    sint32 rest_y;
    sint32 initial_y;
    sint16 spring;
    sint16 damper;
    sint32 radius;
    sint32 spin_scale;
    sint32 spin_velocity;
} VEHICLE_WHEEL;

typedef uint8 VEHICLE_WHEEL_ROTATION_COPY_CHECK[offsetof(TEMPLATE_ROTATION, x) == 0 && offsetof(TEMPLATE_ROTATION, y) == sizeof(sint16) && offsetof(TEMPLATE_ROTATION, z) == sizeof(uint32) ? 1 : -1];

extern const OBJECT_TYPE vehicle_wheel_type;

uint32 rigid_advance(RIGID_OBJECT *object);
uint32 saucer_step_physics(VEHICLE *object);

uint32 object_step_corner_physics(RIGID_OBJECT *object, const COLLISION_BOUNDS *bounds);

uint32 vehicle_update_physics(VEHICLE *object);

#endif
