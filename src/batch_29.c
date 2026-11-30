#include "batch.h"
#include <stdlib.h>

static sint32 secret_turn_velocity(uint32 object)
{
    sint32 x = r_s16(object + 20) * 3051 / 4096;
    sint32 z = r_s16(object + 32) * 3051 / 4096;
    sint32 yaw;
    w_u32(object + 128, x);
    yaw = r_s16(object + 66);
    w_u32(object + 136, z);
    return yaw;
}

static void secret_route_state(uint32 module, uint32 object)
{
    sint8 selector = r_u8(object + 8) - 1;
    uint32 target;
    if ((uint32)selector >= 10)
        return;
    target = r_u32(module + 0x148 + selector * 4);
    switch (target - module)
    {
        case 0x1D2C:
        {
            sint32 ground = sub_80025400(r_u32(object + 72), r_u32(object + 80));
            uint32 speed_bits = r_u32(object + 140);
            sint32 speed;
            sint32 x;
            sint32 z;
            sint16 direction;
            uint32 current_speed;
            uint32 position_x;
            w_u32(object + 76, ground);
            speed = speed_bits + 101;
            if (speed >= 3051)
                speed = 3051;
            x = r_s16(object + 20) * (uint32)speed;
            w_u32(object + 140, speed);
            direction = r_s16(object + 32);
            current_speed = r_u32(object + 140);
            z = (uint32)direction * current_speed;
            w_u32(object + 128, x / 4096);
            position_x = r_u32(object + 72);
            w_u32(object + 136, z / 4096);
            if ((sint32)position_x <= 0x480FFFF)
                w_u8(object + 8, 2);
        }
            return;
        case 0x1DC4:
            w_u16(object + 66, r_u16(object + 66) - 8);
            sub_8001D708(object);
            if (secret_turn_velocity(object) < 2049)
                w_u8(object + 8, 3);
            return;
        case 0x1E64:
            if (r_s32(object + 80) <= 0x4F5CB28)
                w_u8(object + 8, 4);
            return;
        case 0x1E84:
            w_u16(object + 66, r_u16(object + 66) + 8);
            sub_8001D708(object);
            if (secret_turn_velocity(object) >= 3072)
                w_u8(object + 8, 5);
            return;
        case 0x1F24:
            if (r_s32(object + 72) <= 0x435FFFF)
                w_u8(object + 8, 6);
            return;
        case 0x1F44:
        {
            uint32 speed = r_u32(object + 140);
            sint16 direction = r_s16(object + 20);
            sint32 product;
            sint32 current;
            speed -= 101;
            product = (uint32)direction * speed;
            w_u32(object + 140, speed);
            current = r_s32(object + 140);
            w_u32(object + 128, product / 4096);
            if (current < 0)
                w_u8(object + 8, 7);
        }
            return;
        case 0x1F80:
            w_u16(object + 66, r_u16(object + 66) - 8);
            sub_8001D708(object);
            if (r_s16(object + 66) < 1025)
            {
                sub_80020890(object, 180);
                w_u8(object + 8, 8);
            }
            return;
        case 0x1FBC:
        {
            uint32 velocity = r_u32(object + 128);
            if ((sint32)velocity < 22888)
                w_u32(object + 128, velocity + 64);
            if (r_s32(object + 72) > 0x46A0000)
                w_u8(object + 8, 10);
        }
            return;
        case 0x1FF0:
        {
            uint32 roll = r_u16(object + 68);
            uint32 yaw = r_u16(object + 66);
            sint16 pitch = r_s16(object + 64);
            uint32 next_pitch;
            sint32 x;
            sint32 y;
            sint32 z;
            sint16 direction;
            sint16 current_roll;
            w_u16(object + 68, roll + 1);
            w_u16(object + 66, yaw + 1);
            next_pitch = r_u16(object + 64) + 1;
            if (pitch < 227)
                w_u16(object + 64, next_pitch);
            sub_8001D708(object);
            x = r_s16(object + 20) * 22888 / 4096;
            direction = r_s16(object + 26);
            w_u32(object + 128, x);
            y = direction * 22888 / 4096;
            direction = r_s16(object + 32);
            w_u32(object + 132, y);
            z = direction * 22888 / 4096;
            current_roll = r_s16(object + 68);
            w_u32(object + 136, z);
            if (current_roll >= 342)
            {
                sub_8004445C(r_s8(object + 5), r_u32(0x800658FC), 55);
                sub_800205F8(object);
                w_u32(module + 0x2BCC, 0);
                sub_8002185C(9, 1000);
            }
        }
            return;
        case 0x211C:
            return;
        default:
            abort();
    }
}

