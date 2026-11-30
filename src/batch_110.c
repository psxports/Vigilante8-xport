#include "batch.h"
#include "game_diagnostics.h"
#include <stdio.h>
#include <stdlib.h>

uint32 sub_800359C0(uint32 object, uint32 mode, uint32 contact)
{
    uint32 first, second, position_x, position_y, position_z, timer, asset, kind;
    uint32 created, descriptor, owner_kind, lifetime, remaining, words[4], group, index;
    uint32 flags, voice, table, target, random, slot;
    sint32 player, impulse[3];
    FUNCTION_MARKER(0x800359C0, "SLUS_005.10");
    if (mode == 0)
    {
        first = r_u32(object + 36);
        second = r_u32(object + 136);
        w_u32(object + 36, first + second);
        first = r_u32(object + 40);
        second = r_u32(object + 140);
        position_z = r_u32(object + 44);
        w_u32(object + 40, first + second);
        second = r_u32(object + 144);
        w_u32(object + 44, position_z + second);
        position_x = r_u32(object + 36);
        position_y = r_u32(object + 40);
        position_z = r_u32(object + 44);
        w_u32(object + 72, position_x);
        w_u32(object + 76, position_y);
        w_u32(object + 80, position_z);
        timer = r_u16(object + 150) - 1;
        w_u16(object + 150, timer);
        if ((timer & 0xFFFF) != 0)
            return 0;
        if (r_s16(object + 148) == 0)
            return 0;
        asset = r_u32(object + 88);
        kind = r_u16(object + 10);
        created = sub_8001AC44(asset, kind, 152, 8);
        descriptor = sub_8001B038(object, 0x8000);
        owner_kind = r_u16(object + 6);
        w_u8(created + 4, 7);
        w_u32(created, 0x01800084);
        w_u16(created + 6, owner_kind);
        lifetime = r_u16(object + 12);
        w_u32(created + 100, 0x800359C0);
        w_u16(created + 12, lifetime);
        (void)sub_8002036C(created, descriptor);
        remaining = r_u16(object + 148);
        w_u16(created + 150, 3);
        w_u16(created + 148, remaining - 1);
        words[0] = r_u32(object + 136);
        words[1] = r_u32(object + 140);
        words[2] = r_u32(object + 144);
        w_u32(created + 136, words[0]);
        w_u32(created + 140, words[1]);
        w_u32(created + 144, words[2]);
        first = r_u32(object + 128);
        w_u32(created + 128, first);
        for (group = 0; group < 2; ++group)
        {
            for (index = 0; index < 4; ++index)
                words[index] = r_u32(object + 16 + group * 16 + index * 4);
            for (index = 0; index < 4; ++index)
                w_u32(created + 16 + group * 16 + index * 4, words[index]);
        }
        (void)sub_80043408(object + 16, descriptor + 4, created + 36);
        return 0;
    }
    if (mode == 3)
    {
        (void)sub_80040234(object + 72);
        flags = r_u32(object);
        w_u32(object, flags | 0x20);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        (void)sub_8004483C(voice, table, 65, object + 36);
        (void)sub_8003FEA8(object + 36, 0x08C0C000);
        target = r_u32(contact);
        if (r_u8(target + 4) != 2)
            return 0;
        player = r_s16(target + 6);
        if (player < 0)
            (void)sub_80012050(~player, 20);
        random = sub_80017160();
        if ((random * 10 >> 15) != 0)
            return 0;
        for (slot = 0; slot < 3; ++slot)
        {
            if (r_u16(target + 284 + slot * 2) != 0)
            {
                random = sub_80017160();
                impulse[0] = ((random * 3051) >> 15) - 1525;
                impulse[1] = -4577;
                random = sub_80017160();
                impulse[2] = ((random * 3051) >> 15) - 1525;
                (void)sub_8003CEE0(0x80000 << slot, target + 36, impulse, impulse[2]);
                w_u16(target + 284 + slot * 2, 0);
            }
        }
        return 0;
    }
    if (mode == 5)
    {
        (void)sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_80035CF8(uint32 weapon, uint32 mode, uint32 owner)
{
    uint32 target, child, matrix, first, second, angle, effect, created, flags;
    uint32 asset, table, voice, value, ammunition, distance;
    sint32 relative[3], yaw, pitch;
    FUNCTION_MARKER(0x80035CF8, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x80010740 + (mode << 2));
    switch (target)
    {
        case 0x80035D40:
            if (sub_8003C538(weapon, owner) == 0)
                return 0;
            if (r_u32(owner + 228) == 0)
                return 0;
            child = r_u32(weapon + 56);
            matrix = sub_8001D624(weapon);
            target = r_u32(owner + 228);
            first = r_u32(matrix + 20);
            second = r_u32(target + 72);
            relative[0] = second - first;
            first = r_u32(target + 76);
            second = r_u32(matrix + 24);
            relative[1] = first - second;
            first = r_u32(target + 80);
            second = r_u32(matrix + 28);
            relative[2] = first - second;
            inverse_rotate_host_vector(matrix, relative, relative);
            angle = ratan2(relative[0], relative[2]);
            yaw = (sint32)(angle << 20) >> 20;
            angle = ratan2(relative[1], relative[2]);
            angle = 0 - angle;
            pitch = (sint32)(angle << 20) >> 20;
            if (pitch < -128)
                pitch = -128;
            else if (pitch > 256)
                pitch = 256;
            w_u16(child + 66, yaw);
            w_u16(child + 64, pitch);
            (void)sub_8001D708(child);
            return 0;
        case 0x80036040:
            flags = r_u32(weapon);
            w_u16(weapon + 12, 12);
            w_u8(weapon + 8, 6);
            w_u32(weapon, flags | 0x4000);
            return 0;
        case 0x80035F60:
            flags = r_u32(weapon);
            if ((flags & 0x20000) == 0)
            {
                w_u32(weapon, flags | 0x20000);
                voice = sub_8004410C();
                asset = r_u32(weapon + 88);
                table = r_u32(asset + 8);
                (void)sub_8004445C(voice, table, 1);
            }
            if (r_u16(weapon + 12) == 0)
                (void)sub_8002CB7C(weapon);
            return 0;
        case 0x80036004:
            voice = sub_8004410C();
            matrix = sub_8001D624(weapon);
            table = r_u32(0x800658FC);
            (void)sub_8004483C(voice, table, 43, matrix + 20);
            flags = r_u32(weapon);
            w_u32(weapon, flags & 0xFFFDFFFF);
            return 0;
        case 0x80035E34:
            asset = r_u32(weapon + 88);
            effect = sub_8001AC44(asset, 60, 128, 8);
            child = r_u32(weapon + 56);
            created = sub_80031300(owner, child, 58, 152, effect);
            w_u16(created + 12, 50);
            w_u32(created + 100, 0x800359C0);
            w_u16(created + 150, 2);
            w_u32(created, 0x01800084);
            w_u16(created + 148, 8);
            value = r_u32(owner + 128) << 5;
            w_u32(created + 136, (sint32)value >> 12);
            value = r_u32(owner + 132) << 5;
            w_u32(created + 140, (sint32)value >> 12);
            value = r_u32(owner + 136) << 5;
            w_u32(created + 144, (sint32)value >> 12);
            (void)sub_800202F4(created);
            w_u32(effect, 16);
            w_u32(effect + 100, 0x8003E80C);
            if ((r_u32(owner) & 4) == 0)
                (void)sub_800207C4(effect);
            voice = sub_8004410C();
            asset = r_u32(weapon + 88);
            table = r_u32(asset + 8);
            (void)sub_8004483C(voice, table, 0, created + 36);
            (void)sub_80020890(weapon, 25);
            ammunition = r_u16(weapon + 12) - 1;
            w_u16(weapon + 12, ammunition);
            return r_s16(owner + 6) < 0 ? 30 : 180;
        case 0x80035FB4:
            if (r_u32(0x80065A5C) != 0)
                return 0;
            if (r_s32(owner + 140) >= 4577)
                return 0;
            target = r_u32(owner + 228);
            distance = sub_80016AAC(owner + 72, target + 72);
            return (sint32)distance <= 0x12BFFF;
        case 0x80035E2C:
            return 6;
        case 0x80035FFC:
            return 0x801F;
        case 0x8003605C:
            return 0;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unknown 35CF8 dispatch target %08X\n", target);
            abort();
    }
}
