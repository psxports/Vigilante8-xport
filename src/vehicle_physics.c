#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "psx.h"
#include "xport.h"
#include "asset_stream.h"
#include "vehicle.h"
#include "object.h"
#include "xport_trace.h"

const OBJECT_TYPE vehicle_wheel_type = {sizeof(VEHICLE_WHEEL), NULL};

static uint32 rigid_integrate(RIGID_OBJECT *object, const sint32 *force, const sint32 *torque);

static sint32 physics_add(sint32 left, sint32 right)
{
    return left + (uint32)right;
}

static sint32 physics_sub(sint32 left, sint32 right)
{
    return left - (uint32)right;
}

static sint32 physics_mul(sint32 left, sint32 right)
{
    return left * (uint32)right;
}

static sint32 physics_neg(sint32 val)
{
    return 0u - val;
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
    uint32 input_vz_bits;
    uint32 normal_y_hi_work;
    sint32 wheel_vx_bits;
    sint32 wheel_vz_proj;
    VEHICLE_PHYSICS_WORKSPACE physics;
    sint32 correction_x;
    sint32 correction_z;
    uint32 pos_x;
    uint32 pos_y;
    uint32 pos_z;
    sint32 n_x, n_y, n_z;
    sint32 *vel_pointer;
    uint32 n_y_vel_sign;
    uint32 x_high, z_high, x_cross, y_cross, y_vel;
    uint64 x_product, y_product, z_product;
    uint32 gte_x;
    uint32 gte_y;
    uint32 gte_z;
    sint32 force_y;
    sint32 contact_y;
    sint32 correction_y;
    MATRIX *matrix = &object->rigid.object.matrix;
    const VEHICLE_CONTROLS *properties = &object->controls;
    VEHICLE_WHEEL *wheel, *other_wheel;
    sint32 trig_phase;
    OBJECT *node;
    const OBJECT_HANDLER *callback;
    const TERRAIN_SURFACE *surface;
    const COLLISION_BOUNDS *bounds;
    uint32 i;
    uint16 countdown;
    sint32 c, s, height, limit, ground;
    sint32 n_speed, lateral_speed, longitudinal_speed;
    sint32 load, friction_limit, friction, lateral, stiffness;
    sint32 val, delta, damping, result;
    VECTOR3 camera_target;
    VECTOR3 camera_pos;
    sint32 camera_step;
    uint64 dot;
    FUNCTION_MARKER(0x8002F9BC, "SLUS_005.10");
    object->rigid.object.flags &= 0xFF8FFFFF;
    physics.torque.x = 0;
    physics.torque.y = 0;
    physics.torque.z = 0;
    physics.force.x = 0;
    physics.force.y = 0;
    physics.force.z = 0;
    wheel = (VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_0];
    other_wheel = (VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_1];
    other_wheel->object.rot.y = object->controls.steering;
    wheel->object.rot.y = other_wheel->object.rot.y;
    val = vector_len(&object->rigid.vel);
    limit = (sint16)(uint16)object->rigid.object.matrix.m[1][1];
    object->speed = val / 128;
    if (limit > 0)
    {
        matrix_inverse_rotate_long(matrix, object->rigid.vel.v, physics.local_vel.v);
        for (i = 0; i < 4; ++i)
        {
            wheel = (VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_0 + i];
            physics.wheel_offset.x = wheel->object.pos.x;
            physics.wheel_offset.y = wheel->object.pos.y + wheel->radius;
            physics.wheel_offset.z = wheel->object.pos.z;
            matrix_transform_long(matrix, physics.wheel_offset.v, physics.wheel[i].pos.v);
            ground = object_ground_height(&object->rigid.object, physics.wheel[i].pos.v, (sint16 *)&physics.wheel[i].n, &physics.wheel[i].surface);
            physics.wheel[i].pos.y = ground;
        }
        for (i = 0; i < 4; ++i)
        {
            wheel = (VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_0 + i];
            trig_phase = (uint16)wheel->object.rot.y & 0xFFF;
            c = (sint16)(uint16)rsin(trig_phase);
            physics.lever.x = wheel->object.pos.x;
            physics.steering_s = ((sint16)(uint16)rcos(trig_phase));
            physics.lever.y = wheel->object.pos.y + wheel->radius;
            physics.lever.z = wheel->object.pos.z;
            val = physics_mul(object->rigid.angular_vel.y, wheel->object.pos.z);
            physics.wheel_vel.x = physics.local_vel.x + val / 4096;
            physics.wheel_vel.y = physics.local_vel.y;
            val = physics_mul(object->rigid.angular_vel.y, wheel->object.pos.x);
            physics.wheel_vel.z = physics.local_vel.z - val / 4096;
            surface = physics.wheel[i].surface;
            matrix_inverse_transform_long(matrix, physics.wheel[i].pos.v, physics.local_contact.v);
            height = physics.local_contact.y;
            height = physics_sub(height, wheel->radius);
            physics.local_contact.y = height;
            limit = wheel->rest_y;
            if (height >= limit)
                wheel->object.pos.y = limit;
            else
            {
                object->rigid.object.flags = object->rigid.object.flags | (surface == NULL ? 0x100000 : 0x300000);
                n_x = physics.wheel[i].n.vx;
                val = object->rigid.vel.x;
                vel_pointer = object->rigid.vel.v;
                x_product = (uint64)(uint32)n_x * (uint32)val;
                n_y = physics.wheel[i].n.vy;
                y_vel = vel_pointer[1];
                y_product = (uint64)(uint32)n_y * y_vel;
                n_z = physics.wheel[i].n.vz;
                physics.n_y_lo = (uint32)y_product;
                physics.n_y_hi = (uint32)(y_product >> 32);
                input_vz_bits = vel_pointer[2];
                z_product = (uint64)(uint32)n_z * input_vz_bits;
                x_cross = physics_mul(n_x, val >> 31);
                x_high = (uint32)(x_product >> 32) + x_cross + physics_mul(val, n_x >> 31);
                n_y_vel_sign = physics_mul(n_y, (sint32)y_vel >> 31);
                y_cross = physics_mul(y_vel, n_y >> 31);
                z_high = (uint32)(z_product >> 32) + physics_mul(n_z, (sint32)input_vz_bits >> 31) + physics_mul(input_vz_bits, n_z >> 31);
                normal_y_hi_work = physics.n_y_hi + n_y_vel_sign;
                physics.n_y_hi = normal_y_hi_work;
                normal_y_hi_work += y_cross;
                physics.n_y_hi = normal_y_hi_work;
                dot = (uint64)x_high << 32 | (uint32)x_product;
                dot += (uint64)physics.n_y_hi << 32 | physics.n_y_lo;
                dot += (uint64)z_high << 32 | (uint32)z_product;
                n_speed = (sint32)((sint64)dot >> 15);
                matrix_inverse_rotate_n(matrix, &physics.wheel[i].n, physics.t_n.v);
                val = physics_mul(physics_neg(physics.t_n.x), n_speed);
                delta = wheel->object.pos.x - physics.local_contact.x;
                if (delta >= 0)
                    delta = 0;
                physics.correction.x = physics_sub(val / 4096, delta);
                val = physics_mul(physics_neg(physics.t_n.z), n_speed);
                delta = wheel->object.pos.z - physics.local_contact.z;
                if (delta >= 0)
                    delta = 0;
                physics.correction.z = physics_sub(val / 4096, delta);
                height = wheel->compression_limit;
                contact_y = physics.local_contact.y;
                if (height < contact_y)
                    height = contact_y;
                val = wheel->rest_y;
                stiffness = wheel->spring;
                val = physics_mul(physics_sub(val, height), stiffness);
                val = (uint32)val << 7;
                correction_y = val / physics.t_n.y;
                physics.correction.y = correction_y;
                if (wheel->compression_limit < contact_y)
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
                        correction_y = physics_add(correction_y, (uint32)delta << 4);
                        physics.correction.y = correction_y;
                        object->rigid.object.flags |= 0x400000;
                    }
                }
                wheel->object.pos.y = physics.local_contact.y;
                stiffness = surface == NULL ? 0 : (sint16)surface->properties[0];
                if (stiffness != 0)
                {
                    load = physics_mul(physics_neg(physics.correction.y), physics_sub(256, stiffness)) >> 7;
                }
                else
                    load = (uint32)physics_neg(physics.correction.y) << 1;
                if ((wheel->object.flags & 0x20000) != 0)
                {
                    dot = (sint64)physics.wheel_vel.x * physics.steering_s;
                    dot -= (sint64)physics.wheel_vel.z * c;
                    lateral_speed = (sint32)((sint64)dot >> 17);
                    dot = (sint64)physics.local_vel.x * c;
                    dot += (sint64)physics.local_vel.z * physics.steering_s;
                    longitudinal_speed = (sint32)((sint64)dot >> 14);
                }
                else
                {
                    lateral_speed = physics.wheel_vel.x >> 5;
                    longitudinal_speed = physics.local_vel.z >> 2;
                }
                val = (sint16)(uint16)properties->throttle;
                friction_limit = val < 0 ? physics_neg(val) : val;
                friction_limit = (uint32)friction_limit << 6;
                if (friction_limit > load)
                    friction_limit = load;
                friction = friction_limit;
                if (val >= 0)
                {
                    if ((wheel->object.flags & 0x10000) == 0)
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
                    friction = physics_sub(friction, val >> 12);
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
                xport_gte_write_control(0, pos_x);
                xport_gte_write_control(2, pos_y);
                xport_gte_write_control(4, pos_z);
                gte_x = physics_clip(correction_x >> 3, -32768, 32767);
                gte_y = physics_clip(physics.correction.y >> 3, -32768, 32767);
                gte_z = physics_clip(correction_z >> 3, -32768, 32767);
                xport_gte_write_data(9, gte_x);
                xport_gte_write_data(10, gte_y);
                xport_gte_write_data(11, gte_z);
                xport_gte_execute(0x0178000C);
                physics.force.x += correction_x;
                physics.force.y += physics.correction.y;
                physics.force.z += physics.correction.z;
                val = xport_gte_read_data(25);
                physics.torque.x += val;
                val = xport_gte_read_data(26);
                physics.torque.y += val;
                val = xport_gte_read_data(27);
                physics.torque.z += val;
                if (surface != NULL)
                {
                    val = (sint16)surface->properties[3];
                    if (val != 0 && val != 7)
                    {
                        callback = level_objects.handler;
                        level_point_callback(callback, &wheel->object, physics.wheel[i].pos.v);
                    }
                }
            }
            wheel_vx_bits = physics.wheel_vel.x;
            s = physics.steering_s;
            wheel_vz_proj = physics.wheel_vel.z;
            val = physics_add(physics_mul(c, wheel_vx_bits), physics_mul(s, wheel_vz_proj));
            val /= 4096;
            delta = physics_mul(val, wheel->spin_scale);
            wheel->spin_vel = val;
            wheel->object.rot.x = (uint16)(wheel->object.rot.x - delta / 0x80000);
        }
        for (i = 0; i < 4; ++i)
        {
            object_update_matrix(&((VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_0 + i])->object);
        }
        matrix_rotate_long(matrix, physics.force.v, physics.force.v);
    }
    else
    {
        bounds = &((const COLLISION_BOX *)object->rigid.object.shape.recs)->bounds;
        for (i = 0; i < 8; ++i)
        {
            physics.corner_contact.x = ((i & 1) != 0 ? bounds->lower.x : bounds->upper.x);
            physics.corner_contact.y = ((i & 2) != 0 ? bounds->lower.y : bounds->upper.y);
            physics.corner_contact.z = ((i & 4) != 0 ? bounds->lower.z : bounds->upper.z);
            matrix_transform_long(matrix, physics.corner_contact.v, physics.corner_contact.v);
            ground = object_ground_height(&object->rigid.object, physics.corner_contact.v, NULL, &surface);
            delta = physics_sub(physics.corner_contact.y, ground);
            if (delta > 0)
            {
                val = physics_neg(object->rigid.vel.x);
                physics.lever.x = physics_clip(val / 4, -2880, 2880);
                val = physics_neg(object->rigid.vel.z);
                correction_z = physics_clip(val / 4, -2880, 2880);
                physics.lever.z = correction_z;
                correction_y = physics_neg(delta);
                physics.lever.y = correction_y;
                val = object->rigid.vel.y;
                if (val > 0)
                {
                    correction_y = physics_sub(correction_y, val >> 2);
                    physics.lever.y = correction_y;
                }
                pos_y = (physics.corner_contact.y - object->rigid.object.pos.y) >> 3;
                pos_z = (physics.corner_contact.z - object->rigid.object.pos.z) >> 3;
                xport_gte_write_control(0, (physics.corner_contact.x - object->rigid.object.pos.x) >> 3);
                xport_gte_write_control(2, pos_y);
                xport_gte_write_control(4, pos_z);
                correction_x = physics.lever.x;
                val = physics.lever.y;
                xport_gte_write_data(9, correction_x >> 3);
                xport_gte_write_data(10, val >> 3);
                xport_gte_write_data(11, correction_z >> 3);
                xport_gte_execute(0x0178000C);
                physics.force.x += correction_x;
                physics.force.y += physics.lever.y;
                physics.force.z += physics.lever.z;
                val = xport_gte_read_data(25);
                physics.torque.x += val;
                val = xport_gte_read_data(26);
                physics.torque.y += val;
                val = xport_gte_read_data(27);
                physics.torque.z += val;
                if (surface != NULL)
                {
                    val = (sint16)surface->properties[3];
                    if (val != 0 && val != 7)
                    {
                        callback = level_objects.handler;
                        level_point_callback(callback, &object->rigid.object, physics.corner_contact.v);
                    }
                }
                if (object->rigid.vel.y >= 19457)
                    object->rigid.object.flags |= 0x400000;
            }
        }
        matrix_inverse_rotate_long(matrix, physics.torque.v, physics.torque.v);
        for (i = 0; i < 4; ++i)
        {
            wheel = (VEHICLE_WHEEL *)object->nodes[VEHICLE_NODE_WHEEL_0 + i];
            val = wheel->spin_vel;
            wheel->object.pos.y = wheel->rest_y;
            val = physics_sub(val, val / 64);
            wheel->spin_vel = val;
            delta = physics_mul(val / 4096, wheel->spin_scale);
            wheel->object.rot.x = (uint16)(wheel->object.rot.x - delta / 0x80000);
            object_update_matrix(&wheel->object);
        }
    }
    force_y = physics.force.y + match_state.gravity;
    physics.force.y = force_y;
    damping = physics_mul(object->speed, object->air_drag);
    for (i = 0; i < 3; ++i)
    {
        dot = (sint64)object->rigid.vel.v[i] * damping;
        if (i == 1)
            val = force_y;
        else
            val = physics.force.v[i];
        delta = ((uint32)(dot >> 32));
        physics.force.v[i] = physics_sub(val, delta);
    }
    rigid_integrate(&object->rigid, physics.force.v, physics.torque.v);
    val = object->rigid.angular_vel.x;
    delta = object->rigid.angular_vel.y;
    object->rigid.angular_vel.x = physics_sub(val, val / 32);
    val = object->rigid.angular_vel.z;
    object->rigid.angular_vel.y = physics_sub(delta, delta / 32);
    object->rigid.angular_vel.z = physics_sub(val, val / 32);
    for (i = 0; i < 3; ++i)
    {
        node = object->nodes[VEHICLE_NODE_WEAPON_0 + i];
        if (node != 0)
        {
            countdown = node->id;
            if (node->id != 0)
                node->id = (uint16)(countdown - 1);
        }
    }
    for (i = 0; i < 3; ++i)
    {
        countdown = object->timer[i];
        if (countdown != 0)
            object->timer[i] = (uint16)(countdown - 1);
    }
    result = object->rigid.object.flags & 0x800000;
    if (result != 0)
    {
        return result;
    }
    if (object->timer[VEHICLE_TIMER_POSITION] != 0)
    {
        camera_target.x = object->rigid.object.matrix.t[0];
        camera_pos.x = object->rigid.object.pos.x;
        camera_step = physics_sub(camera_target.x, camera_pos.x) / 32;
        camera_target.y = object->rigid.object.matrix.t[1];
        camera_pos.y = object->rigid.object.pos.y;
        object->rigid.object.pos.x = physics_add(camera_pos.x, camera_step);
        camera_step = physics_sub(camera_target.y, camera_pos.y) / 32;
        camera_target.z = object->rigid.object.matrix.t[2];
        camera_pos.z = object->rigid.object.pos.z;
        object->rigid.object.pos.y = physics_add(camera_pos.y, camera_step);
        camera_step = physics_sub(camera_target.z, camera_pos.z) / 32;
        result = physics_add(camera_pos.z, camera_step);
        object->rigid.object.pos.z = result;
    }
    else if ((sint16)(uint16)object->rigid.object.id < 0 || (object->rigid.object.flags & 0x40000) != 0)
    {
        camera_target.x = object->rigid.object.matrix.t[0];
        camera_pos.x = object->rigid.object.pos.x;
        stiffness = 256 - properties->drag;
        camera_step = physics_mul(physics_sub(camera_target.x, camera_pos.x), stiffness) / 256;
        camera_target.y = object->rigid.object.matrix.t[1];
        camera_pos.y = object->rigid.object.pos.y;
        delta = physics_mul(physics_sub(camera_target.y, camera_pos.y), stiffness);
        object->rigid.object.pos.x = physics_add(camera_pos.x, camera_step);
        camera_step = delta / 256;
        camera_target.z = object->rigid.object.matrix.t[2];
        camera_pos.z = object->rigid.object.pos.z;
        delta = physics_mul(physics_sub(camera_target.z, camera_pos.z), stiffness);
        object->rigid.object.pos.y = physics_add(camera_pos.y, camera_step);
        result = physics_add(camera_pos.z, delta / 256);
        object->rigid.object.pos.z = result;
    }
    else
    {
        object->rigid.object.pos.x = object->rigid.object.matrix.t[0];
        object->rigid.object.pos.y = object->rigid.object.matrix.t[1];
        object->rigid.object.pos.z = object->rigid.object.matrix.t[2];
    }
    return result;
}

