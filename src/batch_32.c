#include "batch.h"
#include <stdlib.h>

static void wildwest_copy_four(uint32 destination, uint32 source)
{
    uint32 a = r_u32(source);
    uint32 b = r_u32(source + 4);
    uint32 c = r_u32(source + 8);
    uint32 d = r_u32(source + 12);
    w_u32(destination, a);
    w_u32(destination + 4, b);
    w_u32(destination + 8, c);
    w_u32(destination + 12, d);
}

uint32 sub_801009A8(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x000009A8, "WILDWEST.DLL");
    if (mode >= 7)
        return 0;
    target = r_u32(module + 0x140 + mode * 4);
    switch (target - module)
    {
        case 0x9EC:
            if (sub_8010072C(object) != 0)
            {
                uint32 curve = r_u32(object + 164);
                if (curve != 0 && (r_u16(curve + 12) & 0x100) != 0)
                {
                    uint32 voice = sub_8004410C();
                    uint32 asset = r_u32(object + 88);
                    sub_800447E8(voice, r_u32(asset + 8), 6, object + 36);
                }
            }
            if (r_s8(object + 8) < 0)
            {
                uint32 phase = r_u8(object + 9);
                uint32 tick = r_u32(0x80065310);
                if (((tick - phase) & 3) == 0)
                {
                    uint32 particle = sub_8001AC44(r_u32(0x800737D8), 33, 128, 8);
                    uint32 flags = r_u32(particle);
                    uint32 x;
                    uint32 y;
                    uint32 z;
                    tick = r_u32(0x80065310);
                    w_u32(particle, flags | 0x4B4);
                    x = r_u32(object + 36);
                    y = r_u32(object + 40);
                    z = r_u32(object + 44);
                    w_u32(particle + 72, x);
                    w_u32(particle + 76, y);
                    w_u32(particle + 80, z);
                    w_u16(particle + 68, tick * 96);
                    w_u32(particle + 100, module + 0x950);
                    sub_8002036C(particle, object);
                }
            }
            else if (value != 0)
            {
                uint32 volume = sub_800449BC(object + 36);
                sub_80044574(r_s8(object + 5), volume, volume);
            }
            return 0;
        case 0xB04:
        {
            uint32 other = r_u32(value);
            uint32 kind = r_u8(other + 4);
            if (kind == 7)
            {
                sint32 product;
                sint16 direction;
                uint32 speed;
                uint32 flags;
                uint32 timer_result;
                sint32 voice;
                if (r_s8(object + 8) < 0)
                    return 0;
                if (sub_80022320(object, r_u16(other + 12)) == 0)
                    return 0;
                direction = r_s16(object + 20);
                speed = r_u32(object + 168);
                product = direction * speed;
                flags = r_u32(object);
                w_u32(object + 164, 0);
                w_u8(object + 8, 0xFF);
                w_u32(object, flags & 0xFFFFFEFF);
                w_u32(object + 128, product / 32);
                w_u32(object + 132, 0);
                direction = r_s16(object + 32);
                speed = r_u32(object + 168);
                product = direction * speed;
                w_u32(object + 136, product / 32);
                sub_80020890(object, 300);
                voice = r_s8(object + 5);
                w_u32(object + 148, 30000);
                sub_800441C8(voice, 30000);
                w_u8(object + 5, 0);
                timer_result = sub_80020890(object, 300);
                sub_8002002C(0x80065A18, 9, object, timer_result);
            }
            else if (kind == 2)
            {
                V8_CONTACT contact = {0};
                sint16 rotated[3];
                sint32 relative[3];
                sint32 impulse[3];
                sint32 world[3];
                sint32 product;
                sint16 direction;
                uint32 speed;
                sint32 impact;
                sint32 combined;
                sint64 scale;
                uint32 voice;
                v8_native_1F974(object, value, &contact);
                rotated[0] = contact.world_normal.vx;
                rotated[1] = contact.world_normal.vy;
                rotated[2] = contact.world_normal.vz;
                v8_native_434F8(object + 16, rotated);
                if (rotated[2] < 2049)
                    return 0;
                direction = r_s16(object + 20);
                speed = r_u32(object + 168);
                product = direction * speed;
                relative[0] = r_u32(other + 128) - product / 32;
                relative[1] = r_s32(other + 132);
                direction = r_s16(object + 32);
                speed = r_u32(object + 168);
                product = direction * speed;
                relative[2] = r_u32(other + 136) - product / 32;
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
            else
            {
                uint32 callback = r_u32(other + 100);
                if (callback != 0)
                    v8_native_terrain_call3(callback, other, 8, 1000);
            }
        }
            return 0;
        case 0xE80:
            if (r_s8(object + 8) < 0)
            {
                sub_8003FC50(object);
                sub_800205F8(object);
            }
            else
            {
                uint32 result;
                w_u8(object + 8, 0xFF);
                result = sub_8003FC50(object);
                sub_800441C8(r_s8(object + 5), result);
                w_u8(object + 5, 0);
                sub_80020890(object, 300);
            }
            return 0xFFFFFFFF;
        case 0xED8:
            return 180;
        case 0xEE0:
        {
            uint32 descriptor;
            uint32 effect;
            uint32 voice;
            uint32 asset;
            sub_80100688(object);
            descriptor = sub_8001B038(object, 0x8000);
            if (descriptor == 0)
                return 0;
            effect = sub_800407B4(r_u32(0x800737D8), 6, module + 0x130);
            sub_8001B2FC(object, descriptor, effect);
            sub_80020744(effect);
            if ((r_u32(object) & 4) == 0)
                sub_800207C4(effect);
            voice = sub_8004410C();
            asset = r_u32(object + 88);
            w_u8(object + 5, voice);
            sub_800443C8((sint8)voice, r_u32(asset + 8), 0, 0, voice << 24);
        }
            return 0;
        case 0xF7C:
            sub_800441C8(r_s8(object + 5), target);
            return 0;
        case 0xF88:
            return 0;
        default:
            abort();
    }
}

