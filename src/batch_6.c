#include "batch.h"
#include <stdlib.h>

static uint32 rotate_short_loaded(uint32 matrix, sint16 *output)
{
    uint32 result = sub_8004366C(matrix);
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

uint32 sub_800434F8(uint32 matrix, uint32 vector, uint32 destination)
{
    sint16 output[3];
    uint32 result;
    FUNCTION_MARKER(0x800434F8, "SLUS_005.10");
    xport_gte_write_data(0, r_u32(vector));
    xport_gte_write_data(1, r_u32(vector + 4));
    result = rotate_short_loaded(matrix, output);
    w_u16(destination, output[0]);
    w_u16(destination + 2, output[1]);
    w_u16(destination + 4, output[2]);
    return result;
}

uint32 v8_native_434F8(uint32 matrix, sint16 *vector)
{
    uint32 xy = (uint16)vector[0] | ((uint32)(uint16)vector[1] << 16);
    xport_gte_write_data(0, xy);
    xport_gte_write_data(1, (uint16)vector[2]);
    return rotate_short_loaded(matrix, vector);
}

static uint32 apply_object_force(uint32 object, uint32 velocity, uint32 point, const sint32 *host_velocity)
{
    uint32 x = r_u32(object + 128);
    uint32 vx = host_velocity != NULL ? host_velocity[0] : r_u32(velocity);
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
    sint16 torque[3];
    sint32 product;
    uint32 result;
    w_u32(object + 128, x + vx);
    y = r_u32(object + 132);
    vy = host_velocity != NULL ? host_velocity[1] : r_u32(velocity + 4);
    z = r_u32(object + 136);
    w_u32(object + 132, y + vy);
    vz = host_velocity != NULL ? host_velocity[2] : r_u32(velocity + 8);
    w_u32(object + 136, z + vz);
    px = r_u32(point);
    ox = r_u32(object + 72);
    py = r_u32(point + 4);
    oy = r_u32(object + 76);
    pz = r_u32(point + 8);
    oz = r_u32(object + 80);
    xport_gte_write_control(0, (sint32)(px - ox) >> 3);
    xport_gte_write_control(2, (sint32)(py - oy) >> 3);
    xport_gte_write_control(4, (sint32)(pz - oz) >> 3);
    vx = host_velocity != NULL ? host_velocity[0] : r_u32(velocity);
    vy = host_velocity != NULL ? host_velocity[1] : r_u32(velocity + 4);
    vz = host_velocity != NULL ? host_velocity[2] : r_u32(velocity + 8);
    xport_gte_write_data(9, (sint32)vx >> 3);
    xport_gte_write_data(10, (sint32)vy >> 3);
    xport_gte_write_data(11, (sint32)vz >> 3);
    xport_gte_execute(0x0178000C);
    torque[0] = xport_gte_read_data(25);
    torque[1] = xport_gte_read_data(26);
    torque[2] = xport_gte_read_data(27);
    v8_native_434F8(object + 16, torque);
    product = torque[0] * r_s16(object + 156);
    result = r_u32(object + 144);
    w_u32(object + 144, result + product / 128);
    product = torque[1] * r_s16(object + 158);
    result = r_u32(object + 148);
    w_u32(object + 148, result + product / 128);
    product = torque[2] * r_s16(object + 160);
    result = r_u32(object + 152);
    result += product / 128;
    w_u32(object + 152, result);
    return result;
}

uint32 sub_800176F8(uint32 object, uint32 velocity, uint32 point)
{
    FUNCTION_MARKER(0x800176F8, "SLUS_005.10");
    return apply_object_force(object, velocity, point, NULL);
}

uint32 v8_native_176F8(uint32 object, const sint32 *velocity, uint32 point)
{
    return apply_object_force(object, 0, point, velocity);
}

uint32 sub_8003E564(uint32 object, uint32 model)
{
    uint32 result;
    FUNCTION_MARKER(0x8003E564, "SLUS_005.10");
    result = sub_8003E254(model, 65536, 65536);
    w_u32(object + 112, result);
    return result;
}

static uint32 spawn_point_effect(uint32 point, const sint32 *host_point, uint32 incoming_s1)
{
    uint32 object;
    uint32 x;
    uint32 y;
    uint32 z;
    object = sub_8001AC44(r_u32(0x800737D8), 22, 128, 8);
    w_u8(object + 4, 4);
    w_u32(object, 180);
    x = host_point != NULL ? host_point[0] : r_u32(point);
    y = host_point != NULL ? host_point[1] : r_u32(point + 4);
    z = host_point != NULL ? host_point[2] : r_u32(point + 8);
    w_u32(object + 72, x);
    w_u32(object + 76, y);
    w_u32(object + 80, z);
    w_u32(object + 100, 0x8004007C);
    sub_8002036C(object, incoming_s1);
    return object;
}

uint32 sub_80040234(uint32 point)
{
    FUNCTION_MARKER(0x80040234, "SLUS_005.10");
    return spawn_point_effect(point, NULL, point);
}

uint32 v8_native_40234(const sint32 *point, uint32 incoming_s1)
{
    return spawn_point_effect(0, point, incoming_s1);
}

static void airgrave_propellers(uint32 object, uint32 value)
{
    uint32 child;
    uint32 step;
    uint32 volume;
    if (value == 0)
        return;
    child = r_u32(object + 56);
    step = value << 8;
    while (child != 0) {
        if (r_s16(child + 6) == 0) {
            w_u16(child + 68, r_u16(child + 68) + step);
            sub_8001D708(child);
        }
        child = r_u32(child + 52);
    }
    volume = sub_800449BC(object + 72);
    sub_80044574(r_s8(object + 5), volume << 1, volume);
}

static void airgrave_turn(uint32 object, sint32 limit, uint32 next)
{
    uint32 yaw = r_u16(object + 66);
    sint32 x_speed;
    sint32 z_speed;
    sint32 current_yaw;
    w_u16(object + 66, yaw - 8);
    sub_8001D708(object);
    x_speed = r_s16(object + 20) * 3051 / 4096;
    z_speed = r_s16(object + 32) * 3051 / 4096;
    w_u32(object + 128, x_speed);
    current_yaw = r_s16(object + 66);
    w_u32(object + 136, z_speed);
    if (current_yaw < limit)
        w_u8(object + 8, next);
}

uint32 sub_80100C70(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x00000C70, "AIRGRAVE.DLL");
    if (mode >= 9)
        return 0;
    target = r_u32(module + 0x68 + 4 * mode);
    switch (target - module) {
    case 0xCBC:
        {
            sint32 state;
            if (r_s8(object + 8) >= 0) {
                uint32 x = r_u32(object + 72);
                uint32 vx = r_u32(object + 128);
                uint32 y;
                uint32 vy;
                uint32 z;
                uint32 vz;
                w_u32(object + 72, x + vx);
                y = r_u32(object + 76);
                vy = r_u32(object + 132);
                z = r_u32(object + 80);
                w_u32(object + 76, y + vy);
                vz = r_u32(object + 136);
                w_u32(object + 80, z + vz);
                x = r_u32(object + 72);
                y = r_u32(object + 76);
                z = r_u32(object + 80);
                w_u32(object + 36, x);
                w_u32(object + 40, y);
                w_u32(object + 44, z);
            }
            state = (sint8)(r_u8(object + 8) + 1);
            if ((uint32)state < 10) {
                uint32 action = r_u32(module + 0x90 + 4 * (uint32)state);
                switch (action - module) {
                case 0xD5C:
                    {
                        uint32 phase;
                        uint32 frame;
                        sub_8001787C(object, r_u32(object + 92) + 4);
                        phase = r_u8(object + 9);
                        frame = r_u32(0x80065310);
                        if (((frame - phase) & 3) == 0) {
                            uint32 child = sub_8001AC44(r_u32(0x800737D8), 33, 128, 8);
                            uint32 flags = r_u32(child);
                            uint32 x;
                            uint32 y;
                            uint32 z;
                            frame = r_u32(0x80065310);
                            w_u32(child, flags | 0x4B4);
                            x = r_u32(object + 36);
                            y = r_u32(object + 40);
                            z = r_u32(object + 44);
                            w_u32(child + 72, x);
                            w_u32(child + 76, y);
                            w_u32(child + 80, z);
                            w_u16(child + 68, frame * 96);
                            w_u32(child + 100, module + 0xC18);
                            sub_8002036C(child, object);
                        }
                    }
                    return 0;
                case 0xDF8:
                    {
                        uint32 speed = r_u32(object + 128) + 32;
                        w_u32(object + 128, speed);
                        if ((sint32)speed >= 15259)
                            w_u8(object + 8, 1);
                    }
                    break;
                case 0xE1C:
                    {
                        uint32 roll = r_u16(object + 68);
                        uint32 yaw = r_u16(object + 66);
                        sint32 velocity;
                        sint32 x_speed;
                        sint32 z_speed;
                        sint32 current_roll;
                        w_u16(object + 68, roll + 1);
                        w_u16(object + 66, yaw + 1);
                        sub_8001D708(object);
                        velocity = r_s32(object + 132);
                        if (velocity >= -1982)
                            w_u32(object + 132, (uint32)velocity - 6);
                        x_speed = r_s16(object + 20) * 15258 / 4096;
                        z_speed = r_s16(object + 32) * 15258 / 4096;
                        w_u32(object + 128, x_speed);
                        current_roll = r_s16(object + 68);
                        w_u32(object + 136, z_speed);
                        if (current_roll >= 342)
                            w_u8(object + 8, 2);
                    }
                    break;
                case 0xEE8:
                    {
                        uint32 edge = r_u32(0x80065B38);
                        uint32 x = r_u32(object + 72);
                        if (edge + 0x400000 < x) {
                            uint32 ground;
                            uint32 vy;
                            w_u16(object + 64, 0);
                            w_u16(object + 66, 0xFC00);
                            w_u16(object + 68, 0);
                            w_u32(object + 128, 0xFFFFC466);
                            w_u32(object + 132, 1983);
                            w_u32(object + 136, 0);
                            w_u32(object + 72, 80939368);
                            ground = sub_80025400(0x4018000, 0x3C50000);
                            vy = r_u32(object + 132);
                            w_u32(object + 80, 0x3C50000);
                            w_u32(object + 76, ground - vy * 900);
                            w_u8(object + 8, 3);
                            sub_8001D708(object);
                        }
                    }
                    break;
                case 0xFA8:
                    {
                        uint32 x = r_u32(object + 72);
                        uint32 z = r_u32(object + 80);
                        sint32 ground = (sint32)sub_80025400(x, z);
                        sint32 y = r_s32(object + 76);
                        if (y >= ground) {
                            w_u32(object + 132, 0);
                            w_u8(object + 8, 4);
                        }
                    }
                    break;
                case 0xFD8:
                    {
                        uint32 speed = r_u32(object + 128) + 24;
                        w_u32(object + 128, speed);
                        if ((sint32)speed >= -3051)
                            w_u8(object + 8, 5);
                    }
                    break;
                case 0xFFC:
                    if (r_s32(object + 72) <= 0x3A44B28)
                        w_u8(object + 8, 6);
                    break;
                case 0x101C:
                    airgrave_turn(object, -2047, 7);
                    break;
                case 0x10BC:
                    if (r_s32(object + 80) <= 0x39ACB28)
                        w_u8(object + 8, 8);
                    break;
                case 0x10DC:
                    airgrave_turn(object, -3071, 0);
                    break;
                case 0x1174:
                    break;
                default:
                    abort();
                }
            }
            airgrave_propellers(object, value);
        }
        return 0;
    case 0x13FC:
        w_u16(object + 156, 64);
        w_u16(object + 158, 64);
        w_u16(object + 160, 64);
        if (r_s8(object + 8) != 0) {
            uint32 flags = r_u32(object);
            w_u32(object + 100, module + 0x68C);
            w_u8(object + 8, 0);
            w_u32(object, flags | 0x12A);
            sub_80020890(object, 60);
        } else {
            uint32 flags = r_u32(object);
            uint32 voice;
            uint32 descriptor;
            uint32 table;
            w_u32(object, flags | 0x188);
            voice = sub_8004410C();
            descriptor = r_u32(object + 88);
            w_u8(object + 5, voice);
            table = r_u32(descriptor + 8);
            sub_800443C8((sint8)voice, table, 1, 0, voice << 24);
        }
        {
            uint32 model = sub_8001BDA0(r_u32(object + 88), 224, object);
            sub_8003E564(object, model);
        }
        return 0;
    case 0x13C8:
        sub_8003FC50(object);
        sub_800205F8(object);
        return 0xFFFFFFFF;
    case 0x11DC:
        {
            uint32 contact = r_u32(value + 4);
            uint32 enabled = r_u16(contact + 2);
            uint32 other = r_u32(value);
            uint32 kind = r_u8(other + 4);
            if (enabled != 0 && kind == 2) {
                sint32 force[3];
                uint32 point = value + 20;
                uint32 voice;
                uint32 descriptor;
                uint32 table;
                sub_8001F5A0(object, value);
                force[0] = r_s32(value + 20) < 0 ? -524288 : 524288;
                force[1] = -262144;
                force[2] = 262144;
                v8_native_43358(object + 16, force, force);
                sub_80043408(object + 16, point, point);
                v8_native_176F8(other, force, point);
                sub_800435C0(other + 16, point, point);
                voice = sub_8004410C();
                descriptor = r_u32(object + 88);
                table = r_u32(descriptor + 8);
                sub_800447E8(voice, table, 3, point);
                sub_80040234(point);
                sub_8002C6FC(other, -100, point, 1);
                return 0;
            }
            if (kind != 7)
                return 0;
            value = r_u16(other + 12);
        }
        /* continue with the damage path */
    case 0x12DC:
        if (sub_80022320(object, value) != 0) {
            uint32 vx = r_u32(object + 128);
            uint32 vy = r_u32(object + 132);
            uint32 vz = r_u32(object + 136);
            uint32 i;
            w_u8(object + 8, 255);
            w_u32(object + 128, vx << 7);
            w_u32(object + 132, vy << 7);
            w_u32(object + 136, vz << 7);
            sub_80020890(object, 300);
            for (i = 0; i < 3; ++i) {
                sint32 velocity[3];
                uint32 random = sub_80017160();
                velocity[0] = ((sint32)(random * 3051) >> 15) - 1525;
                velocity[1] = -4577;
                random = sub_80017160();
                velocity[2] = ((sint32)(random * 3051) >> 15) - 1525;
                sub_8003CEE0(0x7F780000, object + 72, velocity, velocity[2]);
            }
            sub_800441C8(r_s8(object + 5), 0);
            w_u8(object + 5, 0);
        }
        return 0;
    case 0x14A0:
        sub_800441C8(r_s8(object + 5), target);
        return 0;
    case 0x13E0:
        return sub_8001AC44(object, value & 0xFFFF, 168, 0);
    case 0x14AC:
        return 0;
    default:
        abort();
    }
}
