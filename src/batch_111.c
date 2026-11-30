#include "batch.h"
#include "game_diagnostics.h"
#include <stdio.h>
#include <stdlib.h>

uint32 sub_8003607C(uint32 weapon, uint32 mode, uint32 owner)
{
    uint32 target, child, matrix, first, second, angle, effect, created, flags;
    uint32 asset, table, voice, value, ammunition, distance;
    sint32 relative[3], yaw, pitch;
    FUNCTION_MARKER(0x8003607C, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x80010780 + (mode << 2));
    switch (target)
    {
        case 0x800360C4:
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
            w_u16(child + 66, yaw);
            angle = ratan2(relative[1], relative[2]);
            angle = 0 - angle;
            pitch = (sint32)(angle << 20) >> 20;
            w_u16(child + 64, pitch);
            (void)sub_8001D708(child);
            return 0;
        case 0x800363A4:
            flags = r_u32(weapon);
            w_u16(weapon + 12, 12);
            w_u8(weapon + 8, 6);
            w_u32(weapon, flags | 0x4000);
            return 0;
        case 0x800362C0:
            flags = r_u32(weapon);
            if ((flags & 0x20000) == 0)
            {
                w_u32(weapon, flags | 0x20000);
                voice = sub_8004410C();
                asset = r_u32(weapon + 88);
                table = r_u32(asset + 8);
                (void)sub_8004445C(voice, table, 0);
            }
            if (r_u16(weapon + 12) == 0)
                (void)sub_8002CB7C(weapon);
            return 0;
        case 0x80036364:
            flags = r_u32(weapon);
            w_u32(weapon, flags & 0xFFFDFFFF);
            voice = sub_8004410C();
            matrix = sub_8001D624(weapon);
            table = r_u32(0x800658FC);
            (void)sub_8004483C(voice, table, 43, matrix + 20);
            return 0;
        case 0x80036194:
            asset = r_u32(weapon + 88);
            effect = sub_8001AC44(asset, 42, 128, 8);
            child = r_u32(weapon + 56);
            created = sub_80031300(owner, child, 40, 152, effect);
            w_u16(created + 12, 100);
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
            (void)sub_8004483C(voice, table, 2, created + 36);
            (void)sub_80020890(weapon, 25);
            ammunition = r_u16(weapon + 12) - 1;
            w_u16(weapon + 12, ammunition);
            return r_s16(owner + 6) < 0 ? 30 : 180;
        case 0x80036314:
            if (r_u32(0x80065A5C) != 0)
                return 0;
            if (r_s32(owner + 140) >= 4577)
                return 0;
            target = r_u32(owner + 228);
            distance = sub_80016AAC(owner + 72, target + 72);
            return (sint32)distance <= 0x12BFFF;
        case 0x8003618C:
            return 6;
        case 0x8003635C:
            return 0x801F;
        case 0x800363C0:
            return 0;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unknown 3607C dispatch target %08X\n", target);
            abort();
    }
}

