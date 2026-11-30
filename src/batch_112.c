#include "batch.h"
#include "game_diagnostics.h"
#include <stdio.h>
#include <stdlib.h>

uint32 sub_80036AD8(uint32 object, uint32 mode, uint32 contact)
{
    uint32 position_x, position_y, position_z, velocity, timer, effect, random;
    uint32 voice, table, target, flags, slot, selected, matrix;
    sint32 ground, impulse[3], player;
    FUNCTION_MARKER(0x80036AD8, "SLUS_005.10");
    if (mode == 0)
    {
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
        position_y = r_u32(object + 76);
        position_z = r_u32(object + 80);
        w_u32(object + 36, position_x);
        w_u32(object + 40, position_y);
        w_u32(object + 44, position_z);
        timer = r_u16(object + 148) - 1;
        w_u16(object + 148, timer);
        if ((timer & 0xFFFF) != 0xFFFF)
        {
            position_x = r_u32(object + 72);
            position_z = r_u32(object + 80);
            ground = sub_80025400(position_x, position_z);
            if (ground >= r_s32(object + 76))
                return 0;
        }
        effect = sub_8003FD24(object + 72, 16);
        random = sub_80017160();
        w_u16(effect + 68, random);
        (void)sub_8001D708(effect);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        (void)sub_8004483C(voice, table, 57, object + 72);
        (void)sub_80020620(object, 1);
        return 0;
    }
    if (mode != 3)
        return 0;
    target = r_u32(contact);
    if (r_u8(target + 4) == 3)
        return 0xFFFFFFFF;
    effect = sub_8003FD24(object + 72, 16);
    flags = r_u32(effect);
    w_u32(effect, flags | 0x400);
    random = sub_80017160();
    w_u16(effect + 68, random);
    (void)sub_8001D708(effect);
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    (void)sub_8004483C(voice, table, 57, object + 72);
    if (r_u8(target + 4) == 2)
    {
        impulse[0] = r_u32(object + 136) << 4;
        impulse[1] = r_u32(object + 140) << 4;
        impulse[2] = r_u32(object + 144) << 4;
        (void)v8_native_176F8(target, impulse, object + 36);
        player = r_s16(target + 6);
        if (player < 0)
            (void)sub_80012050(~player, 10);
        random = sub_80017160();
        if ((random & 7) == 0)
        {
            random = sub_80017160();
            slot = (random * 3) >> 15;
            selected = r_u32(target + 272 + slot * 4);
            if (selected != 0)
            {
                matrix = sub_8001D624(selected);
                (void)sub_8003FD24(matrix + 20, 45);
                (void)sub_8002CA94(target, slot);
            }
        }
    }
    (void)sub_80020620(object, 0);
    return 0xFFFFFFFF;
}

