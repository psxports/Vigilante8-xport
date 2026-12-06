#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "asset_stream.h"
#include "vehicle.h"
#include "object_lifecycle.h"
#include "game.h"
#include "xport_trace.h"

const OBJECT_TYPE vehicle_wheel_type = {sizeof(VEHICLE_WHEEL), NULL};

static uint32 rigid_integrate(RIGID_OBJECT *object, const sint32 *force, const sint32 *torque);

static sint32 physics_add(sint32 left, sint32 right)
{
    return (left + (uint32)right);
}

static sint32 physics_sub(sint32 left, sint32 right)
{
    return (left - (uint32)right);
}

static sint32 physics_mul(sint32 left, sint32 right)
{
    return (left * (uint32)right);
}

static sint32 physics_neg(sint32 val)
{
    return (0u - val);
}

static sint32 physics_div(sint32 numerator, sint32 denominator)
{
    if (denominator == 0)
        return numerator < 0 ? 1 : -1;
    if ((uint32)numerator == 0x80000000u && denominator == -1)
        return numerator;
    return numerator / denominator;
}

static sint32 physics_clip(sint32 val, sint32 low, sint32 high)
{
    if (val < low)
        return low;
    return val > high ? high : val;
}

typedef struct VEHICLE_WHEEL_CONTACT
{
    VECTOR3 pos;
    SVECTOR n;
    const TERRAIN_SURFACE *surface;
} VEHICLE_WHEEL_CONTACT;

typedef struct VEHICLE_PHYSICS_WORKSPACE
{
    VECTOR3 force;
    VECTOR3 torque;
    VECTOR3 local_vel;
    VECTOR3 wheel_vel;
    VEHICLE_WHEEL_CONTACT wheel[4];
    VECTOR3 wheel_offset;
    VECTOR3 correction;
    VECTOR3 lever;
    VECTOR3 local_contact;
    VECTOR3 corner_contact;
    VECTOR3 t_n;
    sint32 steering_s;
    uint32 n_y_lo;
    uint32 n_y_hi;
} VEHICLE_PHYSICS_WORKSPACE;