uint32 sub_800363E0(uint32 object, uint32 mode, uint32 update_enabled)
{
    uint32 owner, wheel_first, wheel_second, value, asset, table, voice, created, metadata;
    uint32 owner_kind, child, position_x, position_y, position_z, row, column, grid_x, grid_z;
    uint32 row_chunk, row_local, wave, magnitude, lookup, packed, angular, offset, page, words[4], index;
    sint32 phase, base_x, base_z, front, radial, delta, weight, product, cosine, height, previous, current, difference;
    sint32 row_delta, column_delta;
    FUNCTION_MARKER(0x800363E0, "SLUS_005.10");
    if (mode == 1)
    {
        for (row = 0; row < 32; ++row)
        {
            row_delta = row;
            row_delta -= 16;
            for (column = 0; column < 32; ++column)
            {
                column_delta = column;
                column_delta -= 16;
                value = (row_delta * row_delta + column_delta * column_delta) * 64;
                value = SquareRoot0PSX(value, 0x80060494);
                w_u8(object + 0x1088 + row * 32 + column, value);
            }
        }
        return 0;
    }
    if (mode != 0)
        return 0;
    phase = r_s32(object + 132);
    owner = r_u32(object + 128);
    if (phase < 60)
    {
        value = r_u16(owner + 172);
        w_u16(owner + 166, 0 - value * 2);
    }
    wheel_second = r_u32(owner + 256);
    if (wheel_second != 0)
    {
        wheel_first = r_u32(owner + 252);
        if (wheel_first != 0)
        {
            phase = r_s32(object + 132);
            if (phase < 15 || (uint32)phase - 30 < 15)
            {
                value = r_u32(wheel_first + 132);
                value += 768;
                w_u32(wheel_first + 132, value);
                w_u32(wheel_second + 132, value);
            }
            else if (phase < 30 || (uint32)phase - 45 < 15)
            {
                value = r_u32(wheel_first + 132);
                value -= 768;
                w_u32(wheel_first + 132, value);
                w_u32(wheel_second + 132, value);
            }
        }
    }
    phase = r_s32(object + 132);
    if (phase == 30 || phase == 60)
    {
        voice = sub_8004410C();
        asset = r_u32(object + 88);
        table = r_u32(asset + 8);
        (void)sub_800447E8(voice, table, 2, object + 72);
    }
    if (r_u32(object + 132) == 0)
    {
        asset = r_u32(object + 88);
        created = sub_8001AC44(asset, 51, 152, 8);
        owner_kind = r_u16(object + 6);
        metadata = r_u32(created + 92);
        w_u8(created + 4, 7);
        w_u32(created, 0x01800004);
        w_u16(created + 6, owner_kind);
        value = r_u32(metadata + 16);
        w_u32(created + 84, value);
        position_x = r_u32(object + 72);
        position_y = r_u32(object + 76);
        position_z = r_u32(object + 80);
        w_u32(created + 72, position_x);
        w_u32(created + 76, position_y);
        w_u32(created + 80, position_z);
        child = r_u32(created + 56);
        w_u32(created + 100, 0x8003EFC8);
        w_u16(created + 12, 15);
        w_u32(child + 100, 0x8003E7B4);
        w_u32(created + 128, owner);
        (void)sub_8002036C(created, update_enabled);
        voice = sub_8004410C();
        asset = r_u32(object + 88);
        table = r_u32(asset + 8);
        (void)sub_8004483C(voice, table, 1, object + 72);
    }
    if (update_enabled != 0)
    {
        phase = r_s32(object + 132);
        if (phase >= 60)
        {
            base_x = r_s32(object + 72) / 65536 - 16;
            base_z = r_s32(object + 80) / 65536 - 16;
            front = (phase - 60) / 2 + 48;
            for (row = 0; row < 32; ++row)
            {
                grid_x = base_x + row;
                row_chunk = (grid_x >> 6) << 7;
                row_local = (grid_x & 63) << 7;
                for (column = 0; column < 32; ++column)
                {
                    radial = r_u8(object + 0x1088 + column + row * 32);
                    delta = 128 - radial;
                    weight = delta * delta;
                    wave = (uint32)(radial - front) << 7;
                    magnitude = (sint32)wave < 0 ? 0 - wave : wave;
                    if ((sint32)magnitude < 4096)
                    {
                        lookup = 0x800607B4 + ((wave & 0xFFF) << 2);
                        product = r_s16(lookup) * weight;
                        cosine = r_s16(lookup + 2);
                        height = product / 1048576;
                        angular = 0 - cosine / 512;
                        packed = height | (angular << 11);
                    }
                    else
                    {
                        packed = 0;
                    }
                    offset = (column << 1) + (row << 6);
                    previous = r_s16(object + 0x888 + offset);
                    w_u16(object + 0x88 + offset, packed);
                    current = (sint16)packed;
                    difference = current - previous;
                    if (difference != 0)
                    {
                        grid_z = base_z + column;
                        page = r_u32(0x800911A0 + row_chunk + ((grid_z >> 6) << 2));
                        page += row_local + ((grid_z & 63) << 1);
                        value = r_u16(page);
                        w_u16(page, value + difference);
                    }
                }
            }
            for (offset = 0; offset < 2048; offset += 16)
            {
                for (index = 0; index < 4; ++index)
                    words[index] = r_u32(object + 0x88 + offset + index * 4);
                for (index = 0; index < 4; ++index)
                    w_u32(object + 0x888 + offset + index * 4, words[index]);
            }
        }
    }
    value = r_u32(object + 132) + 1;
    w_u32(object + 132, value);
    if (value != 317)
        return 0;
    base_x = r_s32(object + 72) / 65536 - 16;
    base_z = r_s32(object + 80) / 65536 - 16;
    for (row = 0; row < 32; ++row)
    {
        grid_x = base_x + row;
        row_chunk = (grid_x >> 6) << 7;
        row_local = (grid_x & 63) << 7;
        for (column = 0; column < 32; ++column)
        {
            offset = (row << 6) + (column << 1);
            previous = r_s16(object + 0x888 + offset);
            if (previous != 0)
            {
                grid_z = base_z + column;
                page = r_u32(0x800911A0 + row_chunk + ((grid_z >> 6) << 2));
                page += row_local + ((grid_z & 63) << 1);
                value = r_u16(page);
                w_u16(page, value - previous);
            }
        }
    }
    (void)sub_800205F8(object);
    value = r_u32(0x80065A5C);
    w_u32(0x80065A5C, value - 1);
    return 0xFFFFFFFF;
}

