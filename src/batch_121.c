#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include <stdlib.h>

uint32 sub_8003AB64(uint32 weapon, uint32 mode, uint32 owner)
{
    uint32 target, child, matrix, first, second, distance, quotient_word;
    uint32 global_asset, effect, descriptor, projectile, owner_kind, words[3], i;
    uint32 ammo, flags, voice, asset, table, counter, yaw_bits, pitch_bits;
    sint32 relative[3], impulse[3], query[3];
    sint32 angle, desired_yaw, desired_pitch, old_yaw, old_pitch, query_counter;
    sint32 signed_scaled, high_product, ballistic_drop, velocity, direction;
    uint64 square_x, square_z, radicand;
    sint64 numerator, magic_product;
    FUNCTION_MARKER(0x8003AB64, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x800109E8 + mode * 4);
    switch (target)
    {
        case 0x8003ABB8:
            if (sub_8003C538(weapon, owner) == 0)
                return 0;
            if (r_u32(owner + 228) == 0)
                return 0;
            child = r_u32(weapon + 56);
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
            desired_yaw = (sint32)((uint32)angle << 20) >> 20;
            if (desired_yaw > 1024)
                desired_yaw = 1024;
            else if (desired_yaw < -1024)
                desired_yaw = -1024;
            square_x = (sint64)relative[0] * relative[0];
            square_z = (sint64)relative[2] * relative[2];
            radicand = square_x + square_z;
            distance = sub_800170C8(radicand, radicand >> 32);
            numerator = (sint64)relative[1] * 12288;
            quotient_word = __divdi3PSX((uint64)numerator, (uint64)(sint64)(sint32)distance);
            signed_scaled = (sint32)(distance * 56);
            magic_product = (sint64)signed_scaled * 0x2AAAAAAB;
            high_product = (sint32)(magic_product >> 32);
            ballistic_drop = (high_product >> 12) - (signed_scaled >> 31);
            angle = ratan2(quotient_word - ballistic_drop, 12288);
            desired_pitch = (sint32)((0 - (uint32)angle) << 20) >> 20;
            if (desired_pitch > 341)
                desired_pitch = 341;
            else if (desired_pitch < -113)
                desired_pitch = -113;
            old_yaw = r_s16(child + 66);
            yaw_bits = r_u16(child + 66);
            old_pitch = r_s16(child + 64);
            w_u16(child + 66, yaw_bits + (desired_yaw - old_yaw) / 4);
            pitch_bits = r_u16(child + 64);
            w_u16(child + 64, pitch_bits + (desired_pitch - old_pitch) / 4);
            (void)sub_8001D708(child);
            return 0;
        case 0x8003ADB8:
            return 6;
        case 0x8003ADC0:
            global_asset = r_u32(0x800737D8);
            child = r_u32(weapon + 56);
            effect = sub_8001AC44(global_asset, 4, 128, 8);
            ammo = r_u16(weapon + 12);
            descriptor = sub_8001B038(child, (ammo & 1) | 0x8000);
            projectile = sub_8001AC44(r_u32(0x800737D8), 24, 152, 8);
            (void)sub_8001D68C(projectile + 16, child, descriptor);
            owner_kind = r_u16(owner + 6);
            w_u8(projectile + 4, 7);
            w_u16(projectile + 6, owner_kind);
            for (i = 0; i < 3; ++i)
                words[i] = r_u32(projectile + 36 + i * 4);
            for (i = 0; i < 3; ++i)
                w_u32(projectile + 72 + i * 4, words[i]);
            w_u16(projectile + 12, 25);
            w_u32(projectile + 100, 0x8003A9DC);
            w_u32(projectile, 0x01800094);
            w_u16(projectile + 148, 60);
            w_u32(projectile + 128, owner);
            for (i = 0; i < 3; ++i)
            {
                velocity = r_s32(owner + 128 + i * 4);
                direction = r_s16(projectile + 20 + i * 6);
                w_u32(projectile + 136 + i * 4, velocity / 128 + 3 * direction);
            }
            (void)sub_800202F4(projectile);
            (void)sub_8001B2FC(child, descriptor, effect);
            w_u32(effect + 100, 0x8003E80C);
            if ((r_u32(owner) & 4) == 0)
                (void)sub_800207C4(effect);
            (void)v8_native_43358_guest(child + 16, 0x800657D8, impulse);
            (void)v8_native_17594(owner, impulse, weapon + 72);
            voice = sub_8004410C();
            table = r_u32(0x800658FC);
            (void)sub_800447E8(voice, table, 48, projectile + 72);
            flags = r_u32(weapon);
            if ((flags & 0x20000) == 0)
            {
                w_u32(weapon, flags | 0x20000);
                voice = sub_8004410C();
                asset = r_u32(weapon + 88);
                table = r_u32(asset + 8);
                (void)sub_8004445C(voice, table, 0);
            }
            ammo = r_u16(weapon + 12) - 1;
            w_u16(weapon + 12, ammo);
            if ((ammo & 0xFFFF) == 0)
                (void)sub_8002CB7C(weapon);
            if (r_s16(owner + 6) >= 0)
            {
                counter = r_u16(weapon + 64);
                w_u16(weapon + 64, counter + 1);
                if ((sint16)counter >= 6)
                {
                    flags = r_u32(weapon);
                    w_u32(weapon, flags & 0xFFFBFFFF);
                    return 180;
                }
            }
            flags = r_u32(weapon);
            w_u32(weapon, flags | 0x40000);
            return 40;
        case 0x8003B03C:
            flags = r_u32(weapon);
            w_u16(weapon + 64, 0);
            w_u32(weapon, flags & 0xFFFDFFFF);
            return 0;
        case 0x8003B054:
            query_counter = r_s16(weapon + 64);
            if (query_counter != 0)
                return query_counter < 6;
            if (r_u32(0x80065A5C) != 0)
                return 0;
            if (r_s32(owner + 140) >= 3052)
                return 0;
            target = r_u32(owner + 228);
            v8_native_inverse_transform(owner + 16, target + 36, query);
            if ((uint32)query[2] - 614401 > 0x95FFE)
                return 0;
            angle = ratan2(query[0], query[2]);
            angle = (sint32)((uint32)angle << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            return angle < 682;
        case 0x8003B0E8:
            return 0x801F;
        case 0x8003B0F0:
            flags = r_u32(weapon);
            w_u16(weapon + 12, 16);
            w_u8(weapon + 8, 6);
            w_u32(weapon, flags | 0x4000);
            return 0;
        case 0x8003B10C:
            return 0;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unsupported 8003AB64 jump target %08X mode %u\n", target, mode);
            abort();
    }
}
