#include "batch.h"
#include <stdlib.h>

static sint32 secret_limit(sint32 value, sint32 limit)
{
    if (value < -limit)
        return -limit;
    return value > limit ? limit : value;
}

static void secret_transform_point(uint32 matrix, sint32 *point)
{
    uint32 output[3];
    v8_native_transform_long(matrix, 0, point, output);
    point[0] = output[0];
    point[1] = output[1];
    point[2] = output[2];
}

static uint32 create_ground_effect(uint32 position, const sint32 *host_position, uint16 kind, sint32 duration)
{
    uint32 effect = sub_8001AC44(r_u32(0x800737D8), kind, 128, 8);
    uint32 descriptor;
    uint32 size;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 child;
    w_u8(effect + 4, 7);
    w_u32(effect, duration != 0 ? 0x104 : 0x124);
    descriptor = r_u32(effect + 92);
    size = r_u32(descriptor + 16);
    w_u32(effect + 84, size);
    x = host_position != NULL ? host_position[0] : r_u32(position);
    y = host_position != NULL ? host_position[1] : r_u32(position + 4);
    z = host_position != NULL ? host_position[2] : r_u32(position + 8);
    w_u32(effect + 72, x);
    w_u32(effect + 76, y);
    w_u32(effect + 80, z);
    child = r_u32(effect + 56);
    w_u32(effect + 100, 0x8003EFC8);
    w_u16(effect + 12, duration / 12);
    w_u32(child + 100, 0x8003E7B4);
    sub_8002036C(effect, duration);
    return effect;
}

uint32 sub_8003FDCC(uint32 position, uint16 kind, sint32 duration)
{
    FUNCTION_MARKER(0x8003FDCC, "SLUS_005.10");
    return create_ground_effect(position, NULL, kind, duration);
}

uint32 v8_native_3FDCC(const sint32 *position, uint16 kind, sint32 duration)
{
    FUNCTION_MARKER(0x8003FDCC, "SLUS_005.10");
    return create_ground_effect(0, position, kind, duration);
}

uint32 sub_8001ABD0(uint32 object)
{
    uint32 asset;
    uint32 kind;
    uint32 result;
    FUNCTION_MARKER(0x8001ABD0, "SLUS_005.10");
    asset = r_u32(object + 88);
    kind = r_u16(object + 10);
    result = sub_8001AB98(asset, kind);
    w_u32(object + 96, result);
    w_u16(object + 70, 0);
    return result;
}

uint32 sub_80021808(sint32 kind)
{
    uint32 tree;
    FUNCTION_MARKER(0x80021808, "SLUS_005.10");
    tree = r_u32(0x80065A00);
    return sub_8002111C(tree, kind, 0);
}

