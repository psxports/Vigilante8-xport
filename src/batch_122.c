#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include <stdlib.h>
#include <string.h>

uint32 sub_8003B1E0(uint32 object, uint32 mode, uint32 refresh)
{
    uint32 timer, position, velocity, z, child, rotation, x, height;
    uint32 effect, owner_kind, words[3], i, voice, table, count;
    sint32 ammo;
    FUNCTION_MARKER(0x8003B1E0, "SLUS_005.10");
    if (mode == 0)
    {
        timer = r_u16(object + 148) + 1;
        w_u16(object + 148, timer);
        ammo = 5 * (sint16)timer;
        if (ammo < 33)
            ammo = 33;
        else if (ammo > 300)
            ammo = 300;
        position = r_u32(object + 36);
        velocity = r_u32(object + 136);
        w_u16(object + 12, ammo);
        w_u32(object + 36, position + velocity);
        position = r_u32(object + 40);
        velocity = r_u32(object + 140);
        z = r_u32(object + 44);
        w_u32(object + 40, position + velocity);
        velocity = r_u32(object + 144);
        w_u32(object + 44, z + velocity);
        velocity = r_u32(object + 140);
        child = r_u32(object + 56);
        w_u32(object + 140, velocity + 56);
        rotation = r_u16(child + 68);
        w_u16(child + 68, rotation + 34);
        if (refresh != 0)
        {
            child = r_u32(object + 56);
            (void)sub_8001D708(child);
        }
        x = r_u32(object + 36);
        z = r_u32(object + 44);
        height = sub_80025400(x, z);
        if ((sint32)height >= r_s32(object + 40))
            return 0;
    }
    else if (mode != 3)
    {
        return 0;
    }
    effect = sub_8001AC44(r_u32(0x800737D8), 43, 128, 8);
    owner_kind = r_u16(object + 6);
    w_u8(effect + 4, 7);
    w_u32(effect, 0x514);
    w_u16(effect + 6, owner_kind);
    for (i = 0; i < 3; ++i)
        words[i] = r_u32(object + 36 + i * 4);
    for (i = 0; i < 3; ++i)
        w_u32(effect + 72 + i * 4, words[i]);
    child = r_u32(effect + 56);
    w_u32(effect + 100, 0x8003B138);
    w_u32(child + 100, 0x8003E7B4);
    child = r_u32(effect + 56);
    w_u32(child, 0x410);
    (void)sub_8002036C(effect, object);
    (void)sub_8003FD24(object + 36, 27);
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    (void)sub_800447E8(voice, table, 65, object + 36);
    (void)sub_80020620(object, mode == 0);
    count = r_u32(0x80065A5C);
    w_u32(0x80065A5C, count - 1);
    return 0xFFFFFFFF;
}