static uint32 vehicle_step_physics(VEHICLE *object)
{
    uint32 contact_z;
    uint32 corner_y;
    uint32 corner_z;
    uint32 correction_y_bits;
    uint32 correction_z_bits;
    uint32 force_x_work;
    uint32 force_y_work;
    uint32 force_z_work;
    uint32 gravity_word;
    uint32 input_vz_bits;
    uint32 lever_y_bits;
    uint32 lever_z_bits;
    uint32 local_vx_bits;
    uint32 local_vy_bits;
    uint32 local_vz_bits;
    uint32 matrix_tx;
    uint32 matrix_ty;
    uint32 matrix_tz;
    uint32 normal_y_hi_word;
    uint32 normal_y_hi_work;
    uint32 normal_y_lo_word;
    uint32 object_x;
    uint32 object_y;
    uint32 object_z;
    uint32 torque_x_work;
    uint32 torque_y_work;
    uint32 torque_z_work;
    uint32 wheel_radius;
    sint32 wheel_vx_bits;
    sint32 wheel_vz_dot;
    uint32 wheel_vz_proj;
    uint32 wheel_x;
    uint32 wheel_y;
    uint32 wheel_z;
    uint32 corner_x, contact_x, force_y_saved;
    VEHICLE_PHYSICS_WORKSPACE physics;
    sint32 correction_x;
    sint32 correction_z;
    uint32 pos_x;
    uint32 pos_y;
    uint32 pos_z;
    sint32 n_x, n_y, n_z, n_x_velocity_sign;
    sint32 *velocity_pointer;
    uint32 n_y_velocity_sign;
    uint32 x_high, z_high, x_cross, y_cross, y_velocity;
    uint64 x_product, y_product, z_product;
    uint32 gte_x;
    uint32 gte_y;
    uint32 gte_z;
    sint32 force_y;
    sint32 contact_y;
    sint32 correction_y;
    MATRIX *matrix = &object->rigid.object.transform.sdk;
    const VEHICLE_CONTROLS *properties = &object->controls;
    VEHICLE_WHEEL *wheel, *other_wheel;
    uint32 trig_phase, flags;
    OBJECT *node;
    const OBJECT_HANDLER *callback;
    const TERRAIN_SURFACE *surface;
    const COLLISION_BOUNDS *bounds;
    uint32 i;
    uint16 heading, countdown;
    sint32 c, s, radius, height, limit, ground;
    sint32 n_speed, lateral_speed, longitudinal_speed;
    sint32 load, friction_limit, friction, lateral, stiffness;
    sint32 val, delta, damping, result;
    VECTOR3 camera_target;
    VECTOR3 camera_pos;
    sint32 camera_step;
    uint64 dot;

    FUNCTION_MARKER(0x8002F9BCu, "SLUS_005.10");
    object->rigid.object.flags = object->rigid.object.flags & 0xFF8FFFFFu;
    for (i = 0u; i < 3u; ++i)
        physics.torque.v[i] = 0u;
    for (i = 0u; i < 3u; ++i)
        physics.force.v[i] = 0u;
    wheel = (VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_0];
    other_wheel = (VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_1];
    heading = object->controls.steering;
    other_wheel->object.rotation.y = heading;
    wheel->object.rotation.y = heading;
    val = vector_len(&object->rigid.velocity);
    limit = (sint16)(uint16)object->rigid.object.transform.m[1][1];
    object->speed = (val / 128);
    if (limit > 0)
    {
        matrix_inverse_rotate_long(matrix, object->rigid.velocity.v, physics.local_vel.v);
        for (i = 0u; i < 4u; ++i)
        {
            wheel = (VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_0 + i];
            physics.wheel_offset.x = (uint32)((sint32)(uint32)wheel->object.pos.x);
            wheel_y = wheel->object.pos.y;
            wheel_radius = wheel->radius;
            physics.wheel_offset.y = wheel_y + wheel_radius;
            physics.wheel_offset.z = (uint32)((sint32)(uint32)wheel->object.pos.z);
            matrix_transform_long(matrix, physics.wheel_offset.v, physics.wheel[i].pos.v);
            ground = object_ground_height(&object->rigid.object, physics.wheel[i].pos.v, (sint16 *)&physics.wheel[i].n, &physics.wheel[i].surface);
            physics.wheel[i].pos.y = ground;
        }
        for (i = 0u; i < 4u; ++i)
        {
            wheel = (VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_0 + i];
            trig_phase = (uint16)wheel->object.rotation.y & 0xFFFu;
            c = (sint16)(uint16)rsin(trig_phase);
            s = (sint16)(uint16)rcos(trig_phase);
            wheel_x = wheel->object.pos.x;
            physics.steering_s = s;
            physics.lever.x = wheel_x;
            wheel_y = wheel->object.pos.y;
            wheel_radius = wheel->radius;
            physics.lever.y = wheel_y + wheel_radius;
            physics.lever.z = (uint32)((sint32)(uint32)wheel->object.pos.z);
            radius = (object->rigid.angular_velocity.v[1]);
            val = physics_mul(radius, ((uint32)wheel->object.pos.z));
            local_vx_bits = physics.local_vel.x;
            local_vy_bits = physics.local_vel.y;
            physics.wheel_vel.x = local_vx_bits + (val / 4096);
            physics.wheel_vel.y = local_vy_bits;
            radius = (object->rigid.angular_velocity.v[1]);
            val = physics_mul(radius, ((uint32)wheel->object.pos.x));
            local_vz_bits = physics.local_vel.z;
            physics.wheel_vel.z = local_vz_bits - (val / 4096);
            surface = physics.wheel[i].surface;
            matrix_inverse_transform_long(matrix, physics.wheel[i].pos.v, physics.local_contact.v);
            height = physics.local_contact.y;
            val = wheel->radius;
            height = physics_sub(height, val);
            physics.local_contact.y = height;
            limit = wheel->rest_y;
            if (height >= limit)
                wheel->object.pos.y = limit;
            else
            {
                flags = object->rigid.object.flags;
                object->rigid.object.flags = flags | (surface == NULL ? 0x100000u : 0x300000u);
                n_x = physics.wheel[i].n.vx;
                val = object->rigid.velocity.v[0];
                velocity_pointer = object->rigid.velocity.v;
                n_x_velocity_sign = val >> 31;
                x_product = (uint64)(uint32)n_x * (uint32)val;
                n_y = physics.wheel[i].n.vy;
                y_velocity = velocity_pointer[1];
                y_product = (uint64)(uint32)n_y * y_velocity;
                n_z = physics.wheel[i].n.vz;
                physics.n_y_lo = (uint32)y_product;
                physics.n_y_hi = (uint32)(y_product >> 32);
                input_vz_bits = velocity_pointer[2];
                z_product = (uint64)(uint32)n_z * input_vz_bits;
                x_cross = physics_mul(n_x, n_x_velocity_sign);
                x_high = (uint32)(x_product >> 32) + x_cross + physics_mul(val, n_x >> 31);
                n_y_velocity_sign = physics_mul(n_y, (sint32)y_velocity >> 31);
                y_cross = physics_mul(y_velocity, n_y >> 31);
                z_high = (uint32)(z_product >> 32) + physics_mul(n_z, (sint32)input_vz_bits >> 31) + physics_mul(input_vz_bits, n_z >> 31);
                normal_y_hi_work = physics.n_y_hi + n_y_velocity_sign;
                physics.n_y_hi = normal_y_hi_work;
                normal_y_hi_work += y_cross;
                physics.n_y_hi = normal_y_hi_work;
                normal_y_lo_word = physics.n_y_lo;
                normal_y_hi_word = physics.n_y_hi;
                dot = ((uint64)x_high << 32) | (uint32)x_product;
                dot += ((uint64)normal_y_hi_word << 32) | normal_y_lo_word;
                dot += ((uint64)z_high << 32) | (uint32)z_product;
                n_speed = (sint32)((sint64)dot >> 15);
                matrix_inverse_rotate_n(matrix, &physics.wheel[i].n, physics.t_n.v);
                val = physics_mul(physics_neg(physics.t_n.x), n_speed);
                wheel_x = wheel->object.pos.x;
                contact_x = physics.local_contact.x;
                delta = (wheel_x - contact_x);
                if (delta >= 0)
                    delta = 0;
                physics.correction.x = (physics_sub(val / 4096, delta));
                val = physics_mul(physics_neg(physics.t_n.z), n_speed);
                wheel_z = wheel->object.pos.z;
                contact_z = physics.local_contact.z;
                delta = (wheel_z - contact_z);
                if (delta >= 0)
                    delta = 0;
                physics.correction.z = (physics_sub(val / 4096, delta));
                height = wheel->compression_limit;
                contact_y = physics.local_contact.y;
                if (height < contact_y)
                    height = contact_y;
                val = wheel->rest_y;
                stiffness = wheel->spring;
                val = physics_mul(physics_sub(val, height), stiffness);
                val = ((uint32)val << 7);
                correction_y = physics_div(val, physics.t_n.y);
                physics.correction.y = correction_y;
                height = wheel->compression_limit;
                if (height < contact_y)
                {
                    val = wheel->object.pos.y;
                    stiffness = wheel->damper;
                    val = physics_mul(physics_sub(contact_y, val), stiffness);
                    correction_y = physics_add(correction_y, val / 32);
                    physics.correction.y = correction_y;
                }
                else
                {
                    val = wheel->object.pos.y;
                    delta = physics_sub(contact_y, val);
                    if (val < contact_y)
                    {
                        val = wheel->object.pos.y;
                        stiffness = wheel->damper;
                        val = physics_mul(physics_sub(contact_y, val), stiffness);
                        correction_y = physics_add(correction_y, val / 32);
                        physics.correction.y = correction_y;
                    }
                    else
                    {
                        correction_y = physics_add(correction_y, ((uint32)delta << 4));
                        physics.correction.y = correction_y;
                        object->rigid.object.flags = object->rigid.object.flags | 0x400000u;
                    }
                }
                contact_y = physics.local_contact.y;
                wheel->object.pos.y = contact_y;
                stiffness = surface == NULL ? 0 : (sint16)surface->properties[0];
                if (stiffness != 0)
                {
                    val = physics_mul(physics_neg(physics.correction.y), physics_sub(256, stiffness));
                    load = val >> 7;
                }
                else
                    load = ((uint32)physics_neg(physics.correction.y) << 1);
                if ((wheel->object.flags & 0x20000u) != 0u)
                {
                    wheel_vx_bits = physics.wheel_vel.x;
                    s = physics.steering_s;
                    dot = ((sint64)wheel_vx_bits * s);
                    wheel_vz_dot = physics.wheel_vel.z;
                    dot -= (uint64)((sint64)wheel_vz_dot * c);
                    local_vx_bits = physics.local_vel.x;
                    lateral_speed = (sint32)((sint64)dot >> 17);
                    dot = ((sint64)(sint32)local_vx_bits * c);
                    local_vz_bits = physics.local_vel.z;
                    z_product = ((sint64)(sint32)local_vz_bits * s);
                    dot += z_product;
                    longitudinal_speed = (sint32)((sint64)dot >> 14);
                }
                else
                {
                    lateral_speed = physics.wheel_vel.x >> 5;
                    longitudinal_speed = physics.local_vel.z >> 2;
                }
                val = (sint16)(uint16)properties->throttle;
                friction_limit = val < 0 ? physics_neg(val) : val;
                friction_limit = ((uint32)friction_limit << 6);
                if (friction_limit > load)
                    friction_limit = load;
                friction = friction_limit;
                if (val >= 0)
                {
                    if ((wheel->object.flags & 0x10000u) == 0u)
                        friction = 0;
                    else
                    {
                        if (properties->gear <= 0)
                            friction = physics_neg(friction);
                        else
                        {
                            val = physics_neg(longitudinal_speed) >> 2;
                            if (friction_limit < val)
                                friction = val;
                        }
                    }
                }
                else if (longitudinal_speed <= 0)
                {
                    friction = physics_neg(longitudinal_speed);
                    if (friction_limit < friction)
                        friction = friction_limit;
                }
                else
                {
                    friction = physics_neg(longitudinal_speed);
                    val = physics_neg(friction_limit);
                    if (friction < val)
                        friction = val;
                }
                stiffness = surface == NULL ? 0 : (sint16)surface->properties[1];
                if (stiffness != 0)
                {
                    val = longitudinal_speed >> 8;
                    delta = val < 0 ? physics_neg(val) : val;
                    val = physics_mul(physics_mul(val, delta), stiffness);
                    delta = val >> 12;
                    friction = physics_sub(friction, delta);
                }
                lateral = physics_neg(lateral_speed);
                if (lateral_speed <= 0)
                {
                    if (load < lateral)
                        lateral = load;
                }
                else if (lateral < physics_neg(load))
                    lateral = physics_neg(load);
                s = physics.steering_s;
                val = physics_add(physics_mul(c, friction), physics_mul(s, lateral));
                correction_x = physics.correction.x;
                pos_x = physics.lever.x >> 3;
                pos_y = physics.lever.y >> 3;
                pos_z = physics.lever.z >> 3;
                correction_z = physics.correction.z;
                correction_x = physics_add(correction_x, val >> 12);
                physics.correction.x = correction_x;
                val = physics_sub(physics_mul(s, friction), physics_mul(c, lateral));
                correction_z = physics_add(correction_z, val >> 12);
                physics.correction.z = correction_z;
                xport_gte_write_control(0u, pos_x);
                xport_gte_write_control(2u, pos_y);
                xport_gte_write_control(4u, pos_z);
                gte_x = physics_clip(correction_x >> 3, -32768, 32767);
                val = physics.correction.y;
                gte_y = physics_clip(val >> 3, -32768, 32767);
                gte_z = physics_clip(correction_z >> 3, -32768, 32767);
                xport_gte_write_data(9u, gte_x);
                xport_gte_write_data(10u, gte_y);
                xport_gte_write_data(11u, gte_z);
                xport_gte_execute(0x0178000Cu);
                force_x_work = physics.force.x;
                physics.force.x = force_x_work + correction_x;
                force_y_work = physics.force.y;
                correction_y_bits = physics.correction.y;
                force_z_work = physics.force.z;
                physics.force.y = force_y_work + correction_y_bits;
                correction_z_bits = physics.correction.z;
                physics.force.z = force_z_work + correction_z_bits;
                val = xport_gte_read_data(25u);
                torque_x_work = physics.torque.x;
                physics.torque.x = torque_x_work + val;
                val = xport_gte_read_data(26u);
                torque_y_work = physics.torque.y;
                physics.torque.y = torque_y_work + val;
                val = xport_gte_read_data(27u);
                torque_z_work = physics.torque.z;
                physics.torque.z = torque_z_work + val;
                if (surface != NULL)
                {
                    val = (sint16)surface->properties[3];
                    if (val != 0 && val != 7)
                    {
                        callback = level_objects.handler;
                        (void)level_point_callback(callback, &wheel->object, physics.wheel[i].pos.v);
                    }
                }
            }
            wheel_vx_bits = physics.wheel_vel.x;
            s = physics.steering_s;
            wheel_vz_proj = physics.wheel_vel.z;
            val = physics_add(physics_mul(c, wheel_vx_bits), physics_mul(s, wheel_vz_proj));
            val /= 4096;
            delta = physics_mul(val, ((uint32)wheel->spin_scale));
            wheel->spin_velocity = val;
            heading = wheel->object.rotation.x;
            wheel->object.rotation.x = (uint16)(heading - (delta / 0x80000));
        }
        for (i = 0u; i < 4u; ++i)
        {
            wheel = (VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_0 + i];
            object_update_matrix(&wheel->object);
        }
        matrix_rotate_long(matrix, physics.force.v, physics.force.v);
    }
    else
    {
        bounds = &((const COLLISION_BOX *)object->rigid.object.shape.recs)->bounds;
        for (i = 0u; i < 8u; ++i)
        {
            physics.corner_contact.x = (uint32)((sint32)(uint32)((i & 1u) != 0u ? bounds->lower.x : bounds->upper.x));
            physics.corner_contact.y = (uint32)((sint32)(uint32)((i & 2u) != 0u ? bounds->lower.y : bounds->upper.y));
            physics.corner_contact.z = (uint32)((sint32)(uint32)((i & 4u) != 0u ? bounds->lower.z : bounds->upper.z));
            matrix_transform_long(matrix, physics.corner_contact.v, physics.corner_contact.v);
            ground = object_ground_height(&object->rigid.object, physics.corner_contact.v, NULL, &surface);
            height = physics.corner_contact.y;
            delta = physics_sub(height, ground);
            if (delta > 0)
            {
                val = physics_neg(((uint32)object->rigid.velocity.v[0]));
                physics.lever.x = (physics_clip(val / 4, -2880, 2880));
                val = physics_neg(((uint32)object->rigid.velocity.v[2]));
                correction_z = physics_clip(val / 4, -2880, 2880);
                physics.lever.z = correction_z;
                correction_y = physics_neg(delta);
                physics.lever.y = correction_y;
                val = object->rigid.velocity.v[1];
                if (val > 0)
                {
                    correction_y = physics_sub(correction_y, val >> 2);
                    physics.lever.y = correction_y;
                }
                corner_x = physics.corner_contact.x;
                object_x = object->rigid.object.pos.x;
                pos_x = (sint32)(corner_x - object_x) >> 3;
                corner_y = physics.corner_contact.y;
                object_y = object->rigid.object.pos.y;
                pos_y = (sint32)(corner_y - object_y) >> 3;
                corner_z = physics.corner_contact.z;
                object_z = object->rigid.object.pos.z;
                pos_z = (sint32)(corner_z - object_z) >> 3;
                xport_gte_write_control(0u, pos_x);
                xport_gte_write_control(2u, pos_y);
                xport_gte_write_control(4u, pos_z);
                correction_x = physics.lever.x;
                val = physics.lever.y;
                xport_gte_write_data(9u, (correction_x >> 3));
                xport_gte_write_data(10u, (val >> 3));
                xport_gte_write_data(11u, (correction_z >> 3));
                xport_gte_execute(0x0178000Cu);
                force_x_work = physics.force.x;
                force_y_saved = physics.force.y;
                physics.force.x = force_x_work + correction_x;
                force_y_work = force_y_saved;
                lever_y_bits = physics.lever.y;
                force_z_work = physics.force.z;
                physics.force.y = force_y_work + lever_y_bits;
                lever_z_bits = physics.lever.z;
                physics.force.z = force_z_work + lever_z_bits;
                val = xport_gte_read_data(25u);
                torque_x_work = physics.torque.x;
                physics.torque.x = torque_x_work + val;
                val = xport_gte_read_data(26u);
                torque_y_work = physics.torque.y;
                physics.torque.y = torque_y_work + val;
                val = xport_gte_read_data(27u);
                torque_z_work = physics.torque.z;
                physics.torque.z = torque_z_work + val;
                if (surface != NULL)
                {
                    val = (sint16)surface->properties[3];
                    if (val != 0 && val != 7)
                    {
                        callback = level_objects.handler;
                        (void)level_point_callback(callback, &object->rigid.object, physics.corner_contact.v);
                    }
                }
                if ((sint32)(uint32)object->rigid.velocity.v[1] >= 19457)
                    object->rigid.object.flags = object->rigid.object.flags | 0x400000u;
            }
        }
        matrix_inverse_rotate_long(matrix, physics.torque.v, physics.torque.v);
        for (i = 0u; i < 4u; ++i)
        {
            wheel = (VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_0 + i];
            val = (wheel->spin_velocity);
            height = (wheel->rest_y);
            wheel->object.pos.y = height;
            val = physics_sub(val, val / 64);
            wheel->spin_velocity = val;
            delta = physics_mul(val / 4096, ((uint32)wheel->spin_scale));
            heading = wheel->object.rotation.x;
            wheel->object.rotation.x = (uint16)(heading - (delta / 0x80000));
            object_update_matrix(&wheel->object);
        }
    }
    force_y_work = physics.force.y;
    gravity_word = match_state.gravity;
    force_y = (force_y_work + gravity_word);
    physics.force.y = force_y;
    val = (object->speed);
    delta = (object->air_drag);
    damping = physics_mul(val, delta);
    for (i = 0u; i < 3u; ++i)
    {
        val = (object->rigid.velocity.v[i]);
        dot = ((sint64)val * damping);
        if (i == 1u)
            val = force_y;
        else
            val = physics.force.v[i];
        delta = ((uint32)(dot >> 32));
        physics.force.v[i] = physics_sub(val, delta);
    }
    rigid_integrate(&object->rigid, physics.force.v, physics.torque.v);
    val = object->rigid.angular_velocity.v[0];
    delta = object->rigid.angular_velocity.v[1];
    object->rigid.angular_velocity.v[0] = physics_sub(val, val / 32);
    val = object->rigid.angular_velocity.v[2];
    object->rigid.angular_velocity.v[1] = physics_sub(delta, delta / 32);
    object->rigid.angular_velocity.v[2] = physics_sub(val, val / 32);
    for (i = 0u; i < 3u; ++i)
    {
        node = object->nodes[VEHICLE_NODE_WEAPON_0 + i];
        if (node != 0u)
        {
            val = node->id;
            countdown = node->id;
            if (val != 0)
                node->id = (uint16)(countdown - 1u);
        }
    }
    for (i = 0u; i < 3u; ++i)
    {
        countdown = object->timer[i];
        if (countdown != 0u)
            object->timer[i] = (uint16)(countdown - 1u);
    }
    flags = object->rigid.object.flags;
    result = (flags & 0x800000u);
    if (result != 0)
    {
        return result;
    }
    if (object->timer[VEHICLE_TIMER_POSITION] != 0u)
    {
        camera_target.v[0] = (object->rigid.object.transform.t[0]);
        camera_pos.v[0] = (object->rigid.object.pos.x);
        camera_step = physics_sub(camera_target.v[0], camera_pos.v[0]) / 32;
        camera_target.v[1] = (object->rigid.object.transform.t[1]);
        camera_pos.v[1] = (object->rigid.object.pos.y);
        object->rigid.object.pos.x = physics_add(camera_pos.v[0], camera_step);
        camera_step = physics_sub(camera_target.v[1], camera_pos.v[1]) / 32;
        camera_target.v[2] = (object->rigid.object.transform.t[2]);
        camera_pos.v[2] = (object->rigid.object.pos.z);
        object->rigid.object.pos.y = physics_add(camera_pos.v[1], camera_step);
        camera_step = physics_sub(camera_target.v[2], camera_pos.v[2]) / 32;
        result = physics_add(camera_pos.v[2], camera_step);
        object->rigid.object.pos.z = result;
    }
    else if ((sint16)(uint16)object->rigid.object.id < 0 || (flags & 0x40000u) != 0u)
    {
        camera_target.v[0] = (object->rigid.object.transform.t[0]);
        camera_pos.v[0] = (object->rigid.object.pos.x);
        stiffness = 256 - properties->drag;
        delta = physics_mul(physics_sub(camera_target.v[0], camera_pos.v[0]), stiffness);
        camera_step = delta / 256;
        camera_target.v[1] = (object->rigid.object.transform.t[1]);
        camera_pos.v[1] = (object->rigid.object.pos.y);
        delta = physics_mul(physics_sub(camera_target.v[1], camera_pos.v[1]), stiffness);
        object->rigid.object.pos.x = physics_add(camera_pos.v[0], camera_step);
        camera_step = delta / 256;
        camera_target.v[2] = (object->rigid.object.transform.t[2]);
        camera_pos.v[2] = (object->rigid.object.pos.z);
        delta = physics_mul(physics_sub(camera_target.v[2], camera_pos.v[2]), stiffness);
        object->rigid.object.pos.y = physics_add(camera_pos.v[1], camera_step);
        result = physics_add(camera_pos.v[2], delta / 256);
        object->rigid.object.pos.z = result;
    }
    else
    {
        matrix_tx = object->rigid.object.transform.t[0];
        matrix_ty = object->rigid.object.transform.t[1];
        matrix_tz = object->rigid.object.transform.t[2];
        object->rigid.object.pos.x = matrix_tx;
        object->rigid.object.pos.y = matrix_ty;
        object->rigid.object.pos.z = matrix_tz;
    }
    return result;
}

