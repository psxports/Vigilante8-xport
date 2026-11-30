#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include <stdlib.h>

uint32 sub_80037D34(uint32 weapon, uint32 mode, uint32 owner)
{
    uint32 target, descriptor, projectile, owner_kind, random, matrix;
    uint32 words[4], group, i, count, voice, asset, table, flags, tracked;
    sint32 velocity, direction, counter, relative[3], angle;
    FUNCTION_MARKER(0x80037D34, "SLUS_005.10");
    if (mode >= 15) return 0;
    target = r_u32(0x800108A8 + mode * 4);
    switch (target) {
    case 0x80037D78:
        (void)sub_8003C538(weapon, owner);
        return 0;
    case 0x80037D8C:
        return 6;
    case 0x80037D94:
        descriptor = sub_8001B038(weapon, 0x8000);
        projectile = sub_8001AC44(r_u32(0x800737D8), 15, 152, 8);
        w_u32(projectile, 0x01800594);
        owner_kind = r_u16(owner + 6);
        w_u8(projectile + 4, 7);
        w_u16(projectile + 6, owner_kind);
        random = sub_80017160();
        w_u16(projectile + 12, (random & 1) + 1);
        w_u32(projectile + 128, owner);
        if (descriptor != 0) {
            (void)sub_8001D68C(projectile + 16, weapon, descriptor);
        } else {
            matrix = sub_8001D624(weapon);
            for (group = 0; group < 2; ++group) {
                for (i = 0; i < 4; ++i) words[i] = r_u32(matrix + group * 16 + i * 4);
                for (i = 0; i < 4; ++i) w_u32(projectile + 16 + group * 16 + i * 4, words[i]);
            }
        }
        for (i = 0; i < 3; ++i) words[i] = r_u32(projectile + 36 + i * 4);
        for (i = 0; i < 3; ++i) w_u32(projectile + 72 + i * 4, words[i]);
        w_u32(projectile + 100, 0x80037B94);
        velocity = r_s32(owner + 128);
        direction = (sint16)r_u16(projectile + 20);
        w_u32(projectile + 136, velocity / 128 - direction / 2);
        velocity = r_s32(owner + 132);
        direction = (sint16)r_u16(projectile + 26);
        w_u32(projectile + 140, velocity / 128 - direction / 2);
        velocity = r_s32(owner + 136);
        direction = (sint16)r_u16(projectile + 32);
        w_u32(projectile + 144, velocity / 128 - direction / 2);
        random = sub_80017160();
        w_u16(projectile + 150, ((random * 68) >> 15) - 34);
        (void)sub_800202F4(projectile);
        count = r_u16(weapon + 64) + 1;
        w_u16(weapon + 64, count);
        if ((count & 0xFFFF) == 1) {
            voice = sub_8004410C();
            asset = r_u32(weapon + 88);
            table = r_u32(asset + 8);
            (void)sub_8004445C(voice, table, 0);
        }
        count = r_u16(weapon + 12) - 1;
        w_u16(weapon + 12, count);
        if ((count & 0xFFFF) == 0) (void)sub_8002CB7C(weapon);
        if (r_s16(owner + 6) >= 0 && r_s16(weapon + 64) >= 20) {
            flags = r_u32(weapon);
            w_u32(weapon, flags & 0xFFFBFFFF);
            return 180;
        }
        flags = r_u32(weapon);
        w_u32(weapon, flags | 0x40000);
        return 10;
    case 0x80038000:
        w_u16(weapon + 64, 0);
        return 0;
    case 0x80038008:
        counter = r_s16(weapon + 64);
        if (counter != 0) return counter < 20;
        if (r_u32(0x80065A5C) != 0) return 0;
        tracked = r_u32(owner + 228);
        v8_native_inverse_transform(owner + 16, tracked + 36, relative);
        if (relative[2] >= 0 || relative[2] <= -307200) return 0;
        angle = ratan2(relative[0], relative[2]);
        angle = (sint32)((uint32)angle << 20) >> 20;
        if (angle < 0) angle = -angle;
        return angle >= 0x556;
    case 0x80038090:
        return 0x801F;
    case 0x80038098:
        w_u16(weapon + 12, 40);
        w_u8(weapon + 8, 6);
        return 0;
    case 0x800380A8:
        return 0;
    default:
        V8_DEBUG_FPRINTF(stderr, "Unsupported 80037D34 jump target %08X mode %u\n", target, mode);
        abort();
    }
}

uint32 sub_800380C8(uint32 object, uint32 mode)
{
    uint32 child, next, lifetime, x, y, z, velocity_x, velocity_y, velocity_z;
    uint32 result, random, i;
    FUNCTION_MARKER(0x800380C8, "SLUS_005.10");
    if (mode == 0) {
        child = r_u32(object + 56);
        while (child != 0) {
            lifetime = r_u8(child + 134);
            next = r_u32(child + 52);
            lifetime -= 1;
            w_u8(child + 134, lifetime);
            if ((lifetime & 0xFF) != 0) {
                x = r_u32(child + 72);
                velocity_x = r_u32(child + 136);
                w_u32(child + 72, x + velocity_x);
                y = r_u32(child + 76);
                velocity_y = r_u32(child + 140);
                z = r_u32(child + 80);
                w_u32(child + 76, y + velocity_y);
                velocity_z = r_u32(child + 144);
                w_u32(child + 80, z + velocity_z);
                velocity_y = r_u32(child + 140);
                w_u32(child + 140, velocity_y + 56);
                (void)sub_8001D708(child);
            } else {
                result = sub_8001D564(child);
                (void)sub_8001AF48(child, result);
            }
            child = next;
        }
        return 0;
    }
    if (mode == 1) {
        for (i = 0; i < 8; ++i) {
            child = sub_8001AC44(r_u32(0x800737D8), 21, 148, 8);
            w_u32(child + 72, 0);
            w_u32(child + 76, 0);
            w_u32(child + 80, 0);
            random = sub_80017160();
            w_u32(child + 136, (random >> 3) - 2048);
            random = sub_80017160();
            w_u32(child + 140, 0 - (random >> 2));
            random = sub_80017160();
            w_u32(child + 144, (random >> 3) - 2048);
            w_u32(child, 16);
            random = sub_80017160();
            w_u8(child + 134, ((random * 8) >> 15) + 24);
            (void)sub_8001D4F0(object, child);
        }
        return 0;
    }
    if (mode == 5) {
        (void)sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}
