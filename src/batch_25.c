#include "batch.h"
#include <stdlib.h>

static void secret_copy_wave_words(uint32 destination, uint32 source)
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

uint32 sub_80100970(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x00000970, "SCRTBASE.DLL");
    if (mode >= 9)
        return 0;
    target = r_u32(module + 0xC8 + mode * 4);
    switch (target - module) {
    case 0x9C4:
        {
            uint32 child = r_u32(object + 56);
            uint32 other = r_u32(object + 120);
            uint32 matrix = sub_8001D624(child);
            sint32 local[3];
            uint32 angle;
            sint32 yaw;
            sint32 pitch;
            uint32 heading;
            sint32 tilt;
            v8_native_inverse_transform(matrix, other + 72, local);
            angle = ratan2(local[0], local[2]);
            yaw = (sint32)(angle << 20) >> 20;
            angle = ratan2(local[1], local[2]);
            pitch = (sint32)((0 - angle) << 20) >> 20;
            heading = r_u16(child + 66);
            w_u16(child + 66, heading + yaw / 4);
            tilt = r_s16(child + 64) + pitch / 4;
            if (tilt < -341)
                tilt = -341;
            else if (tilt > 341)
                tilt = 341;
            w_u16(child + 64, tilt);
            sub_8001D708(child);
            if (local[2] > 1024000 || r_u16(other + 12) == 0) {
                w_u32(object + 120, 0);
                sub_80020778(object);
            }
            return 0;
        }
    case 0xAAC:
        if (r_u32(object + 120) != 0) {
            uint32 flash = sub_8001AC44(r_u32(object + 88), 483, 128, 8);
            uint32 weapon = r_u32(object + 56);
            uint32 projectile = sub_80031300(object, weapon, 481, 152, flash);
            uint32 voice;
            uint32 asset;
            uint32 table;
            w_u32(projectile, 132);
            w_u16(projectile + 12, 50);
            w_u32(projectile + 100, module + 0x76C);
            w_u16(projectile + 150, 4);
            w_u16(projectile + 148, 8);
            sub_800202F4(projectile);
            w_u32(flash, 16);
            w_u32(flash + 100, 0x8003E80C);
            sub_800207C4(flash);
            voice = sub_8004410C();
            asset = r_u32(object + 88);
            table = r_u32(asset + 8);
            sub_8004483C(voice, table, 0, projectile + 36);
        } else {
            uint32 node = r_u32(0x80065A18);
            uint32 next = r_u32(node);
            while (next != 0) {
                uint32 other = r_u32(node + 8);
                if (r_u8(other + 4) == 2 && r_u16(other + 12) != 0 &&
                    (sint32)sub_80016AAC(object + 72, other + 72) <= 819199) {
                    uint32 voice;
                    uint32 asset;
                    uint32 table;
                    w_u32(object + 120, other);
                    sub_80020744(object);
                    voice = sub_8004410C();
                    asset = r_u32(object + 88);
                    table = r_u32(asset + 8);
                    sub_800447E8(voice, table, 2, object + 72);
                    break;
                }
                node = next;
                next = r_u32(next);
            }
        }
        sub_80020890(object, 60);
        return 0;
    case 0xC20:
        {
            uint32 other = r_u32(value);
            if (r_u8(other + 4) != 7)
                return 0;
            value = r_u16(other + 12);
        }
    case 0xC3C:
        if (sub_80022320(object, value) != 0) {
            sub_80020844(object);
            sub_80020778(object);
        }
        return 0;
    case 0xC64:
        sub_80020890(object, r_u8(object + 9) + 30);
        return 0;
    case 0xC78:
        return 0;
    default:
        abort();
    }
}