uint32 sub_801010F4(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    sint32 local[3];
    sint32 impact[3];
    FUNCTION_MARKER(0x000010F4, "SCRTBASE.DLL");
    if (mode >= 5)
        return 0;
    target = r_u32(module + 0xF0 + mode * 4);
    switch (target - module)
    {
        case 0x1138:
        {
            uint32 x = r_u32(object + 72);
            uint32 vx = r_u32(object + 136);
            uint32 y;
            uint32 vy;
            uint32 z;
            uint32 vz;
            uint32 timer;
            w_u32(object + 72, x + vx);
            y = r_u32(object + 76);
            vy = r_u32(object + 140);
            z = r_u32(object + 80);
            w_u32(object + 76, y + vy);
            vz = r_u32(object + 144);
            w_u32(object + 80, z + vz);
            x = r_u32(object + 72);
            y = r_u32(object + 76);
            z = r_u32(object + 80);
            w_u32(object + 36, x);
            w_u32(object + 40, y);
            w_u32(object + 44, z);
            if (value != 0)
            {
                uint32 volume = sub_800446DC(object + 72);
                sint32 channel = r_s8(object + 5);
                sub_80044574(channel, volume, volume);
            }
            timer = r_u16(object + 148) + 1;
            w_u16(object + 148, timer);
            if ((timer & 3) == 0)
            {
                uint32 particle = sub_8001AC44(r_u32(0x800737D8), 19, 152, 8);
                sint32 phase;
                sint32 direction;
                w_u8(particle + 4, 4);
                w_u32(particle, 0x4B4);
                x = r_u32(object + 72);
                y = r_u32(object + 76);
                z = r_u32(object + 80);
                w_u32(particle + 72, x);
                w_u32(particle + 76, y);
                w_u32(particle + 80, z);
                w_u32(particle + 100, module + 0x100C);
                phase = r_s16(object + 148);
                w_u16(particle + 68, phase * 96);
                direction = r_s16(object + 20);
                w_u32(particle + 136, 0 - (uint32)direction);
                direction = r_s16(object + 26);
                w_u32(particle + 140, 0 - (uint32)direction);
                direction = r_s16(object + 32);
                w_u32(particle + 144, 0 - (uint32)direction);
                sub_8002036C(particle, object);
            }
            if (r_s16(object + 148) < 240)
            {
                sint32 ax = r_s16(object + 20) * 28 / 4096;
                sint32 ay = r_s16(object + 26) * 28 / 4096;
                sint32 az;
                vx = r_u32(object + 136);
                w_u32(object + 136, vx + ax);
                az = r_s16(object + 32) * 28 / 4096;
                vy = r_u32(object + 140);
                w_u32(object + 140, vy + ay);
                vz = r_u32(object + 144);
                w_u32(object + 144, vz + az);
                return 0;
            }
            {
                uint32 bounds = r_u32(object + 92) + 4;
                uint32 other = r_u32(object + 132);
                sint32 pitch;
                sint32 yaw;
                uint32 phase;
                uint32 clock;
                sint32 desired;
                sint32 correction;
                sint32 direction;
                sint32 counter;
                uint32 first;
                uint32 second;
                uint32 height;
                if (other == 0)
                {
                    local[0] = 0;
                    local[1] = 4096;
                    local[2] = 0;
                }
                else if (r_u16(other + 12) == 0)
                {
                    w_u32(object + 132, 0);
                }
                if (r_s8(object + 8) != 0)
                {
                    v8_native_inverse_transform(object + 16, other + 72, local);
                }
                else
                {
                    first = r_u32(other + 72);
                    second = r_u32(object + 72);
                    local[0] = first - second;
                    local[1] = 0;
                    first = r_u32(other + 80);
                    second = r_u32(object + 80);
                    local[2] = first - second;
                    inverse_rotate_host_vector(object + 16, local, local);
                }
                pitch = secret_limit(ratan2((sint32)(0 - (uint32)local[1]), local[2]), 64);
                yaw = secret_limit(ratan2(local[0], local[2]), 64);
                sub_800439B8(object + 16, pitch, yaw, 0);
                phase = r_u8(object + 9);
                clock = r_u32(0x80065310);
                if (((clock - phase) & 31) == 0)
                    normalize_guest_matrix(object + 16, object + 16);
                direction = r_s16(object + 20);
                vx = r_u32(object + 136);
                desired = direction * 15258 / 4096;
                correction = secret_limit((sint32)((uint32)desired - vx) / 16, 256);
                direction = r_s16(object + 26);
                vx = r_u32(object + 136);
                w_u32(object + 136, vx + correction);
                desired = direction * 15258 / 4096;
                vy = r_u32(object + 140);
                correction = secret_limit((sint32)((uint32)desired - vy) / 16, 256);
                direction = r_s16(object + 32);
                vy = r_u32(object + 140);
                w_u32(object + 140, vy + correction);
                desired = direction * 15258 / 4096;
                vz = r_u32(object + 144);
                correction = secret_limit((sint32)((uint32)desired - vz) / 16, 256);
                vz = r_u32(object + 144);
                counter = r_s16(object + 148);
                w_u32(object + 144, vz + correction);
                if (counter >= 601)
                {
                    w_u8(object + 8, 1);
                }
                else if (counter >= 61)
                {
                    sint32 az = local[2] < 0 ? (sint32)(0 - (uint32)local[2]) : local[2];
                    sint32 ax = local[0] < 0 ? (sint32)(0 - (uint32)local[0]) : local[0];
                    if (az < ax)
                        az = ax;
                    if (az <= 1023999)
                        w_u8(object + 8, 1);
                }
                first = r_u32(bounds);
                second = r_u32(bounds + 12);
                local[0] = (sint32)(first + second) / 2;
                first = r_u32(bounds + 4);
                second = r_u32(bounds + 16);
                local[1] = (sint32)(first + second) / 2;
                local[2] = r_u32(bounds + 20);
                secret_transform_point(object + 16, local);
                height = sub_80025400(local[0], local[2]);
                if (local[1] < (sint32)height)
                    return 0;
            }
        }
        case 0x168C:
        {
            uint32 bounds = r_u32(object + 92) + 4;
            uint32 first = r_u32(bounds);
            uint32 second = r_u32(bounds + 12);
            uint32 effect;
            uint32 flags;
            uint32 voice;
            uint32 table;
            uint32 wave;
            impact[0] = (sint32)(first + second) / 2;
            first = r_u32(bounds + 4);
            second = r_u32(bounds + 16);
            impact[1] = (sint32)(first + second) / 2;
            impact[2] = r_u32(bounds + 20);
            secret_transform_point(object + 16, impact);
            impact[1] = sub_80025400(impact[0], impact[2]);
            effect = v8_native_3FDCC(impact, 41, 300);
            flags = r_u32(effect);
            w_u32(effect, flags | 0x10);
            v8_native_3FD24(impact, 0);
            voice = sub_8004410C();
            table = r_u32(0x800658FC);
            play_positional_sound_host(voice, table, 56, impact);
            flags = r_u32(object);
            w_u32(object, flags | 0x22);
            sub_80020890(object, 15);
            sub_80020778(object);
            wave = sub_8001D470(0x1484);
            w_u32(wave + 100, module + 0xCA0);
            first = impact[0];
            second = impact[1];
            flags = impact[2];
            w_u32(wave + 72, first);
            w_u32(wave + 76, second);
            w_u32(wave + 80, flags);
            w_u32(wave, 0xA0);
            sub_8002036C(wave, object);
            return 0xFFFFFFFF;
        }
        case 0x17B0:
        {
            uint32 voice = sub_8004410C();
            uint32 table = r_u32(0x800658FC);
            sub_8004483C(voice, table, 57, object + 36);
            sub_800205F8(object);
            return 0xFFFFFFFF;
        }
        case 0x17E0:
        {
            uint32 voice = sub_8004410C();
            uint32 asset = r_u32(object + 88);
            uint32 table;
            w_u8(object + 5, voice);
            table = r_u32(asset + 8);
            sub_800443C8((sint8)voice, table, 3, 0, voice << 24);
            return 0;
        }
        case 0x1810:
            sub_800441C8(r_s8(object + 5), target);
            return 0;
        case 0x181C:
            return 0;
        default:
            abort();
    }
}