uint32 sub_8003B3C8(uint32 weapon, uint32 mode, uint32 owner)
{
    uint32 target, matrix, first, second, heading, effect, descriptor, projectile;
    uint32 child, owner_kind, words[4], group, i, row, column, count, voice, table;
    uint32 asset, ammo, flags;
    sint32 relative[3], query[3], recoil[3], angle, yaw, pitch, velocity, direction;
    MATRIX local, world;
    SVECTOR spread = {0};
    FUNCTION_MARKER(0x8003B3C8, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x80010A28 + mode * 4);
    switch (target)
    {
        case 0x8003B424:
            if (sub_8003C538(weapon, owner) == 0)
                return 0;
            if (r_u32(owner + 228) == 0)
                return 0;
            matrix = sub_8001D624(weapon);
            target = r_u32(owner + 228);
            second = r_u32(matrix + 20);
            first = r_u32(target + 72);
            relative[0] = first - second;
            first = r_u32(target + 76);
            second = r_u32(matrix + 24);
            relative[1] = first - second;
            first = r_u32(target + 80);
            second = r_u32(matrix + 28);
            relative[2] = first - second;
            inverse_rotate_host_vector(matrix, relative, relative);
            angle = ratan2(relative[0], relative[2]);
            heading = r_u16(weapon + 66);
            yaw = (sint32)((heading + (uint32)angle) << 20) >> 20;
            if (yaw < -512)
                yaw = -512;
            else if (yaw > 512)
                yaw = 512;
            angle = ratan2(relative[1], relative[2]);
            heading = r_u16(weapon + 64);
            pitch = (sint32)((heading - (uint32)angle) << 20) >> 20;
            if (pitch < -227)
                pitch = -227;
            else if (pitch > 227)
                pitch = 227;
            w_u16(weapon + 66, yaw);
            w_u16(weapon + 64, pitch);
            (void)sub_8001D708(weapon);
            return 0;
        case 0x8003B548:
            return 6;
        case 0x8003B550:
            descriptor = sub_8001B038(weapon, 0x8000);
            effect = sub_8001AC44(r_u32(0x800737D8), 2, 128, 8);
            matrix = sub_8001D624(weapon);
            memset(&local, 0, sizeof(local));
            (void)sub_8001B07C(&local, descriptor);
            (void)CompMatrixLV((MATRIX *)psx_addr(matrix, sizeof(MATRIX)), &local, &world);
            w_u32(effect, 0x24);
            for (group = 0; group < 2; ++group)
            {
                memcpy(words, (const uint8 *)&world + group * 16, sizeof(words));
                for (i = 0; i < 4; ++i)
                    w_u32(effect + 16 + group * 16 + i * 4, words[i]);
            }
            w_u32(effect + 100, 0x8003E80C);
            (void)sub_800202F4(effect);
            for (column = 0; column < 3; ++column)
            {
                for (row = 0; row < 3; ++row)
                {
                    projectile = sub_8001AC44(r_u32(weapon + 88), 53, 152, 8);
                    spread.vx = (sint32)column * 2048 - 2048;
                    spread.vy = -(sint32)row * 2048;
                    spread.vz = 8192;
                    (void)ApplyMatrixSV(&world, &spread, &spread);
                    child = r_u32(projectile + 56);
                    w_u32(projectile, 0x01800084);
                    w_u32(child, 0x410);
                    owner_kind = r_u16(owner + 6);
                    w_u8(projectile + 4, 7);
                    w_u16(projectile + 6, owner_kind);
                    for (i = 0; i < 3; ++i)
                        words[i] = world.t[i];
                    for (i = 0; i < 3; ++i)
                        w_u32(projectile + 36 + i * 4, words[i]);
                    w_u16(projectile + 12, 0);
                    w_u32(projectile + 100, 0x8003B1E0);
                    velocity = r_s32(owner + 128);
                    direction = spread.vx;
                    w_u32(projectile + 136, velocity / 128 + direction);
                    velocity = r_s32(owner + 132);
                    direction = spread.vy;
                    w_u32(projectile + 140, velocity / 128 + direction);
                    velocity = r_s32(owner + 136);
                    direction = spread.vz;
                    w_u32(projectile + 144, velocity / 128 + direction);
                    w_u32(projectile + 128, owner);
                    (void)sub_800202F4(projectile);
                    count = r_u32(0x80065A5C);
                    w_u32(0x80065A5C, count + 1);
                }
            }
            voice = sub_8004410C();
            table = r_u32(0x800658FC);
            (void)v8_native_447E8(voice, table, 47, world.t);
            voice = sub_8004410C();
            asset = r_u32(weapon + 88);
            table = r_u32(asset + 8);
            (void)sub_8004445C(voice, table, 0);
            recoil[0] = -8 * local.m[0][2];
            recoil[1] = -8 * local.m[1][2];
            recoil[2] = -8 * local.m[2][2];
            (void)v8_native_17594_point(owner, recoil, local.t);
            ammo = r_u16(weapon + 12) - 1;
            w_u16(weapon + 12, ammo);
            if ((ammo & 0xFFFF) == 0)
                (void)sub_8002CB7C(weapon);
            return r_s16(owner + 6) < 0 ? 90 : 180;
        case 0x8003B808:
            if (r_u32(0x80065A5C) != 0)
                return 0;
            target = r_u32(owner + 228);
            v8_native_inverse_transform(owner + 16, target + 36, query);
            if ((uint32)query[2] - 204801 > 0xF9FFE)
                return 0;
            angle = ratan2(query[0], query[2]);
            angle = (sint32)((uint32)angle << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            return angle < 341;
        case 0x8003B87C:
            return 0x801F;
        case 0x8003B884:
            flags = r_u32(weapon);
            w_u16(weapon + 12, 5);
            w_u8(weapon + 8, 6);
            w_u32(weapon, flags | 0x4000);
            return 0;
        case 0x8003B8A0:
            return 0;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unsupported 8003B3C8 jump target %08X mode %u\n", target, mode);
            abort();
    }
}