uint32 vehicle_update_physics(VEHICLE *object)
{
    FUNCTION_MARKER(0x8002F998u, "SLUS_005.10");
    return vehicle_step_physics(object);
}

static sint32 corner_drag(uint32 velocity)
{
    sint32 drag = (sint32)(-velocity) / 4;
    if (drag > 2880)
        drag = 2880;
    if (drag < -2880)
        drag = -2880;
    return drag;
}

uint32 object_step_corner_physics(RIGID_OBJECT *object, const COLLISION_BOUNDS *bounds)
{
    VECTOR3 point, force = {.u = {0, 11520, 0}}, torque = {.u = {0}};
    uint32 corner;
    uint32 i;
    uint32 height;
    uint32 world_y;
    uint32 fy;
    uint32 x;
    uint32 y;
    uint32 z;
    sint32 product_y;
    sint32 product_z;
    uint32 result;
    sint32 penetration, fx, fz, velocity_y;
    sint16 n[4];
    FUNCTION_MARKER(0x8001787C, "SLUS_005.10");
    for (corner = 0; corner < 8; ++corner)
    {
        point.u[0] = ((corner & 1) != 0 ? bounds->lower.x : bounds->upper.x);
        point.u[1] = ((corner & 2) != 0 ? bounds->lower.y : bounds->upper.y);
        point.u[2] = ((corner & 4) != 0 ? bounds->lower.z : bounds->upper.z);
        matrix_transform_long(&object->object.transform.sdk, point.v, point.v);
        height = object_ground_height(&object->object, point.v, n, NULL);
        world_y = point.u[1];
        penetration = world_y - height;
        if (penetration <= 0)
            continue;
        fx = corner_drag(object->velocity.v[0]);
        fz = corner_drag(object->velocity.v[2]);
        fy = 0u - penetration;
        velocity_y = object->velocity.v[1];
        if (velocity_y > 0)
            fy -= velocity_y >> 3;
        x = object->object.transform.t[0];
        y = object->object.transform.t[1];
        z = object->object.transform.t[2];
        xport_gte_write_control(0, (sint32)(point.u[0] - x) >> 4);
        xport_gte_write_control(2, (sint32)(world_y - y) >> 4);
        xport_gte_write_control(4, (sint32)(point.u[2] - z) >> 4);
        xport_gte_write_data(9, fx >> 3);
        xport_gte_write_data(10, (sint32)fy >> 3);
        xport_gte_write_data(11, fz >> 3);
        xport_gte_execute(0x178000C);
        force.u[0] += fx;
        force.u[1] += fy;
        force.u[2] += fz;
        for (i = 0; i < 3; ++i)
            torque.u[i] += xport_gte_read_data(25 + i) << 1;
    }
    matrix_inverse_rotate_long(&object->object.transform.sdk, torque.v, torque.v);
    rigid_integrate(object, force.v, torque.v);
    result = (sint32)(object->angular_velocity.v[0] * 3968u) >> 12;
    object->angular_velocity.v[0] = result;
    product_y = object->angular_velocity.v[1] * 3968u;
    product_z = object->angular_velocity.v[2] * 3968u;
    object->angular_velocity.v[1] = product_y >> 12;
    result = product_z >> 12;
    object->angular_velocity.v[2] = result;
    return result;
}

