#include "batch.h"

static uint32 canyon_spin_rate(uint32 size)
{
    sint32 denominator = (sint32)(size * 12867) / 4096;
    return denominator != 0 ? 16777216 / denominator : 0xFFFFFFFF;
}

static sint32 canyon_abs32(sint32 value)
{
    return value < 0 ? (sint32)(0 - (uint32)value) : value;
}

static uint32 canyon_remove_rock(uint32 module, uint32 object)
{
    uint32 count;
    sub_8001FE8C(module + 0x12A0, object);
    sub_800205F8(object);
    count = r_u32(module + 0x12AC);
    w_u32(module + 0x12AC, count - 1);
    return 0xFFFFFFFF;
}

uint32 sub_80100244(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000244, "CANYNLND.DLL");
    if (mode == 0)
    {
        sint32 point[3];
        SVECTOR normal;
        uint32 y;
        uint32 radius;
        sint32 ground;
        point[0] = r_u32(object + 36);
        y = r_u32(object + 40);
        radius = r_u32(object + 84);
        point[1] = y + radius;
        point[2] = r_u32(object + 44);
        ground = sub_8001D748(object, point, &normal.vx, NULL);
        if (ground < (sint32)((uint32)point[1] + 2048))
        {
            sint32 nx = normal.vx;
            uint32 vx = r_u32(object + 128);
            sint32 ny = normal.vy;
            uint32 vy = r_u32(object + 132);
            sint32 nz = normal.vz;
            uint32 vz = r_u32(object + 136);
            sint32 impact = (sint32)(vx * (uint32)nx + vy * (uint32)ny + vz * (uint32)nz) / 2048;
            uint32 scale;
            sint32 spin_x;
            sint32 spin_z;
            uint32 stopped = 0;
            if (impact < 0)
            {
                sint32 correction = (sint32)((uint32)impact * (uint32)nx) / 4096;
                w_u32(object + 128, vx - correction);
                correction = (sint32)((uint32)impact * (uint32)normal.vy) / 4096;
                vy = r_u32(object + 132);
                w_u32(object + 132, vy - correction);
                correction = (sint32)((uint32)impact * (uint32)normal.vz) / 4096;
                vz = r_u32(object + 136);
                vy = r_u32(object + 132);
                radius = r_u32(object + 84);
                w_u32(object + 136, vz - correction);
                w_u32(object + 132, (sint32)vy / 2);
                w_u32(object + 40, (uint32)ground - radius);
            }
            else
            {
                w_u32(object + 128, vx + nx * 90 / 4096);
                nz = normal.vz;
                vz = r_u32(object + 136);
                w_u32(object + 136, vz + nz * 90 / 4096);
            }
            vz = r_u32(object + 136);
            scale = r_u16(object + 148);
            spin_x = (sint32)((0 - vz) * scale) / 4096;
            vx = r_u32(object + 128);
            spin_z = (sint32)(vx * scale) / 4096;
            w_u16(object + 140, spin_x);
            w_u16(object + 144, spin_z);
            if (normal.vy < -3686)
            {
                sint32 ay = canyon_abs32(r_s32(object + 132));
                sint32 ax = canyon_abs32(r_s32(object + 128));
                sint32 az;
                if (ay < ax)
                    ay = ax;
                az = canyon_abs32(r_s32(object + 136));
                if (az < ay)
                    az = ay;
                if (az < 1068)
                {
                    sub_80020778(object);
                    stopped = 1;
                }
            }
            if (stopped == 0 && impact < -457)
            {
                uint32 voice = sub_8004410C();
                uint32 descriptor = r_u32(object + 88);
                uint32 table = r_u32(descriptor + 8);
                sub_8004483C(voice, table, 0, object + 36);
            }
        }
        else
        {
            w_u32(object + 132, r_u32(object + 132) + 90);
        }
        sub_800172B4(object + 16, object + 16, object + 140);
        {
            uint32 x = r_u32(object + 36);
            uint32 vx = r_u32(object + 128);
            uint32 py = r_u32(object + 40);
            uint32 vy = r_u32(object + 132);
            uint32 z = r_u32(object + 44);
            uint32 vz = r_u32(object + 136);
            uint32 phase = r_u8(object + 9);
            uint32 frame = r_u32(0x80065310);
            w_u32(object + 36, x + vx);
            w_u32(object + 40, py + vy);
            w_u32(object + 44, z + vz);
            if (((frame - phase) & 15) == 0)
                normalize_guest_matrix(object + 16, object + 16);
        }
    }
    else if (mode == 2)
    {
        return canyon_remove_rock(module, object);
    }
    else if (mode == 3)
    {
        uint32 other = r_u32(value);
        uint32 kind = r_u8(other + 4);
        if (kind == 7)
        {
            uint32 radius;
            uint32 model;
            uint32 size;
            uint32 flags;
            if (sub_80022320(object, r_u16(other + 12)) == 0)
                return 0;
            radius = r_u32(object + 84);
            if (radius == 0)
                return canyon_remove_rock(module, object);
            model = r_u32(object + 112);
            w_u32(model + 40, (sint32)radius / 16);
            w_u32(model + 36, (sint32)radius / 16);
            size = (sint32)(r_u32(object + 84) * 2364) / 4096;
            w_u32(object + 84, size);
            radius = canyon_spin_rate(size);
            flags = r_u32(object);
            w_u16(object + 148, radius);
            if ((flags & 0x80) == 0)
                sub_80020744(object);
        }
        else if ((r_u32(object) & 0x80) != 0)
        {
            if (kind == 2)
            {
                uint32 divisor = r_u16(other + 162);
                uint32 ratio = divisor != 0 ? 65536 / divisor : 0xFFFFFFFF;
                uint64 dot = sub_800171D4(object + 128, other + 128);
                if ((sint64)dot <= 0)
                {
                    sint32 force[3];
                    uint32 i;
                    for (i = 0; i < 3; ++i)
                    {
                        sint32 product = (sint32)(r_u32(object + 128 + i * 4) * ratio);
                        force[i] = product < -1048576 ? -1048576 : product > 1048576 ? 1048576 : product;
                    }
                    v8_native_176F8(other, force, object + 36);
                    sub_8002C958(r_u32(value), -100, module + 0x44, 1);
                }
            }
            else
            {
                sint32 nx;
                sint32 ny;
                sint32 nz;
                uint32 vx;
                uint32 vy;
                uint32 vz;
                sint32 impact;
                sub_8001F5A0(object, value);
                nx = r_s16(value + 32);
                vx = r_u32(object + 128);
                ny = r_s16(value + 34);
                vy = r_u32(object + 132);
                nz = r_s16(value + 36);
                vz = r_u32(object + 136);
                impact = (sint32)(vx * (uint32)nx + vy * (uint32)ny + vz * (uint32)nz) / 2048;
                if (impact < 0)
                {
                    sint32 correction = (sint32)((uint32)impact * (uint32)nx) / 4096;
                    w_u32(object + 128, vx - correction);
                    correction = (sint32)((uint32)impact * (uint32)r_s16(value + 34)) / 4096;
                    vy = r_u32(object + 132);
                    w_u32(object + 132, vy - correction);
                    correction = (sint32)((uint32)impact * (uint32)r_s16(value + 36)) / 4096;
                    vz = r_u32(object + 136);
                    w_u32(object + 136, vz - correction);
                }
            }
        }
    }
    return 0;
}

