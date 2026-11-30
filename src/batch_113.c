#include "batch.h"
#include "game_diagnostics.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 homing_particle_dispatch(uint32 object, uint32 value, uint32 incoming_s1, uint32 target)
{
    uint32 position_x, position_y, position_z, velocity, height_word, clearance, limit;
    uint32 yaw, pitch, volume, first, second, difference, sum, timer, child, flags, random;
    uint32 count, asset, table, voice, component, hit_point[3];
    sint32 bounded, current_y;
    sint8 channel;
    switch (target)
    {
        case 0x80037388:
            position_x = r_u32(object + 72);
            velocity = r_u32(object + 136);
            w_u32(object + 72, position_x + velocity);
            position_y = r_u32(object + 76);
            velocity = r_u32(object + 140);
            position_z = r_u32(object + 80);
            w_u32(object + 76, position_y + velocity);
            velocity = r_u32(object + 144);
            w_u32(object + 80, position_z + velocity);
            position_x = r_u32(object + 72);
            position_z = r_u32(object + 80);
            height_word = sub_80025400(position_x, position_z);
            clearance = r_u32(object + 84);
            current_y = r_s32(object + 76);
            limit = height_word - clearance;
            if ((sint32)limit < current_y)
                w_u32(object + 76, limit);
            yaw = r_u16(object + 66);
            pitch = r_u16(object + 64);
            w_u16(object + 66, yaw + 136);
            w_u16(object + 64, pitch + 91);
            if (value != 0)
            {
                (void)sub_8001D708(object);
                volume = sub_800446DC(object + 36);
                channel = r_s8(object + 5);
                (void)sub_80044574(channel, volume, volume);
            }
            target = r_u32(object + 132);
            first = r_u32(target + 72);
            second = r_u32(object + 72);
            difference = first - second;
            velocity = r_u32(object + 136);
            sum = velocity + (sint32)difference / 256;
            bounded = (sint32)sum;
            if (bounded < -5035)
                bounded = -5035;
            else if (bounded > 5035)
                bounded = 5035;
            target = r_u32(object + 132);
            w_u32(object + 136, bounded);
            first = r_u32(target + 76);
            second = r_u32(object + 76);
            difference = first - second;
            velocity = r_u32(object + 140);
            sum = velocity + (sint32)difference / 256;
            bounded = (sint32)sum;
            if (bounded < -5035)
                bounded = -5035;
            else if (bounded > 5035)
                bounded = 5035;
            target = r_u32(object + 132);
            w_u32(object + 140, bounded);
            first = r_u32(target + 80);
            second = r_u32(object + 80);
            difference = first - second;
            velocity = r_u32(object + 144);
            sum = velocity + (sint32)difference / 256;
            bounded = (sint32)sum;
            if (bounded < -5035)
                bounded = -5035;
            else if (bounded > 5035)
                bounded = 5035;
            timer = r_u16(object + 150);
            w_u32(object + 144, bounded);
            timer -= 1;
            w_u16(object + 150, timer);
            if ((timer & 0xFFFF) != 0)
                return 0;
            child = r_u32(object + 56);
            if (child != 0)
            {
                (void)sub_8001D564(child);
                first = r_u32(child + 72);
                second = r_u32(object + 72);
                w_u32(child + 72, first + second);
                first = r_u32(child + 76);
                second = r_u32(object + 76);
                position_z = r_u32(child + 80);
                w_u32(child + 76, first + second);
                second = r_u32(object + 80);
                w_u32(child + 80, position_z + second);
                flags = r_u32(child);
                w_u32(child + 100, 0x800372B0);
                w_u32(child, flags | 0x84);
                random = sub_80017160();
                w_u32(child + 136, (random >> 5) - 512);
                random = sub_80017160();
                w_u32(child + 140, 0 - ((random >> 5) + 1024));
                random = sub_80017160();
                w_u32(child + 144, (random >> 5) - 512);
                w_u8(child + 134, 240);
                (void)sub_8002036C(child, incoming_s1);
                w_u16(object + 150, 15);
                return 0;
            }
            channel = r_s8(object + 5);
            (void)sub_800441C8(channel, 0);
            (void)sub_800205F8(object);
            return 0xFFFFFFFF;
        case 0x80037798:
            for (count = 0; count < 16; ++count)
            {
                asset = r_u32(object + 88);
                child = sub_8001AC44(asset, 58, 148, 8);
                random = sub_80017160();
                w_u32(child + 72, random * 2 - 32768);
                random = sub_80017160();
                w_u32(child + 76, random * 2 - 32768);
                random = sub_80017160();
                w_u32(child + 80, random * 2 - 32768);
                position_x = r_u32(child + 72);
                position_y = r_u32(child + 76);
                position_z = r_u32(child + 80);
                w_u32(child + 36, position_x);
                w_u32(child + 40, position_y);
                w_u32(child + 44, position_z);
                w_u32(child, 0x410);
                random = sub_80017160();
                w_u8(child + 134, ((random * 8) >> 15) + 24);
                (void)sub_8001D4F0(object, child);
            }
            w_u32(object + 92, 0x80010588);
            w_u32(object + 84, 0x8000);
            channel = sub_8004410C();
            asset = r_u32(object + 88);
            w_u8(object + 5, channel);
            table = r_u32(asset + 8);
            (void)sub_800447E8(channel, table, 0, object + 72);
            count = r_u32(0x80065A5C);
            w_u32(0x80065A5C, count + 1);
            return 0;
        case 0x80037624:
            (void)sub_8001F5A0(object, value);
            v8_native_43408(object + 16, value + 20, hit_point);
            (void)v8_native_3FD24((const sint32 *)hit_point, 23);
            component = r_u16(value + 32);
            velocity = r_u32(object + 136);
            w_u32(object + 136, velocity + (sint16)component / 2);
            component = r_u16(value + 34);
            velocity = r_u32(object + 140);
            w_u32(object + 140, velocity + (sint16)component / 2);
            component = r_u16(value + 36);
            velocity = r_u32(object + 144);
            w_u32(object + 144, velocity + (sint16)component / 2);
            target = r_u32(value);
            if (r_u8(target + 4) != 2)
                return 0;
            w_u32(target + 128, r_s32(target + 128) >> 2);
            height_word = sub_8001D748(target, (const sint32 *)psx_addr(target + 72, 12), NULL, NULL);
            current_y = r_s32(target + 40);
            limit = height_word - 61440;
            if ((sint32)limit < current_y)
                w_u32(target + 132, 0xFFFA0A80);
            w_u32(target + 136, r_s32(target + 136) >> 2);
            voice = sub_8004410C();
            table = r_u32(0x800658FC);
            (void)sub_800447E8(voice, table, 62, object + 72);
            current_y = r_s16(target + 6);
            if (current_y < 0)
                (void)sub_80012050(~current_y, 8);
            flags = r_u32(object);
            if ((flags & 0x10000) != 0)
                return 0;
            w_u32(object, flags | 0x10000);
            w_u16(object + 150, 240);
            return 0;
        case 0x8003789C:
            count = r_u32(0x80065A5C);
            w_u32(0x80065A5C, count - 1);
            return 0;
        case 0x8003777C:
            target = r_u32(object + 132);
            if (target == value)
            {
                target = r_u32(object + 128);
                w_u32(object + 132, target);
            }
            return 0;
        case 0x800378AC:
            return 0;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unknown 3733C dispatch target %08X\n", target);
            abort();
    }
}

uint32 sub_8003733C(uint32 object, uint32 mode, uint32 value, uint32 incoming_s1)
{
    uint32 target;
    FUNCTION_MARKER(0x8003733C, "SLUS_005.10");
    if (mode >= 10u)
        return 0u;
    target = r_u32(0x80010840u + (mode << 2));
    return homing_particle_dispatch(object, value, incoming_s1, target);
}

uint32 v8_native_homing_particle_callback(uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    if (mode >= 10u)
        return 0u;
    target = r_u32(0x80010840u + (mode << 2));
    if (target == 0x80037388u)
    {
        V8_DEBUG_FPRINTF(stderr, "V8: homing particle requires entry S1, mode %u\n", mode);
        abort();
    }
    /* the selected branches never observe the entry carrier */
    return homing_particle_dispatch(object, value, 0u, target);
}