static void vehicle_release_payload(OBJECT *base)
{
    VEHICLE *vehicle = (VEHICLE *)base;
    navigation_release_path(&vehicle->navigation);
}

const OBJECT_TYPE vehicle_type = {sizeof(VEHICLE), vehicle_release_payload};

uint32 rigid_advance(RIGID_OBJECT *object)
{
    MATRIX *matrix;
    uint32 translation;
    sint32 angle_x, angle_y, angle_z, velocity_x, velocity_y, velocity_z;
    FUNCTION_MARKER(0x80017324, "SLUS_005.10");
    matrix = &object->object.transform.sdk;
    angle_x = object->angular_velocity.v[0];
    angle_y = object->angular_velocity.v[1];
    angle_z = object->angular_velocity.v[2];
    matrix_rotate_axes(matrix, angle_x / 128, angle_y / 128, angle_z / 128);
    velocity_x = object->velocity.v[0];
    translation = object->object.transform.t[0];
    velocity_y = object->velocity.v[1];
    object->object.transform.t[0] = translation + velocity_x / 128;
    translation = object->object.transform.t[1];
    velocity_z = object->velocity.v[2];
    object->object.transform.t[1] = translation + velocity_y / 128;
    translation = object->object.transform.t[2];
    object->object.transform.t[2] = translation + velocity_z / 128;
    return MatrixNormal(matrix, matrix);
}