uint32 vehicle_update_physics(VEHICLE *object)
{
    FUNCTION_MARKER(0x8002F998, "SLUS_005.10");
    return vehicle_step_physics(object);
}

static sint32 corner_drag(uint32 vel)
{
    sint32 drag = (sint32)(0 - vel) / 4;
    if (drag > 2880)
        drag = 2880;
    if (drag < -2880)
        drag = -2880;
    return drag;
}

uint32 object_step_corner_physics(RIGID_OBJECT *object, const COLLISION_BOUNDS *bounds)
{
    VECTOR3 point,
        force =
            {
                .u = {0, 11520, 0}
    },
        torque = {.u = {0}};
    uint32 corner;
    uint32 i;
    sint32 height;
    uint32 world_y;
    uint32 fy;
    sint32 y;
    sint32 z;
    uint32 result;
    sint32 penetration, fx, fz, vel_y;
    sint16 n[4];
    FUNCTION_MARKER(0x8001787C, "SLUS_005.10");
    for (corner = 0; corner < 8; ++corner)
    {
        point.u.x = ((corner & 1) != 0 ? bounds->lower.x : bounds->upper.x);
        point.u.y = ((corner & 2) != 0 ? bounds->lower.y : bounds->upper.y);
        point.u.z = ((corner & 4) != 0 ? bounds->lower.z : bounds->upper.z);
        matrix_transform_long(&object->object.matrix, point.v, point.v);
        height = object_ground_height(&object->object, point.v, n, NULL);
        world_y = point.u.y;
        penetration = world_y - height;
        if (penetration <= 0)
            continue;
        fx = corner_drag(object->vel.x);
        fz = corner_drag(object->vel.z);
        fy = 0u - penetration;
        vel_y = object->vel.y;
        if (vel_y > 0)
            fy -= vel_y >> 3;
        y = object->object.matrix.t[1];
        z = object->object.matrix.t[2];
        xport_gte_write_control(0, (sint32)(point.u.x - object->object.matrix.t[0]) >> 4);
        xport_gte_write_control(2, (sint32)(world_y - y) >> 4);
        xport_gte_write_control(4, (sint32)(point.u.z - z) >> 4);
        xport_gte_write_data(9, fx >> 3);
        xport_gte_write_data(10, (sint32)fy >> 3);
        xport_gte_write_data(11, fz >> 3);
        xport_gte_execute(0x178000C);
        force.u.x += fx;
        force.u.y += fy;
        force.u.z += fz;
        for (i = 0; i < 3; ++i)
        {
            torque.u.v[i] += xport_gte_read_data(25 + i) << 1;
        }
    }
    matrix_inverse_rotate_long(&object->object.matrix, torque.v, torque.v);
    rigid_integrate(object, force.v, torque.v);
    object->angular_vel.x = (object->angular_vel.x * 3968) >> 12;
    object->angular_vel.y = (object->angular_vel.y * 3968) >> 12;
    result = (object->angular_vel.z * 3968) >> 12;
    object->angular_vel.z = result;
    return result;
}

