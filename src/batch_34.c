#include "batch.h"

static void ski_copy_four(uint32 destination, uint32 source)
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

uint32 sub_80101050(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x00001050, "SKIRESRT.DLL");
    if (mode == 0)
    {
        if ((r_u32(object) & 1) != 0)
        {
            sint32 vx = r_s32(object + 128);
            uint32 x = r_u32(object + 36);
            sint32 vy = r_s32(object + 132);
            uint32 y;
            sint32 vz;
            uint32 z;
            w_u32(object + 36, x + vx / 128);
            y = r_u32(object + 40);
            vz = r_s32(object + 136);
            w_u32(object + 40, y + vy / 128);
            z = r_u32(object + 44);
            w_u32(object + 44, z + vz / 128);
        }
        else
        {
            uint32 parent = r_u32(object + 120);
            uint16 phase = r_u16(parent + 70);
            uint32 x;
            uint32 y;
            uint32 z;
            uint32 flags;
            ski_copy_four(object + 16, parent + 16);
            ski_copy_four(object + 32, parent + 32);
            x = r_u32(parent + 36);
            y = r_u32(parent + 40);
            z = r_u32(parent + 44);
            w_u32(object + 72, x);
            w_u32(object + 76, y);
            w_u32(object + 80, z);
            w_u32(object + 40, r_u32(object + 40) + 0x15000);
            if (r_u16(parent + 10) == 44 && (sint16)phase <= 0x6000)
            {
                uint32 fresh_phase = r_u16(parent + 70);
                if (fresh_phase <= 0xE000)
                {
                    sint32 identity = r_s16(object + 6);
                    uint32 controller = 0x80065C28 + ~(uint32)identity * 24;
                    if ((r_u32(controller + 8) & 0x1000000) == 0 || fresh_phase <= 0x1000 || (sint16)phase < -0x6FFF)
                        return 0;
                }
            }
            flags = r_u32(parent);
            w_u32(parent + 128, 0);
            w_u32(parent, flags | 0x20);
            sub_80020890(parent, 120);
            sub_80031294(object);
            flags = r_u32(object);
            w_u32(object + 128, 0);
            w_u32(object, (flags & 0xFEFFFFDD) | 8);
            w_u32(object + 132, 1525);
            w_u32(object + 136, (sint16)phase < 0 ? -292864 : 292864);
            (void)r_u32(object + 136);
        }
    }
    else if (mode == 2)
    {
        uint32 flags = r_u32(object);
        uint32 controller = r_u32(0x800659FC);
        w_u32(object, flags | 2);
        w_u16(controller + 162, 60);
    }
    return 0;
}

uint32 sub_80101A94(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00001A94, "SKIRESRT.DLL");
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
            sint32 position_z;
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
                w_u32(object + 136, vz - correction);
                radius = r_u32(object + 84);
                w_u32(object + 132, (sint32)vy / 4);
                w_u32(object + 40, (uint32)ground - radius);
                if (impact < 457)
                {
                    uint32 voice;
                    uint32 asset;
                    v8_native_3FD24(point, 17);
                    voice = sub_8004410C();
                    asset = r_u32(object + 88);
                    sub_8004483C(voice, r_u32(asset + 8), 4, object + 36);
                }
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
            position_z = r_s32(object + 44);
            w_u16(object + 144, spin_z);
            if (position_z <= 0x3B5FFFF)
            {
                uint32 controller;
                uint32 count;
                sub_8003FD24(object + 36, 17);
                sub_800205F8(object);
                controller = r_u32(0x800659FC);
                count = r_u32(controller + 148);
                w_u32(controller + 148, count - 1);
                return 0xFFFFFFFF;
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
            uint32 clock = r_u32(0x80065310);
            w_u32(object + 36, x + vx);
            w_u32(object + 40, py + vy);
            w_u32(object + 44, z + vz);
            if (((clock - phase) & 15) == 0)
                normalize_guest_matrix(object + 16, object + 16);
        }
    }
    else if (mode == 3)
    {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) == 2)
        {
            uint32 divisor = r_u16(other + 162);
            uint32 ratio = divisor != 0 ? 204800 / divisor : 0xFFFFFFFF;
            sint32 force[3];
            uint32 i;
            uint32 flags;
            for (i = 0; i < 3; ++i)
            {
                sint32 product = r_u32(object + 128 + i * 4) * ratio;
                force[i] = product < -1048576 ? -1048576 : product > 1048576 ? 1048576 : product;
            }
            v8_native_176F8(other, force, object + 36);
            flags = r_u32(object);
            if ((flags & 0x10000) == 0)
            {
                w_u32(object, flags | 0x10000);
                sub_8002C958(other, -250, module + 0x148, 1);
            }
        }
    }
    return 0;
}
