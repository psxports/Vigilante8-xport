#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include <stdlib.h>

uint32 sub_80039D14(uint32 weapon, uint32 mode, uint32 value)
{
    uint32 target, phase, child, rotation, flags, voice, table, source, asset, kind;
    uint32 created, words[4], group, i, detached, count, ammo, node;
    sint32 distance, desired_kind;
    FUNCTION_MARKER(0x80039D14, "SLUS_005.10");
    if (mode >= 16)
        return 0;
    target = r_u32(0x80010968 + mode * 4);
    switch (target)
    {
        case 0x80039D60:
            if (sub_8003C538(weapon, value) == 0)
                return 0;
            if ((sint32)value < 0)
                return 0;
            phase = r_u8(weapon + 9);
            child = r_u32(weapon + 56);
            if (phase < 30)
            {
                rotation = r_u16(child + 64);
                w_u16(child + 64, rotation - 17);
            }
            else if (phase >= 61)
            {
                rotation = r_u16(child + 64);
                w_u16(child + 64, rotation + 17);
            }
            if (value != 0)
                (void)sub_8001D708(child);
            phase = r_u8(weapon + 9) + 1;
            w_u8(weapon + 9, phase);
            if ((phase & 0xFF) == 91)
                (void)sub_80020778(weapon);
            return 0;
        case 0x80039DF4:
            return 6;
        case 0x80039DFC:
            if ((r_u32(weapon) & 0x80) != 0)
            {
                voice = sub_8004410C();
                table = r_u32(0x800658FC);
                (void)sub_8004445C(voice, table, 21);
            }
            else
            {
                child = r_u32(weapon + 56);
                source = r_u32(child + 56);
                asset = r_u32(source + 88);
                kind = r_u16(source + 10);
                created = sub_8001AC44(asset, kind, 152, 0);
                w_u16(created + 6, 3);
                for (group = 0; group < 2; ++group)
                {
                    for (i = 0; i < 4; ++i)
                        words[i] = r_u32(source + 16 + group * 16 + i * 4);
                    for (i = 0; i < 4; ++i)
                        w_u32(created + 16 + group * 16 + i * 4, words[i]);
                }
                w_u8(created + 4, 7);
                w_u16(created + 12, 100);
                w_u32(created + 100, 0x8003959C);
                w_u32(created + 128, value);
                w_u32(created + 132, value);
                w_u16(created + 150, 30);
                (void)sub_80020744(created);
                if (r_u16(weapon + 12) < 4)
                {
                    detached = sub_8001D564(source);
                    (void)sub_8001AF48(detached, detached);
                }
                child = r_u32(weapon + 56);
                (void)sub_8001D4F0(child, created);
                voice = sub_8004410C();
                table = r_u32(0x800658FC);
                (void)sub_800447E8(voice, table, 46, value + 36);
                voice = sub_8004410C();
                asset = r_u32(weapon + 88);
                table = r_u32(asset + 8);
                (void)sub_8004445C(voice, table, 0);
                count = r_u32(0x80065A5C);
                ammo = r_u16(weapon + 12);
                w_u32(0x80065A5C, count + 1);
                w_u16(weapon + 12, ammo - 1);
                w_u8(weapon + 9, 0);
                (void)sub_80020744(weapon);
            }
            return r_s16(value + 6) < 0 ? 300 : 360;
        case 0x80039F80:
            if (r_u32(0x80065A5C) != 0)
                return 0;
            target = r_u32(value + 228);
            distance = sub_80016AAC(value + 72, target + 72);
            return distance <= 0x3E7FFF && distance > 0x96000;
        case 0x80039FC8:
            child = r_u32(weapon + 56);
            node = r_u32(child + 56);
            desired_kind = r_s16(node + 6);
            if (desired_kind == 0)
                return 0;
            desired_kind -= 1;
            child = r_u32(value + 56);
            node = r_u32(child + 56);
            while (r_s16(node + 6) != desired_kind)
                node = r_u32(node + 52);
            detached = sub_8001D564(node);
            child = r_u32(weapon + 56);
            (void)sub_8001D544(child, detached);
            return 0;
        case 0x8003A03C:
            return 0x801F;
        case 0x8003A044:
            flags = r_u32(weapon);
            w_u16(weapon + 12, 3);
            w_u8(weapon + 8, 6);
            w_u32(weapon, flags | 0x4000);
            return 0;
        case 0x8003A060:
            return 0;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unsupported 80039D14 jump target %08X mode %u\n", target, mode);
            abort();
    }
}