uint32 saucer_step_physics(VEHICLE *object)
{
    uint32 matrix_tz;
    uint32 omega_x_bits;
    sint32 omega_y_product;
    uint32 omega_z_bits;
    sint32 omega_z_product;
    uint32 thrust_vz_bits;
    uint32 vx_bits;
    uint32 vy_bits;
    uint32 ground;
    sint32 speed;
    uint32 matrix_tx;
    uint32 matrix_ty;
    uint32 drag_vz_bits;
    uint32 mass;
    sint32 product;
    uint32 idx;
    uint32 count;
    OBJECT *weapon;
    uint32 result, target_x, target_y, target_z, cur_x, cur_y, cur_z;
    sint32 height_error;
    sint32 absolute_error;
    sint32 divisor;
    uint32 angle;
    sint32 side;
    sint32 tilt;
    sint32 slope;
    sint32 thrust;
    sint32 inc;
    FUNCTION_MARKER(0x80030C08, "SLUS_005.10");
    ground = object_ground_height(&object->rigid.object, object->rigid.object.transform.t, NULL, NULL);
    height_error = (sint32)(ground - object->rigid.object.transform.t[1]) / 256;
    speed = vector_len(&object->rigid.velocity);
    angle = object->controls.steering;
    side = object->rigid.object.transform.m[1][2];
    object->speed = speed / 128;
    object->rigid.angular_velocity.v[1] = angle << 6;
    omega_x_bits = object->rigid.angular_velocity.v[0];
    tilt = object->rigid.object.transform.m[1][0];
    object->rigid.angular_velocity.v[0] = omega_x_bits + (side > 0 ? 512 : -512);
    omega_z_bits = object->rigid.angular_velocity.v[2];
    slope = object->rigid.object.transform.m[0][2];
    object->rigid.angular_velocity.v[2] = omega_z_bits + (tilt >= 0 ? -512 : 512);
    thrust = object->controls.throttle;
    inc = slope * thrust / 16;
    vx_bits = object->rigid.velocity.v[0];
    vy_bits = object->rigid.velocity.v[1];
    absolute_error = height_error < 0 ? -height_error : height_error;
    mass = object->ground_offset;
    object->rigid.velocity.v[0] = vx_bits + inc;
    product = (uint32)height_error * absolute_error;
    divisor = product > 2048 ? product : 2048;
    inc = (sint32)(mass * 7168) / divisor;
    slope = object->rigid.object.transform.m[2][2];
    object->rigid.velocity.v[1] = vy_bits + 7168 - inc;
    thrust = object->controls.throttle;
    thrust_vz_bits = object->rigid.velocity.v[2];
    object->rigid.velocity.v[2] = thrust_vz_bits + slope * thrust / 16;
    rigid_advance(&object->rigid);
    product = object->rigid.angular_velocity.v[0] * 3968u;
    object->rigid.angular_velocity.v[0] = product >> 12;
    omega_y_product = object->rigid.angular_velocity.v[1] * 3968u;
    omega_z_product = object->rigid.angular_velocity.v[2] * 3968u;
    object->rigid.angular_velocity.v[1] = omega_y_product >> 12;
    object->rigid.angular_velocity.v[2] = omega_z_product >> 12;
    vx_bits = object->rigid.velocity.v[0];
    vy_bits = object->rigid.velocity.v[1];
    object->rigid.velocity.v[0] = vx_bits - (sint32)vx_bits / 64;
    drag_vz_bits = object->rigid.velocity.v[2];
    object->rigid.velocity.v[1] = vy_bits - (sint32)vy_bits / 64;
    object->rigid.velocity.v[2] = drag_vz_bits - (sint32)drag_vz_bits / 64;
    for (idx = 0; idx < 3; ++idx)
    {
        weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + idx];
        if (weapon != 0)
        {
            tilt = weapon->id;
            count = (uint16)weapon->id;
            if (tilt != 0)
                weapon->id = count - 1;
        }
    }
    for (idx = 0; idx < 3; ++idx)
    {
        count = object->timer[idx];
        if (count != 0)
            object->timer[idx] = count - 1;
    }
    result = object->rigid.object.flags & 0x800000;
    if (result != 0)
        return result;
    count = object->timer[VEHICLE_TIMER_POSITION];
    if (count == 0)
    {
        matrix_tx = object->rigid.object.transform.t[0];
        matrix_ty = object->rigid.object.transform.t[1];
        matrix_tz = object->rigid.object.transform.t[2];
        object->rigid.object.pos.x = matrix_tx;
        object->rigid.object.pos.y = matrix_ty;
        object->rigid.object.pos.z = matrix_tz;
        return 0;
    }
    target_x = object->rigid.object.transform.t[0];
    cur_x = object->rigid.object.pos.x;
    inc = (sint32)(target_x - cur_x) / 32;
    target_y = object->rigid.object.transform.t[1];
    cur_y = object->rigid.object.pos.y;
    object->rigid.object.pos.x = cur_x + inc;
    inc = (sint32)(target_y - cur_y) / 32;
    target_z = object->rigid.object.transform.t[2];
    cur_z = object->rigid.object.pos.z;
    object->rigid.object.pos.y = cur_y + inc;
    result = cur_z + (sint32)(target_z - cur_z) / 32;
    object->rigid.object.pos.z = result;
    return result;
}

