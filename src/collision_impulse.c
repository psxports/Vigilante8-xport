#include "game.h"

uint32 col_apply_contact_impulse(RIGID_OBJECT *object, const COLLISION_RESULT *contact)
{
    uint32 impact;
    uint32 depth;
    sint32 doubled;
    uint32 i;
    VECTOR3_SHORT n;
    VECTOR3 impulse;
    sint64 scale;
    FUNCTION_MARKER(0x80017BA8, "SLUS_005.10");
    impact = vector_dot_n(object->velocity.v, &contact->world_n) >> 15;
    if ((sint32)impact >= 0)
        return impact;
    n.v[0] = contact->world_n.vx;
    n.v[1] = contact->world_n.vy;
    n.v[2] = contact->world_n.vz;
    matrix_inverse_rotate_short(&object->object.transform.sdk, n.v);
    depth = contact->depth;
    doubled = impact << 1;
    scale = (sint64)(sint32)(-depth) - doubled;
    for (i = 0; i < 3; ++i)
        impulse.v[i] = (n.v[i] * scale) >> 12;
    return col_apply_impulse(object, impulse.v, contact->point.v);
}
