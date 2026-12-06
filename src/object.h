#ifndef OBJECT_H
#define OBJECT_H

#include <stddef.h>

#include "resource.h"
#include "ground_model.h"

typedef struct OBJECT_HANDLER OBJECT_HANDLER;
typedef struct PARTICLE_POOL PARTICLE_POOL;

typedef struct OBJECT_TYPE
{
    size_t size;
    void (*release)(OBJECT *object);
} OBJECT_TYPE;

typedef struct OBJECT_FACTORY
{
    const OBJECT_TYPE *type;
    OBJECT *(*create)(RESOURCE *resource, uint32 idx);
} OBJECT_FACTORY;

typedef union OBJECT_MATRIX
{
    MATRIX sdk;

    struct
    {
        sint16 m[3][3];
        uint16 scale_hint;
        sint32 t[3];
    };
} OBJECT_MATRIX;

/* the game scale hint shares the SDK matrix padding */
typedef uint8 OBJECT_MATRIX_LAYOUT_CHECK[sizeof(OBJECT_MATRIX) == sizeof(MATRIX) && offsetof(OBJECT_MATRIX, t) == offsetof(MATRIX, t) && offsetof(OBJECT_MATRIX, scale_hint) == sizeof(((MATRIX *)0)->m) ? 1 : -1];

typedef struct OBJECT_REF
{
    OBJECT *object, *owner;
    struct OBJECT_REF *target_next, **target_back;
    struct OBJECT_REF *owner_next, **owner_back;
} OBJECT_REF;

typedef struct DEBRIS_MOTION
{
    TEMPLATE_ROTATION spin;
    uint8 bounces, active;
    VECTOR3 velocity;
    OBJECT_REF target;
} DEBRIS_MOTION;

struct OBJECT
{
    uint32 flags;
    uint8 kind;
    sint8 voice;
    sint16 id;
    uint8 state, phase;
    uint16 template_idx;

    union
    {
        uint16 health, ammo;
    };

    uint16 attributes;
    OBJECT_MATRIX transform;
    MODEL *model;
    OBJECT *next, *child;
    /* previous sibling or parent in the hierarchy back chain */
    OBJECT *back;
    TEMPLATE_ROTATION rotation;
    uint16 anim_tick;
    VECTOR3 pos;
    uint32 extent;
    RESOURCE *resource;
    COLLISION_VIEW shape;
    RESOURCE_DATA animation;
    const OBJECT_HANDLER *handler;
    MODEL *lod_model;
    uint32 lod_distance;

    union
    {
        GROUND_MODEL *ground;
        OBJECT_TEMPLATE *definition;
    } attachment;

    OBJECT_REF support;

    union
    {
        OBJECT_REF link;
        OBJECT_TEMPLATE *definition;
        PARTICLE_POOL *pool;
    } target;

    TEXTURE *hud_tex;
    const OBJECT_TYPE *type;
    const OBJECT_FACTORY *factory;
    DEBRIS_MOTION debris;
    OBJECT_REF *references, *owned_references;
    OBJECT *release_next;
    uint32 release_queued;
};

extern const OBJECT_TYPE object_base_type;

#endif
