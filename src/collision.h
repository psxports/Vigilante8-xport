#ifndef COLLISION_H
#define COLLISION_H

#include "psx.h"
#include "xport.h"
#include "fixed_math.h"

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

typedef struct OBJECT OBJECT;
#include "xport.h"

typedef struct RIGID_OBJECT RIGID_OBJECT;

typedef struct VEHICLE VEHICLE;

typedef struct COLLISION_RESULT
{
    VECTOR3 point;
    SVECTOR world_n;
    SVECTOR local_n;
    sint32 depth;
} COLLISION_RESULT;

typedef struct COLLISION_CONTACT
{
    OBJECT *object;
    const COLLISION_SHAPE *shape0;
    const COLLISION_SHAPE *shape1;
    OBJECT *object0;
    OBJECT *object1;
    COLLISION_RESULT result;
} COLLISION_CONTACT;

extern COLLISION_CONTACT col_contact;

COLLISION_CONTACT *col_resolve_contact(const OBJECT *object, COLLISION_CONTACT *contact);
COLLISION_CONTACT *col_reverse_contact(OBJECT *object, const COLLISION_CONTACT *contact, COLLISION_CONTACT *dst);
uint32 col_apply_impulse(RIGID_OBJECT *object, const sint32 *impulse, const sint32 *point);
uint32 col_apply_contact_impulse(RIGID_OBJECT *object, const COLLISION_RESULT *contact);
uint32 object_apply_col_damage(OBJECT *object, const OBJECT *other);
uint32 object_apply_contact_damage(OBJECT *object, const COLLISION_CONTACT *contact);
uint32 vehicle_handle_col(VEHICLE *object, COLLISION_CONTACT *contact);
uint32 vehicle_apply_damage(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode);
uint32 vehicle_damage_from(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode, const OBJECT *source);
uint32 vehicle_hit_from(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode, const OBJECT *source);
uint32 vehicle_apply_damage_if_vulnerable(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode);

typedef struct TERRAIN_SURFACE TERRAIN_SURFACE;

void col_rotate_height_vector(const MATRIX *matrix, sint32 *vector, uint32 transpose);

uint32 object_col_height(const OBJECT *object, uint32 height, const sint32 *point, sint16 *n);
sint32 object_ground_height(const OBJECT *object, const sint32 *point, sint16 *n, const TERRAIN_SURFACE **surface_out);

void col_update(void);

#if USE_NET
sint32 object_intersects_world(OBJECT *object);
#endif

#endif