static void vehicle_release_payload(OBJECT *base)
{
    navigation_release_path(&((VEHICLE *)base)->navigation);
}

const OBJECT_TYPE vehicle_type = {sizeof(VEHICLE), vehicle_release_payload};

uint32 rigid_advance(RIGID_OBJECT *object)
{
    MATRIX *matrix;
    FUNCTION_MARKER(0x80017324, "SLUS_005.10");
    matrix = &object->object.matrix;
    matrix_rotate_axes(matrix, object->angular_vel.x / 128, object->angular_vel.y / 128, object->angular_vel.z / 128);
    object->object.matrix.t[0] += object->vel.x / 128;
    object->object.matrix.t[1] += object->vel.y / 128;
    object->object.matrix.t[2] += object->vel.z / 128;
    return MatrixNormal(matrix, matrix);
}

uint32 saucer_step_physics(VEHICLE *object)
{
    sint32 ground;
    sint32 product;
    uint32 idx;
    uint32 count;
    OBJECT *weapon;
    uint32 result;
    sint32 height_error;
    FUNCTION_MARKER(0x80030C08, "SLUS_005.10");
    ground = object_ground_height(&object->rigid.object, object->rigid.object.matrix.t, NULL, NULL);
    height_error = (ground - object->rigid.object.matrix.t[1]) / 256;
    object->speed = (sint32)vector_len(&object->rigid.vel) / 128;
    object->rigid.angular_vel.y = object->controls.steering * 64;
    object->rigid.angular_vel.x = (uint32)object->rigid.angular_vel.x + (object->rigid.object.matrix.m[1][2] > 0 ? 512 : -512);
    object->rigid.angular_vel.z = (uint32)object->rigid.angular_vel.z + (object->rigid.object.matrix.m[1][0] >= 0 ? -512 : 512);
    object->rigid.vel.x += object->rigid.object.matrix.m[0][2] * object->controls.throttle / 16;
    product = height_error * (height_error < 0 ? -height_error : height_error);
    object->rigid.vel.y = object->rigid.vel.y + 7168 - (sint32)((uint32)object->ground_offset * 7168) / (product > 2048 ? product : 2048);
    object->rigid.vel.z += object->rigid.object.matrix.m[2][2] * object->controls.throttle / 16;
    rigid_advance(&object->rigid);
    object->rigid.angular_vel.x = (object->rigid.angular_vel.x * 3968) >> 12;
    object->rigid.angular_vel.y = (object->rigid.angular_vel.y * 3968) >> 12;
    object->rigid.angular_vel.z = (object->rigid.angular_vel.z * 3968) >> 12;
    object->rigid.vel.x -= object->rigid.vel.x / 64;
    object->rigid.vel.y -= object->rigid.vel.y / 64;
    object->rigid.vel.z -= object->rigid.vel.z / 64;
    for (idx = 0; idx < 3; ++idx)
    {
        weapon = object->nodes[VEHICLE_NODE_WEAPON_0 + idx];
        if (weapon != 0)
        {
            count = (uint16)weapon->id;
            if (weapon->id != 0)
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
    if (!object->timer[VEHICLE_TIMER_POSITION])
    {
        object->rigid.object.pos.x = object->rigid.object.matrix.t[0];
        object->rigid.object.pos.y = object->rigid.object.matrix.t[1];
        object->rigid.object.pos.z = object->rigid.object.matrix.t[2];
        return 0;
    }
    object->rigid.object.pos.x += (object->rigid.object.matrix.t[0] - object->rigid.object.pos.x) / 32;
    object->rigid.object.pos.y += (object->rigid.object.matrix.t[1] - object->rigid.object.pos.y) / 32;
    result = object->rigid.object.pos.z + (object->rigid.object.matrix.t[2] - object->rigid.object.pos.z) / 32;
    object->rigid.object.pos.z = result;
    return result;
}

static uint32 rigid_integrate(RIGID_OBJECT *object, const sint32 *force, const sint32 *torque)
{
    sint32 z_rot;
    FUNCTION_MARKER(0x800173FC, "SLUS_005.10");
    object->vel.x += force[0];
    object->vel.y += force[1];
    object->vel.z += force[2];
    object->angular_vel.x += (sint32)(torque[0] * (uint32)object->inverse_inertia.x) / 64;
    object->angular_vel.y += (sint32)(torque[1] * (uint32)object->inverse_inertia.y) / 64;
    z_rot = object->angular_vel.z + (sint32)(torque[2] * (uint32)object->inverse_inertia.z) / 64;
    object->angular_vel.z = z_rot;
    matrix_rotate_axes(&object->object.matrix, object->angular_vel.x / 128, object->angular_vel.y / 128, z_rot / 128);
    object->object.matrix.t[0] += object->vel.x / 128;
    object->object.matrix.t[1] += object->vel.y / 128;
    object->object.matrix.t[2] += object->vel.z / 128;
    return MatrixNormal(&object->object.matrix, &object->object.matrix);
}