uint32 sub_80100CA0(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000CA0, "SCRTBASE.DLL");
    if (mode == 1) {
        sint32 row;
        uint32 row_offset = 16;
        for (row = -16; row < 16; ++row) {
            sint32 column;
            sint32 row_squared = row * row;
            for (column = -16; column < 16; ++column) {
                uint32 radius = SquareRoot0((row_squared + column * column) << 6);
                w_u8(object + 0x1084 + row_offset + column, radius);
            }
            row_offset += 32;
        }
        return 0;
    }
    if (mode != 0)
        return 0;
    if (value != 0) {
        uint32 start_x = r_s32(object + 72) / 65536 - 16;
        uint32 start_z = r_s32(object + 80) / 65536 - 16;
        uint32 wave = r_s32(object + 128) / 2 + 48;
        uint32 row;
        for (row = 0; row < 32; ++row) {
            uint32 x = start_x + row;
            uint32 block_row = (x >> 6) << 7;
            uint32 local_row = (x & 63) << 7;
            uint32 column;
            for (column = 0; column < 32; ++column) {
                uint32 radius = r_u8(object + 0x1084 + row * 32 + column);
                sint32 distance = 128 - (sint32)radius;
                sint32 squared = distance * distance;
                uint32 phase = (radius - wave) << 7;
                uint32 magnitude = (sint32)phase < 0 ? 0 - phase : phase;
                uint32 shape = 0;
                uint32 slot;
                sint32 previous;
                sint32 delta;
                if ((sint32)magnitude < 4096) {
                    uint32 entry = 0x800607B4 + ((phase & 0xFFF) << 2);
                    sint32 sine = r_s16(entry);
                    sint32 height = sine * squared / 1048576;
                    sint32 cosine = r_s16(entry + 2);
                    shape = (uint32)height | ((0 - (uint32)(cosine / 512)) << 11);
                }
                slot = object + row * 64 + column * 2;
                previous = r_s16(slot + 0x884);
                w_u16(slot + 0x84, shape);
                delta = (sint16)shape - previous;
                if (delta != 0) {
                    uint32 z = start_z + column;
                    uint32 block = r_u32(0x800911A0 + block_row + ((z >> 6) << 2));
                    uint32 cell = block + local_row + ((z & 63) << 1);
                    uint32 height = r_u16(cell);
                    w_u16(cell, height + delta);
                }
            }
        }
        for (row = 0; row < 2048; row += 16)
            secret_copy_wave_words(object + 0x884 + row, object + 0x84 + row);
    }
    {
        uint32 counter = r_u32(object + 128) + 1;
        w_u32(object + 128, counter);
        if (counter == 257) {
            uint32 start_x = r_s32(object + 72) / 65536 - 16;
            uint32 start_z = r_s32(object + 80) / 65536 - 16;
            uint32 row;
            for (row = 0; row < 32; ++row) {
                uint32 x = start_x + row;
                uint32 block_row = (x >> 6) << 7;
                uint32 local_row = (x & 63) << 7;
                uint32 column;
                for (column = 0; column < 32; ++column) {
                    sint32 previous = r_s16(object + 0x884 + row * 64 + column * 2);
                    if (previous != 0) {
                        uint32 z = start_z + column;
                        uint32 block = r_u32(0x800911A0 + block_row + ((z >> 6) << 2));
                        uint32 cell = block + local_row + ((z & 63) << 1);
                        uint32 height = r_u16(cell);
                        w_u16(cell, height - previous);
                    }
                }
            }
            sub_800205F8(object);
            return 0xFFFFFFFF;
        }
    }
    return 0;
}

uint32 sub_8010100C(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x0000100C, "SCRTBASE.DLL");
    if (mode == 0) {
        uint32 x = r_u32(object + 72);
        uint32 vx = r_u32(object + 136);
        uint32 y;
        uint32 vy;
        uint32 z;
        uint32 vz;
        uint32 product;
        uint32 roll;
        uint32 spin;
        w_u32(object + 72, x + vx);
        y = r_u32(object + 76);
        vy = r_u32(object + 140);
        z = r_u32(object + 80);
        w_u32(object + 76, y + vy);
        vz = r_u32(object + 144);
        w_u32(object + 80, z + vz);
        vx = r_u32(object + 136);
        w_u32(object + 136, (sint32)(vx * 3968) >> 12);
        vy = r_u32(object + 140);
        vz = r_u32(object + 144);
        product = vy * 3968;
        w_u32(object + 140, (sint32)product >> 12);
        product = vz * 3968;
        w_u32(object + 144, (sint32)product >> 12);
        roll = r_u16(object + 68);
        spin = r_u16(object + 150);
        w_u16(object + 68, roll + spin);
        sub_8001D708(object);
    } else if (mode == 5) {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}