uint32 sub_8010183C(uint32 module, uint32 object, uint32 target)
{
    uint32 child;
    uint32 descriptor;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 identity;
    uint32 owner;
    FUNCTION_MARKER(0x0000183C, "SCRTBASE.DLL");
    child = sub_8001AC44(r_u32(object + 88), 439, 152, 8);
    descriptor = sub_8001B038(object, 0x8000);
    sub_8001D68C(child + 16, object, descriptor);
    x = r_u32(child + 36);
    y = r_u32(child + 40);
    z = r_u32(child + 44);
    w_u32(child + 72, x);
    w_u32(child + 76, y);
    w_u32(child + 80, z);
    w_u32(child, 132);
    w_u8(child + 4, 7);
    identity = r_u16(object + 6);
    w_u16(child + 12, 0);
    w_u32(child + 100, module + 0x10F4);
    w_u16(child + 6, identity);
    owner = r_u32(target + 228);
    w_u32(child + 132, owner != 0 ? owner : target);
    sub_8002036C(child, child);
    return child;
}

uint32 sub_80101904(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00001904, "SCRTBASE.DLL");
    if (mode == 1)
    {
        uint32 child = r_u32(object + 56);
        while (child != 0)
        {
            if (r_s16(child + 6) == 0)
            {
                w_u32(object + 120, child);
                w_u8(child + 4, 3);
                break;
            }
            child = r_u32(child + 52);
        }
        sub_8001ABD0(object);
        sub_8001F9CC(object, 0);
    }
    else if (mode == 2)
    {
        uint32 child = r_u32(object + 120);
        uint32 flags = r_u32(child);
        w_u32(child, flags & 0xFFFFFFDF);
        w_u8(object + 8, 0);
        sub_8001ABD0(object);
        sub_8001F9CC(object, 0);
    }
    else if (mode == 3)
    {
        uint32 component = r_u32(value + 12);
        if (r_u8(component + 4) == 3)
        {
            uint32 other = r_u32(value);
            if (r_u8(other + 4) == 2)
            {
                uint32 flags = r_u32(component);
                w_u32(component, flags | 0x20);
                if (r_s8(object + 8) == 1)
                {
                    uint32 time;
                    uint32 animation;
                    uint32 voice;
                    uint32 table;
                    other = r_u32(value);
                    sub_8010183C(module, object, other);
                    time = r_u16(object + 70);
                    animation = r_u32(object + 96);
                    w_u8(object + 8, 2);
                    time += r_u16(animation);
                    sub_8001F9CC(object, time);
                    voice = sub_8004410C();
                    other = r_u32(value);
                    table = r_u32(0x800658FC);
                    sub_800447E8(voice, table, 20, other + 36);
                }
                return 0;
            }
        }
        if (sub_8002239C(object, value) != 0)
            sub_80020844(object);
    }
    else if (mode == 8)
    {
        if (sub_80022320(object, value) != 0)
            sub_80020844(object);
    }
    return 0;
}