uint32 sub_80036910(uint32 weapon, uint32 mode, uint32 owner)
{
    uint32 target, created, owner_kind, asset, position_x, position_y, position_z;
    uint32 voice, table, count, ammunition, distance;
    FUNCTION_MARKER(0x80036910, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x800107C0 + (mode << 2));
    switch (target)
    {
        case 0x80036950:
            (void)sub_8003C538(weapon, owner);
            return 0;
        case 0x80036AB0:
            w_u16(weapon + 12, 3);
            w_u8(weapon + 8, 6);
            return 0;
        case 0x8003696C:
            if ((r_u32(owner) & 0x200000) == 0)
            {
                voice = sub_8004410C();
                table = r_u32(0x800658FC);
                (void)sub_8004445C(voice, table, 21);
                return 180;
            }
            created = sub_8001D470(0x1488);
            w_u32(created + 128, owner);
            owner_kind = r_u16(owner + 6);
            w_u16(created + 6, owner_kind);
            asset = r_u32(weapon + 88);
            w_u32(created + 100, 0x800363E0);
            w_u32(created + 88, asset);
            position_x = r_u32(owner + 72);
            position_y = r_u32(owner + 76);
            position_z = r_u32(owner + 80);
            w_u32(created + 72, position_x);
            w_u32(created + 76, position_y);
            w_u32(created + 80, position_z);
            w_u32(created, 160);
            (void)sub_8002036C(created, weapon);
            voice = sub_8004410C();
            asset = r_u32(weapon + 88);
            table = r_u32(asset + 8);
            (void)sub_8004445C(voice, table, 0);
            count = r_u32(0x80065A5C);
            ammunition = r_u16(weapon + 12) - 1;
            w_u16(weapon + 12, ammunition);
            w_u32(0x80065A5C, count + 1);
            if ((ammunition & 0xFFFF) == 0)
                (void)sub_8002CB7C(weapon);
            return 180;
        case 0x80036A48:
            if (r_u32(0x80065A5C) != 0)
                return 0;
            if (r_s32(owner + 140) >= 1525)
                return 0;
            if ((r_u32(owner) & 0x200000) == 0)
                return 0;
            target = r_u32(owner + 228);
            distance = sub_80016AAC(owner + 72, target + 72);
            return (sint32)distance <= 0xC7FFF;
        case 0x80036964:
            return 6;
        case 0x80036AA8:
            return 0x801F;
        case 0x80036AC0:
            return 0;
        default:
            V8_DEBUG_FPRINTF(stderr, "Unknown 36910 dispatch target %08X\n", target);
            abort();
    }
}
