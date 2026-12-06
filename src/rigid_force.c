#include <stdlib.h>

#include "object_lifecycle.h"
#include "game.h"

static uint32 rotate_short_loaded(const MATRIX *matrix, sint16 *output)
{
    uint32 result = matrix_load_transpose(matrix);
    uint32 x;
    uint32 y;
    uint32 z;
    xport_gte_execute(0x00486012);
    x = xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    z = xport_gte_read_data(11);
    output[0] = x;
    output[1] = y;
    output[2] = z;
    return result;
}

uint32 matrix_inverse_rotate_short(const MATRIX *matrix, sint16 *vector)
{
    uint32 xy = (uint16)vector[0] | ((uint32)(uint16)vector[1] << 16);
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, (uint16)vector[2]);
    return rotate_short_loaded(matrix, vector);
}

uint32 object_apply_force(RIGID_OBJECT *object, const sint32 *velocity, const sint32 *point)
{
    FUNCTION_MARKER(0x800176F8, "SLUS_005.10");
    uint32 x = object->velocity.v[0];
    uint32 vx = velocity[0];
    uint32 y;
    uint32 vy;
    uint32 z;
    uint32 vz;
    uint32 px;
    uint32 py;
    uint32 pz;
    uint32 ox;
    uint32 oy;
    uint32 oz;
    VECTOR3_SHORT torque;
    sint32 product;
    uint32 result;
    object->velocity.v[0] = x + vx;
    y = object->velocity.v[1];
    vy = velocity[1];
    z = object->velocity.v[2];
    object->velocity.v[1] = y + vy;
    vz = velocity[2];
    object->velocity.v[2] = z + vz;
    px = point[0];
    ox = object->object.pos.x;
    py = point[1];
    oy = object->object.pos.y;
    pz = point[2];
    oz = object->object.pos.z;
    xport_gte_write_control(0, (sint32)(px - ox) >> 3);
    xport_gte_write_control(2, (sint32)(py - oy) >> 3);
    xport_gte_write_control(4, (sint32)(pz - oz) >> 3);
    vx = velocity[0];
    vy = velocity[1];
    vz = velocity[2];
    xport_gte_write_data(9, (sint32)vx >> 3);
    xport_gte_write_data(10, (sint32)vy >> 3);
    xport_gte_write_data(11, (sint32)vz >> 3);
    xport_gte_execute(0x0178000C);
    torque.v[0] = xport_gte_read_data(25);
    torque.v[1] = xport_gte_read_data(26);
    torque.v[2] = xport_gte_read_data(27);
    matrix_inverse_rotate_short(&object->object.transform.sdk, torque.v);
    product = torque.v[0] * object->inverse_inertia.x;
    result = object->angular_velocity.v[0];
    object->angular_velocity.v[0] = result + product / 128;
    product = torque.v[1] * object->inverse_inertia.y;
    result = object->angular_velocity.v[1];
    object->angular_velocity.v[1] = result + product / 128;
    product = torque.v[2] * object->inverse_inertia.z;
    result = object->angular_velocity.v[2];
    result += product / 128;
    object->angular_velocity.v[2] = result;
    return result;
}