uint32 sub_80101ACC(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00001ACC, "SCRTBASE.DLL");
    if (mode == 1)
    {
        uint32 child = r_u32(object + 56);
        w_u8(child + 4, 3);
    }
    else if (mode == 2)
    {
        uint32 child = r_u32(object + 56);
        uint32 flags = r_u32(child);
        w_u32(child, flags & 0xFFFFFFDF);
    }
    else if (mode == 3)
    {
        uint32 component = r_u32(value + 12);
        if (r_u8(component + 4) == 3)
        {
            uint32 other = r_u32(value);
            if (r_u8(other + 4) == 2)
            {
                uint32 selected = sub_80021808(r_s32(other + 128) < 0 ? 117 : 116);
                uint32 animation = r_u32(selected + 96);
                uint32 time = r_u16(animation);
                uint32 flags;
                uint32 voice;
                uint32 table;
                sub_8001F9CC(selected, time);
                w_u8(selected + 8, 1);
                sub_80020890(selected, 600);
                sub_80020890(object, 600);
                flags = r_u32(component);
                w_u32(component, flags | 0x20);
                voice = sub_8004410C();
                table = r_u32(0x800658FC);
                sub_800447E8(voice, table, 20, other + 36);
                return 0;
            }
        }
        if (sub_8002239C(object, value) != 0)
            sub_80020844(object);
    }
    else if (mode == 8)
    {
        if (sub_80022320(object, value) != 0)
            sub_80020844(object);
    }
    return 0;
}