uint32 sub_8010129C(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x0000129C, "WILDWEST.DLL");
    if (mode >= 7)
        return 0;
    target = r_u32(module + 0x1E8 + mode * 4);
    switch (target - module)
    {
        case 0x12E8:
        {
            uint32 angle;
            uint32 table;
            sint32 component;
            uint32 x;
            uint32 z;
            sint32 height;
            uint32 yaw;
            uint32 child;
            uint32 phase;
            uint32 tick;
            if (r_s16(object + 132) < 0)
            {
                uint32 random = sub_80017160();
                sint32 scaled = random * 3;
                uint32 other = sub_8001FFD4(0x80065A50, (scaled >> 15) - 25);
                sub_80042EF0(object + 132, object + 72, other + 72, -1, 0);
            }
            angle = sub_800430A0(object, object + 132, 0x10000);
            table = 0x800607B4 + (angle & 4095) * 4;
            component = r_s16(table);
            x = r_u32(object + 72) + component * 1525 / 4096;
            w_u32(object + 72, x);
            component = r_s16(table + 2);
            z = r_u32(object + 80) + component * 1525 / 4096;
            w_u32(object + 80, z);
            height = sub_80025400(x, z);
            yaw = r_u16(object + 66);
            child = r_u32(object + 56);
            w_u32(object + 76, height);
            w_u16(object + 66, yaw + 68);
            w_u16(child + 66, r_u16(child + 66) + 68);
            phase = r_u8(object + 9);
            tick = r_u32(0x80065310);
            if (((tick - phase) & 15) == 0)
            {
                uint32 particle = sub_8001AC44(r_u32(object + 88), 698, 128, 8);
                uint32 random;
                sint32 offset;
                uint32 position;
                w_u8(particle + 4, 1);
                w_u32(particle, 52);
                random = sub_80017160();
                position = r_u32(object + 72);
                offset = (sint32)(random * 20480) >> 15;
                w_u32(particle + 72, position + offset - 10240);
                position = r_u32(object + 76);
                w_u32(particle + 76, position);
                random = sub_80017160();
                position = r_u32(object + 80);
                offset = (sint32)(random * 20480) >> 15;
                w_u32(particle + 80, position + offset - 10240);
                w_u32(particle + 100, 0x8003E80C);
                sub_8002036C(particle, object);
            }
            else if ((sub_80017160() & 31) == 0)
            {
                uint32 random = sub_80017160();
                uint32 kind = (random & 1) != 0 ? 696 : 697;
                uint32 particle = sub_8001AC44(r_u32(object + 88), kind, 148, 0);
                uint32 elevation;
                uint32 direction;
                uint32 identity;
                uint32 i;
                random = sub_80017160();
                elevation = ((sint32)(random << 8) >> 15) + 256;
                random = sub_80017160();
                direction = 0x800607B4 + (random & 4095) * 4;
                component = r_s16(direction);
                w_u32(particle + 136, component * 4577 / 4096);
                component = r_s16(0x800607B4 + (elevation & 4095) * 4);
                w_u32(particle + 140, -component * 4577 / 4096);
                component = r_s16(direction + 2);
                w_u32(particle + 144, component * 4577 / 4096);
                random = sub_80017160();
                w_u16(particle + 128, random & 255);
                random = sub_80017160();
                w_u16(particle + 130, random & 255);
                random = sub_80017160();
                w_u16(particle + 132, random & 255);
                identity = r_u16(object + 6);
                w_u8(particle + 4, 1);
                w_u32(particle, 128);
                w_u32(particle + 100, 0x8003EAB0);
                w_u16(particle + 6, identity);
                for (i = 0; i < 32; i += 16)
                    wildwest_copy_four(particle + 16 + i, object + 16 + i);
                w_u8(particle + 135, 2);
                sub_8001DC1C(particle);
                sub_800202F4(particle);
            }
            if (value != 0)
            {
                uint32 volume = sub_800449BC(object + 72);
                sint32 voice;
                if (volume != 0)
                {
                    voice = r_s8(object + 5);
                    if (voice != 0)
                    {
                        sub_80044574(voice, volume, volume);
                    }
                    else
                    {
                        uint32 allocated = sub_8004410C();
                        uint32 asset = r_u32(object + 88);
                        w_u8(object + 5, allocated);
                        sub_800443C8((sint8)allocated, r_u32(asset + 8), 4, volume, allocated << 24);
                    }
                }
                else
                {
                    voice = r_s8(object + 5);
                    if (voice != 0)
                    {
                        sub_800441C8(voice, volume);
                        w_u8(object + 5, 0);
                    }
                }
                sub_8001D708(object);
                sub_8001D708(r_u32(object + 56));
            }
        }
            return 0;
        case 0x1704:
        {
            uint32 other = r_u32(value);
            if (r_u8(other + 4) == 2)
            {
                uint32 angular = r_u32(other + 148);
                w_u32(other + 132, -195200);
                w_u32(other + 148, angular + 4000);
            }
        }
            return 0;
        case 0x1738:
            return 148;
        case 0x1740:
        {
            uint32 flags = r_u32(object);
            w_u8(object + 4, 3);
            w_u16(object + 132, 0xFFFF);
            w_u32(object, flags | 0x80);
        }
            return 0;
        case 0x1760:
            sub_80042F5C(object + 132);
            return 0;
        case 0x1768:
            return 0;
        default:
            abort();
    }
}