static uint32 rigid_integrate(RIGID_OBJECT *object, const sint32 *force, const sint32 *torque)
{
    uint32 val;
    uint32 added;
    uint32 prev;
    sint32 product;
    uint32 scale;
    uint32 next_scale;
    sint32 z_rotation;
    sint32 x_velocity;
    sint32 y_velocity;
    sint32 z_velocity;
    sint32 angle_x, angle_y, angle_z;
    FUNCTION_MARKER(0x800173FC, "SLUS_005.10");
    val = object->velocity.v[0];
    added = force[0];
    object->velocity.v[0] = val + added;
    val = object->velocity.v[1];
    added = force[1];
    prev = object->velocity.v[2];
    object->velocity.v[1] = val + added;
    added = force[2];
    object->velocity.v[2] = prev + added;
    scale = object->inverse_inertia.x;
    added = torque[0];
    product = added * scale;
    val = object->angular_velocity.v[0];
    next_scale = object->inverse_inertia.y;
    object->angular_velocity.v[0] = val + product / 64;
    added = torque[1];
    product = added * next_scale;
    val = object->angular_velocity.v[1];
    next_scale = object->inverse_inertia.z;
    object->angular_velocity.v[1] = val + product / 64;
    added = torque[2];
    product = added * next_scale;
    val = object->angular_velocity.v[2];
    prev = object->angular_velocity.v[0];
    z_rotation = val + product / 64;
    object->angular_velocity.v[2] = z_rotation;
    angle_x = (sint32)prev / 128;
    angle_y = object->angular_velocity.v[1] / 128;
    angle_z = z_rotation / 128;
    matrix_rotate_axes(&object->object.transform.sdk, angle_x, angle_y, angle_z);
    x_velocity = object->velocity.v[0];
    val = object->object.transform.t[0];
    y_velocity = object->velocity.v[1];
    object->object.transform.t[0] = val + x_velocity / 128;
    val = object->object.transform.t[1];
    z_velocity = object->velocity.v[2];
    object->object.transform.t[1] = val + y_velocity / 128;
    val = object->object.transform.t[2];
    object->object.transform.t[2] = val + z_velocity / 128;
    return MatrixNormal(&object->object.transform.sdk, &object->object.transform.sdk);
}