uint32 sub_80036D48(uint32 weapon, uint32 mode, uint32 owner)
{
    uint32 target, child, nested, matrix, first, second, angle, raw_yaw, raw_pitch;
    uint32 flags, asset, effect, projectile, debris, descriptor, voice, table;
    uint32 ammunition, counter, spin;
    sint32 relative[3], impulse[3], yaw, pitch, current_yaw, current_pitch;
    sint32 owner_velocity, direction, direction_y, direction_z, distance;
    FUNCTION_MARKER(0x80036D48, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x80010800 + (mode << 2));
    switch (target)
    {
        case 0x80036D9C:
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
            if (pitch > 256)
                pitch = 256;
            if (pitch < -128)
                pitch = -128;
            raw_yaw = r_u16(child + 66);
            current_yaw = r_s16(child + 66);
            current_pitch = r_s16(child + 64);
            w_u16(child + 66, raw_yaw + (yaw - current_yaw) / 2);
            raw_pitch = r_u16(child + 64);
            w_u16(child + 64, raw_pitch + (pitch - current_pitch) / 2);
            (void)sub_8001D708(child);
            if (r_s16(weapon + 6) == 0)
                return 0;
            nested = r_u32(child + 56);
            spin = r_u16(nested + 68);
            w_u16(nested + 68, spin + 42);
            nested = r_u32(child + 56);
            (void)sub_8001D708(nested);
            return 0;
        case 0x80037268:
            flags = r_u32(weapon);
            w_u16(weapon + 12, 50);
            w_u8(weapon + 8, 6);
            w_u32(weapon, flags | 0x4000);
            return 0;
        case 0x80036F00:
            flags = r_u32(weapon);
            w_u16(weapon + 64, 0);
            w_u32(weapon, flags & 0xFFFDFFFF);
            return 0;
        case 0x80036F18:
            asset = r_u32(0x800737D8);
            child = r_u32(weapon + 56);
            effect = sub_8001AC44(asset, 13, 128, 8);
            projectile = sub_80031300(owner, child, 55, 152, effect);
            asset = r_u32(weapon + 88);
            debris = sub_8001AC44(asset, 54, 148, 0);
            counter = r_s16(weapon + 64) != 0;
            flags = counter != 0 ? 0x280 : 0x01800280;
            w_u16(projectile + 12, 20);
            w_u32(projectile, flags);
            w_u32(projectile + 100, 0x80036AD8);
            (void)sub_800202F4(projectile);
            owner_velocity = r_s32(owner + 128);
            direction = r_s16(projectile + 20) * 6;
            w_u32(projectile + 136, owner_velocity / 128 + direction);
            owner_velocity = r_s32(owner + 132);
            direction = r_s16(projectile + 26) * 6;
            w_u32(projectile + 140, owner_velocity / 128 + direction);
            owner_velocity = r_s32(owner + 136);
            direction = r_s16(projectile + 32) * 6;
            w_u32(projectile + 144, owner_velocity / 128 + direction);
            w_u16(projectile + 148, 180);
            w_u32(effect + 100, 0x8003E80C);
            if ((r_u32(owner) & 4) == 0)
                (void)sub_800207C4(effect);
            descriptor = sub_8001B038(child, 0x8001);
            (void)sub_8001D68C(debris + 16, child, descriptor);
            direction = r_s16(debris + 20);
            w_u8(debris + 4, 4);
            w_u32(debris, 160);
            w_u32(debris + 100, 0x8003EAB0);
            direction_y = r_s16(debris + 26);
            w_u32(debris + 136, direction / 4);
            direction_z = r_s16(debris + 32);
            w_u32(debris + 140, direction_y / 4);
            w_u32(debris + 144, direction_z / 4);
            w_u8(debris + 135, 2);
            (void)sub_800202F4(debris);
            (void)v8_native_43358_guest(child + 16, 0x800657B0, impulse);
            (void)v8_native_17594(owner, impulse, weapon + 72);
            flags = r_u32(weapon);
            if ((flags & 0x20000) == 0)
            {
                w_u32(weapon, flags | 0x20000);
                voice = sub_8004410C();
                asset = r_u32(weapon + 88);
                table = r_u32(asset + 8);
                (void)sub_8004445C(voice, table, 1);
            }
            voice = sub_8004410C();
            asset = r_u32(weapon + 88);
            table = r_u32(asset + 8);
            (void)sub_8004483C(voice, table, 0, projectile + 72);
            ammunition = r_u16(weapon + 12) - 1;
            w_u16(weapon + 12, ammunition);
            if ((ammunition & 0xFFFF) == 0)
                (void)sub_8002CB7C(weapon);
            if (r_s16(owner + 6) >= 0)
            {
                counter = r_u16(weapon + 64);
                w_u16(weapon + 64, counter + 1);
                if ((sint16)counter >= 8)
                {
                    flags = r_u32(weapon);
                    w_u32(weapon, flags & 0xFFFBFFFF);
                    return 180;
                }
            }
            flags = r_u32(weapon);
            w_u32(weapon, flags | 0x40000);
            return 12;
        case 0x800371F0:
            current_pitch = r_s16(weapon + 64);
            if (current_pitch >= 8)
                return 0;
            if (current_pitch != 0)
                return 1;
            if (r_u32(0x80065A5C) != 0)
                return 0;
            target = r_u32(owner + 228);
            distance = sub_80016AAC(owner + 72, target + 72);
            if (distance > 0x31FFF)
                return 0;
            return r_s32(owner + 140) < 3051;
        case 0x80036EF8:
            return 6;
        case 0x80037260:
            return 0x801F;
        case 0x80037284:
            return 0;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unknown 36D48 dispatch target %08X\n", target);
            abort();
    }
}
