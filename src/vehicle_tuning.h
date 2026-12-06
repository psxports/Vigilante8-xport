#ifndef VEHICLE_TUNING_H
#define VEHICLE_TUNING_H

#include "xport.h"
#include "vector_math.h"

enum VEHICLE_AXLE
{
    VEHICLE_AXLE_FRONT,
    VEHICLE_AXLE_REAR,
    VEHICLE_AXLE_COUNT
};

enum VEHICLE_VARIANT
{
    VEHICLE_VARIANT_0,
    VEHICLE_VARIANT_1,
    VEHICLE_VARIANT_2,
    VEHICLE_VARIANT_3,
    VEHICLE_VARIANT_4,
    VEHICLE_VARIANT_5,
    VEHICLE_VARIANT_6,
    VEHICLE_VARIANT_7,
    VEHICLE_VARIANT_8,
    VEHICLE_VARIANT_9,
    VEHICLE_VARIANT_10,
    VEHICLE_VARIANT_11,
    VEHICLE_VARIANT_SAUCER,
    VEHICLE_VARIANT_COUNT
};

enum VEHICLE_DISP_STAT
{
    VEHICLE_DISP_STAT_0,
    VEHICLE_DISP_STAT_1,
    VEHICLE_DISP_STAT_2,
    VEHICLE_DISP_STAT_COUNT
};

enum VEHICLE_GEAR
{
    VEHICLE_GEAR_REVERSE,
    VEHICLE_GEAR_NEUTRAL,
    VEHICLE_GEAR_1,
    VEHICLE_GEAR_2,
    VEHICLE_GEAR_3,
    VEHICLE_GEAR_COUNT
};

typedef struct VEHICLE_TUNING
{
    uint16 wheel_template[VEHICLE_AXLE_COUNT];
    sint16 spring[VEHICLE_AXLE_COUNT];
    sint16 damper[VEHICLE_AXLE_COUNT];
    uint8 wheel_flags;
    uint8 variant;
    uint8 throttle_limit;
    uint8 drag;
    sint32 air_drag;
    VECTOR3_SHORT inverse_inertia;
    uint16 mass;
    uint16 health;
    sint8 steering_base;
    sint8 steering_speed;
    uint8 disp_stats[VEHICLE_DISP_STAT_COUNT];
} VEHICLE_TUNING;

extern const VEHICLE_TUNING vehicle_tuning[VEHICLE_VARIANT_COUNT];

extern const uint16 vehicle_gear_pitch[VEHICLE_GEAR_COUNT];
extern const VECTOR3 vehicle_burnout_impulse;
extern const VECTOR3 vehicle_burnout_point;

#endif
