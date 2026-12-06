#ifndef COLLISION_CONTACT_H
#define COLLISION_CONTACT_H

#include "psx.h"
#include "object.h"
#include "collision_format.h"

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
uint32 object_apply_force(RIGID_OBJECT *object, const sint32 *velocity, const sint32 *point);
uint32 col_apply_impulse(RIGID_OBJECT *object, const sint32 *impulse, const sint32 *point);
uint32 col_apply_contact_impulse(RIGID_OBJECT *object, const COLLISION_RESULT *contact);
uint32 object_apply_col_damage(OBJECT *object, const OBJECT *other);
uint32 object_apply_contact_damage(OBJECT *object, const COLLISION_CONTACT *contact);
uint32 vehicle_handle_col(VEHICLE *object, COLLISION_CONTACT *contact);
uint32 vehicle_apply_damage(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode);
uint32 vehicle_apply_damage_if_vulnerable(VEHICLE *object, sint32 damage, const sint32 *point, uint32 mode);

#endif