uint32 sub_80101C58(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x00001C58, "SCRTBASE.DLL");
    if (mode >= 10)
        return 0;
    target = r_u32(module + 0x120 + mode * 4);
    switch (target - module)
    {
        case 0x1C9C:
        {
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
            secret_route_state(module, object);
            if (value != 0)
            {
                uint32 volume = sub_800446DC(object + 72);
                sub_80044574(r_s8(object + 5), volume, volume);
            }
        }
            return 0;
        case 0x2140:
            if (r_s8(object + 8) == 8)
            {
                uint32 voice = sub_8004410C();
                uint32 descriptor;
                uint32 model;
                sub_8004445C(voice, r_u32(0x800658FC), 55);
                sub_8003FEA8(object + 72, 0x08FF0000);
                sub_800204DC(sub_8001D564(r_u32(object + 56)));
                descriptor = sub_8001B038(object, 0x8000);
                model = sub_8001AC44(r_u32(object + 88), 104, 128, 8);
                sub_8001B2FC(object, descriptor, model);
                w_u8(object + 8, 9);
            }
            return 0;
        case 0x21CC:
        {
            uint32 other = r_u32(value);
            V8_CONTACT contact = {0};
            sint16 rotated[3];
            sint32 relative[3];
            sint32 impulse[3];
            sint32 world[3];
            sint32 impact;
            sint32 combined;
            sint64 scale;
            uint32 i;
            uint32 voice;
            if (r_u8(other + 4) != 2)
                return 0;
            if (r_u32(value + 12) != object)
            {
                sub_8002C3AC(other);
                return 0;
            }
            v8_native_1F974(object, value, &contact);
            rotated[0] = contact.world_normal.vx;
            rotated[1] = contact.world_normal.vy;
            rotated[2] = contact.world_normal.vz;
            v8_native_434F8(object + 16, rotated);
            if (rotated[2] < 2049)
                return 0;
            for (i = 0; i < 3; ++i)
            {
                uint32 velocity = r_u32(object + 128 + i * 4);
                relative[i] = r_u32(other + 128 + i * 4) - (velocity << 7);
            }
            impact = v8_native_17240_host(relative, &contact.world_normal) >> 11;
            if (impact >= 0)
                return 0;
            combined = (uint32)impact + (uint32)contact.depth;
            scale = -(sint64)combined;
            impulse[0] = ((sint64)contact.local_normal.vx * scale) >> 12;
            impulse[1] = ((sint64)contact.local_normal.vy * scale) >> 12;
            impulse[2] = ((sint64)contact.local_normal.vz * scale) >> 12;
            v8_native_17594_point(other, impulse, contact.point);
            apply_vehicle_damage_at_host_point(other, (impact + 0x1FFF) >> 13, contact.point, 1);
            v8_native_transform_long(other + 16, 0, contact.point, (uint32 *)world);
            voice = sub_8004410C();
            v8_native_447E8(voice, r_u32(0x800658FC), 5, world);
            v8_native_40234(world, 0);
        }
            return 0;
        case 0x2440:
        {
            uint32 node;
            uint32 previous;
            uint32 next;
            uint32 tail;
            uint32 voice;
            uint32 asset;
            uint32 identity;
            uint32 descriptor;
            uint32 model;
            uint32 flags;
            if (value != (uint32)r_s16(object + 6) && (value != 1000 || (r_u32(object) & 0x10000) == 0))
                return 0;
            if (r_u32(module + 0x2BCC) != 0)
            {
                w_u32(object, r_u32(object) | 0x10000);
                return 0;
            }
            node = sub_800217E0(object);
            previous = r_u32(node + 4);
            next = r_u32(node);
            w_u32(next + 4, previous);
            w_u32(previous, next);
            tail = r_u32(0x80065A20);
            w_u32(0x80065A20, node);
            w_u32(tail, node);
            w_u32(node + 4, tail);
            w_u32(node, 0x80065A1C);
            voice = sub_8004410C();
            asset = r_u32(object + 88);
            w_u8(object + 5, voice);
            sub_800443C8((sint8)voice, r_u32(asset + 8), 4, 0, voice << 24);
            identity = sub_8001FD9C(r_s16(object + 6));
            sub_80024718(psx_addr(identity + 12, sizeof(PSX_RECT)), 0x8F80);
            flags = r_u32(object);
            w_u8(object + 8, 1);
            w_u32(object, flags | 0x100);
            descriptor = sub_8001B038(object, 0x8000);
            model = sub_8001AC44(r_u32(object + 88), 102, 128, 8);
            sub_8001B2FC(object, descriptor, model);
            w_u32(object, r_u32(object) | 0x800);
            sub_80020744(object);
            sub_800207C4(object);
            w_u32(module + 0x2BCC, 1);
        }
            return 0;
        case 0x257C:
            return 168;
        case 0x2584:
        {
            uint32 flags;
            uint32 asset;
            uint32 model;
            w_u16(object + 156, 64);
            w_u16(object + 158, 64);
            w_u16(object + 160, 64);
            flags = r_u32(object);
            asset = r_u32(object + 88);
            w_u32(object, flags | 8);
            model = sub_8001BDA0(asset, 65, object);
            sub_8003E564(object, model);
        }
            return 0;
        case 0x25C4:
            sub_800441C8(r_s8(object + 5), target);
            return 0;
        case 0x25D0:
            return 0;
        default:
            abort();
    }
}
