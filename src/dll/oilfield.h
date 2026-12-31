#ifndef OILFIELD_H
#define OILFIELD_H

#include "object.h"

enum
{
    OIL_PARTICLE_COUNT = 128
};

typedef struct OIL_SPHERE
{
    OBJECT object;
    uint32 fragment_template;
} OIL_SPHERE;

typedef struct OIL_SPHERE_FRAGMENT
{
    OBJECT object;
    VECTOR3 vel;
    SVECTOR spin;
    uint16 spin_scale;
} OIL_SPHERE_FRAGMENT;

struct PARTICLE_POOL
{
    OBJECT *free;
};

typedef struct OIL_PARTICLE
{
    OBJECT object;
    VECTOR3 vel;
} OIL_PARTICLE;

typedef struct OIL_EMITTER
{
    OBJECT object;
    uint16 timer, period;
    uint32 speed_xz, speed_y, speed_z;
    PARTICLE_POOL *pool;
} OIL_EMITTER;

typedef struct OIL_PIPE
{
    OBJECT object;
    OBJECT_REF emitter;
} OIL_PIPE;

extern PARTICLE_POOL oil_particles;
extern const OBJECT_TYPE oil_sphere_type, oil_sphere_fragment_type, oil_particle_type, oil_emitter_type, oil_pipe_type;

extern const OBJECT_FACTORY oilfield_sphere_1_factory;
extern const OBJECT_HANDLER oilfield_sphere_1_handler;

#endif