uint32 sub_8003A084(uint32 object, uint32 mode, uint32 value, uint32 incoming_s2)
{
    uint32 velocity_y, position, velocity_x, velocity_z, z, offset, flags, target;
    uint32 first, second, difference, magnitude, path, path_x, path_z, heading;
    uint32 product_x, product_y, product_z, sum, point_x, voice, asset, table, effect;
    uint32 pitch, roll, first_index, second_index, contact_kind, explosion_source, is_far;
    sint32 height, yaw, adjustment, signed_roll, normal_x, normal_y, normal_z, impulse, duration;
    sint16 normal[4];
    sint32 point[3];
    FUNCTION_MARKER(0x8003A084, "SLUS_005.10");
    if (mode == 0)
    {
        velocity_y = r_u32(object + 144);
        position = r_u32(object + 36);
        velocity_x = r_u32(object + 140);
        w_u32(object + 144, velocity_y + 56);
        w_u32(object + 36, position + velocity_x);
        position = r_u32(object + 40);
        velocity_y = r_u32(object + 144);
        z = r_u32(object + 44);
        w_u32(object + 40, position + velocity_y);
        velocity_z = r_u32(object + 148);
        w_u32(object + 44, z + velocity_z);
        height = sub_8001D748(object, (const sint32 *)psx_addr(object + 36, 12), normal, NULL);
        offset = r_u32(object + 84);
        position = r_u32(object + 40);
        if ((sint32)((uint32)height - offset) < (sint32)position)
        {
            explosion_source = incoming_s2;
            flags = r_u32(object);
            if ((flags & 1) == 0)
                goto explode;
            target = r_u32(object + 132);
            second = r_u32(object + 36);
            first = r_u32(target + 72);
            difference = first - second;
            magnitude = (sint32)difference < 0 ? 0 - difference : difference;
            is_far = (sint32)magnitude > 0x27FFF;
            if (!is_far)
            {
                first = r_u32(target + 80);
                second = r_u32(object + 44);
                difference = first - second;
                magnitude = (sint32)difference < 0 ? 0 - difference : difference;
                is_far = (sint32)magnitude > 0x27FFF;
            }
            if (!is_far)
                goto explode;
            if (sub_8001FF0C(0x80065A18, target) == 0)
                goto explode;
            target = r_u32(object + 132);
            path = sub_80024D30(object + 36, target + 72, 0x113A0, 0, 0x8003A1EC);
            if (path != 0)
            {
                first = r_s16(path);
                second = r_s16(path + 2);
                path_x = first << 16;
                path_z = second << 16;
                sub_80045088(path);
            }
            else
            {
                target = r_u32(object + 132);
                path_x = r_u32(target + 72);
                path_z = r_u32(target + 80);
            }
            first = r_u32(object + 36);
            second = r_u32(object + 44);
            yaw = ratan2((sint32)(path_x - first), (sint32)(path_z - second));
            offset = r_u32(object + 84);
            w_u16(object + 66, yaw);
            velocity_x = r_u32(object + 140);
            w_u32(object + 40, (uint32)height - offset);
            normal_x = normal[0];
            product_x = (uint32)normal_x * velocity_x;
            normal_z = normal[2];
            velocity_z = r_u32(object + 148);
            product_z = (uint32)normal_z * velocity_z;
            sum = product_x + product_z;
            point_x = r_u32(object + 36);
            w_u32(object + 144, (uint32)((sint32)sum / 4096) - 512);
            point[0] = point_x;
            point[1] = height;
            point[2] = r_u32(object + 44);
            (void)v8_native_3FD24(point, 31);
            voice = sub_8004410C();
            asset = r_u32(object + 88);
            table = r_u32(asset + 8);
            play_positional_sound_host(voice, table, 0, point);
        }
        pitch = r_u16(object + 64);
        signed_roll = r_s16(object + 68);
        w_u16(object + 64, pitch + 136);
        adjustment = 1024 - signed_roll;
        if (adjustment < -34)
            adjustment = -34;
        else if (adjustment > 34)
            adjustment = 34;
        roll = r_u16(object + 68);
        w_u16(object + 68, roll + adjustment);
        (void)sub_8001D6E0(object);
        heading = r_u16(object + 66);
        first_index = 0x800607B4 + (heading & 0xFFF) * 4;
        normal_x = r_s16(first_index);
        heading = r_u16(object + 66);
        second_index = 0x800607B4 + (heading & 0xFFF) * 4;
        w_u32(object + 140, normal_x * 2);
        normal_z = r_s16(second_index + 2);
        w_u32(object + 148, normal_z * 2);
        return 0;
    }
    if (mode == 3)
    {
        target = r_u32(value);
        contact_kind = r_u8(target + 4);
        if (contact_kind == 2)
        {
            explosion_source = target;
            goto explode;
        }
        if (contact_kind == 3)
            return 0;
        (void)sub_8001F5A0(object, value);
        normal_x = r_s16(value + 32);
        velocity_x = r_u32(object + 140);
        product_x = velocity_x * (uint32)normal_x;
        normal_y = r_s16(value + 34);
        velocity_y = r_u32(object + 144);
        product_y = velocity_y * (uint32)normal_y;
        normal_z = r_s16(value + 36);
        velocity_z = r_u32(object + 148);
        product_z = velocity_z * (uint32)normal_z;
        sum = product_x + product_y + product_z;
        impulse = (sint32)sum / 2048;
        if (impulse >= 0)
            return 0;
        product_x = (uint32)impulse * (uint32)normal_x;
        w_u32(object + 140, velocity_x - (sint32)product_x / 4096);
        normal_y = r_s16(value + 34);
        product_y = (uint32)impulse * (uint32)normal_y;
        velocity_y = r_u32(object + 144);
        w_u32(object + 144, velocity_y - (sint32)product_y / 4096);
        normal_z = r_s16(value + 36);
        product_z = (uint32)impulse * (uint32)normal_z;
        velocity_z = r_u32(object + 148);
        w_u32(object + 148, velocity_z - (sint32)product_z / 4096);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 0, object + 36);
        return 0;
    }
    if (mode == 9)
    {
        if (r_u32(object + 132) == value)
        {
            target = r_u32(object + 128);
            w_u32(object + 132, target);
        }
    }
    else if (mode == 4)
    {
        sub_80042F5C(object + 152);
    }
    return 0;

explode:
    duration = r_s16(explosion_source + 6) < 0 ? 250 : 100;
    effect = sub_8003FDCC(object + 36, 39, duration);
    (void)sub_8001D840(effect, effect + 72, effect + 16);
    flags = r_u32(effect);
    w_u32(effect, flags | 0x10);
    (void)sub_8003FD24(object + 36, 0);
    (void)sub_8003FEA8(object + 36, 0x080000FF);
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    sub_8004483C(voice, table, 57, object + 36);
    (void)sub_800205F8(object);
    return 0xFFFFFFFF;
}