uint32 sub_80100940(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000940, "CANYNLND.DLL");
    if (mode == 7)
    {
        uint32 result = sub_8001D470(128);
        w_u32(result + 88, object);
        w_u16(result + 10, value);
        return result;
    }
    if (mode == 1)
    {
        w_u32(object, r_u32(object) | 0x22);
    }
    else if (mode == 9 && (r_u32(object) & 1) == 0)
    {
        uint32 descriptor = r_u32(object + 88);
        uint32 kind = r_u16(object + 10);
        uint32 child = sub_8001AC44(descriptor, kind, 152, 0);
        uint32 random = sub_80017160();
        sint32 angle = r_s16(object + 66) + ((sint32)(random << 8) >> 15) - 128;
        uint32 size;
        uint32 flags;
        uint32 health;
        uint32 x;
        uint32 y;
        uint32 z;
        uint32 table;
        sint32 sine;
        sint32 cosine;
        uint32 voice;
        uint32 count;
        sub_8001DC1C(child);
        size = (sint32)(r_u32(child + 84) * 2364) / 4096;
        w_u32(child + 84, size);
        w_u16(child + 6, 1000);
        random = sub_80017160();
        w_u8(child + 9, random);
        flags = r_u32(child);
        health = r_u16(object + 14);
        w_u32(child, flags | 0x488);
        w_u16(child + 14, health);
        w_u16(child + 12, health);
        x = r_u32(object + 72);
        y = r_u32(object + 76);
        z = r_u32(object + 80);
        w_u32(child + 72, x);
        w_u32(child + 76, y);
        w_u32(child + 80, z);
        w_u32(child + 100, module + 0x244);
        w_u32(child + 132, 0xFFFFF415);
        table = 0x800607B4 + (((uint32)angle & 4095) << 2);
        sine = r_s16(table);
        w_u32(child + 128, sine * 3051 / 4096);
        cosine = r_s16(table + 2);
        size = r_u32(child + 84);
        w_u32(child + 136, cosine * 3051 / 4096);
        w_u16(child + 148, canyon_spin_rate(size));
        sub_8003E76C(child, object);
        sub_8001D708(child);
        sub_800202F4(child);
        sub_8001B0C4(child);
        voice = sub_8004410C();
        sub_8004483C(voice, r_u32(0x800658FC), 9, child + 36);
        sub_80020890(object, 300);
        sub_8001FE50(module + 0x12A0, child);
        count = r_u32(module + 0x12AC);
        w_u32(module + 0x12AC, count + 1);
    }
    return 0;
}
