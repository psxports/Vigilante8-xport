#ifndef COLLISION_FORMAT_H
#define COLLISION_FORMAT_H

#include "xport.h"
#include "vector_math.h"

/* decoded BIN shape records, separate from runtime object ownership */
typedef struct COLLISION_SHAPE
{
    uint16 kind;
    uint16 count;
} COLLISION_SHAPE;

typedef struct COLLISION_VIEW
{
    const COLLISION_SHAPE *recs;
    uint32 bytes;
} COLLISION_VIEW;

typedef struct COLLISION_BOUNDS
{
    VECTOR3 lower, upper;
} COLLISION_BOUNDS;

typedef struct COLLISION_BOX
{
    COLLISION_SHAPE header;
    COLLISION_BOUNDS bounds;
} COLLISION_BOX;

typedef uint8 COLLISION_BOUNDS_LAYOUT_CHECK[sizeof(COLLISION_BOUNDS) == 24 && offsetof(COLLISION_BOUNDS, upper) == 12 && sizeof(COLLISION_BOX) == 28 && offsetof(COLLISION_BOX, bounds) == 4 ? 1 : -1];

typedef struct COLLISION_PLANE
{
    uint32 n_xy;
    uint32 n_z_pad;
    sint32 distance;
} COLLISION_PLANE;

#endif
