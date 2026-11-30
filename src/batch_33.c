#include "batch.h"
#include <stdlib.h>

static uint32 rotate_loaded_long(uint32 source, const sint32 *host_source, uint32 destination)
{
    uint32 input[3];
    uint32 high[3];
    uint32 low[3];
    uint32 i;
    for (i = 0; i < 3; ++i)
        input[i] = host_source != NULL ? host_source[i] : r_u32(source + i * 4);
    for (i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, (sint32)input[i] >> 15);
    xport_gte_execute(0x41E012);
    for (i = 0; i < 3; ++i)
        high[i] = xport_gte_read_data(25 + i);
    for (i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, input[i] & 0x7FFF);
    xport_gte_execute(0x49E012);
    for (i = 0; i < 3; ++i)
        low[i] = xport_gte_read_data(25 + i);
    for (i = 0; i < 3; ++i)
        w_u32(destination + i * 4, low[i] + (high[i] << 3));
    return destination;
}

uint32 sub_80043248(uint32 source, uint32 destination)
{
    FUNCTION_MARKER(0x80043248, "SLUS_005.10");
    return rotate_loaded_long(source, NULL, destination);
}

uint32 v8_native_43248(const sint32 *source, uint32 destination)
{
    return rotate_loaded_long(0, source, destination);
}

static void wildwest_copy_matrix_words(uint32 destination, uint32 source)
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

uint32 sub_8010178C(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x0000178C, "WILDWEST.DLL");
    if (mode >= 7)
        return 0;
    target = r_u32(module + 0x218 + mode * 4);
    switch (target - module)
    {
        case 0x17CC:
            if (r_u32(object + 60) == 0)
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
                    sint32 drag;
                    if (impact < 0)
                    {
                        sint32 correction = (sint32)((uint32)impact * (uint32)nx) / 4096;
                        uint32 adjusted;
                        w_u32(object + 128, vx - correction);
                        correction = (sint32)((uint32)impact * (uint32)normal.vy) / 4096;
                        vy = r_u32(object + 132);
                        adjusted = vy - correction;
                        w_u32(object + 132, (sint32)(adjusted * 3) / 4);
                        correction = (sint32)((uint32)impact * (uint32)normal.vz) / 4096;
                        vz = r_u32(object + 136);
                        radius = r_u32(object + 84);
                        w_u32(object + 136, vz - correction);
                        w_u32(object + 40, (uint32)ground - radius);
                        if (impact < -457)
                        {
                            uint32 asset = r_u32(object + 88);
                            sub_80044AC8(r_u32(asset + 8), 3, object + 36);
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
                    vx = r_u32(object + 128);
                    w_u16(object + 144, spin_z);
                    drag = (sint32)(vx * 15) / 16;
                    vy = r_u32(object + 132);
                    w_u32(object + 128, drag);
                    drag = (sint32)(vy * 15) / 16;
                    vz = r_u32(object + 136);
                    w_u32(object + 132, drag);
                    w_u32(object + 136, (sint32)(vz * 15) / 16);
                }
                else
                {
                    uint32 vx = r_u32(object + 128);
                    uint32 vy = r_u32(object + 132);
                    sint32 drag = (sint32)(vx * 31) / 32;
                    w_u32(object + 132, vy + 90);
                    vy = r_u32(object + 132);
                    w_u32(object + 128, drag);
                    drag = (sint32)(vy * 31) / 32;
                    {
                        uint32 vz = r_u32(object + 136);
                        w_u32(object + 132, drag);
                        w_u32(object + 136, (sint32)(vz * 31) / 32);
                    }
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
                    w_u32(object + 136, vz - 128);
                    if (((clock - phase) & 15) == 0)
                        normalize_guest_matrix(object + 16, object + 16);
                }
                {
                    uint32 z = r_u32(object + 44);
                    uint32 limit = r_u32(0x80065B3C);
                    if (z < limit)
                    {
                        sub_8001D708(object);
                        w_u32(object + 128, 0);
                        w_u32(object + 132, 0);
                        w_u32(object + 136, 0);
                        w_u16(object + 140, 0);
                        w_u16(object + 142, 0);
                        w_u16(object + 144, 0);
                    }
                }
            }
            return 0;
        case 0x1B84:
        {
            uint32 other = r_u32(value);
            uint32 kind = r_u8(other + 4);
            if (kind == 2 && (r_u32(object) & 1) == 0)
            {
                sint32 delta[3];
                uint32 a = r_u32(object + 36);
                uint32 b = r_u32(other + 36);
                uint32 random;
                delta[0] = a - b;
                a = r_u32(object + 40);
                b = r_u32(other + 40);
                delta[1] = a - b;
                a = r_u32(object + 44);
                b = r_u32(other + 44);
                delta[2] = a - b;
                sub_8004366C(other + 16);
                v8_native_43248(delta, object + 36);
                MulRotMatrix0PSX(object + 16, object + 16);
                sub_8001FE8C(0x80065A18, object);
                sub_8001D4F0(other, object);
                w_u32(other + 220, r_u32(other + 220) << 2);
                random = sub_80017160();
                sub_80020890(object, ((sint32)(random * 360) >> 15) + 360);
                return 1;
            }
            else
            {
                sint32 nx;
                uint32 vx;
                sint32 ny;
                uint32 vy;
                sint32 nz;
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
                    uint32 random = sub_80017160();
                    sint32 correction;
                    nx = r_s16(value + 32) + (sint32)(random & 255);
                    correction = (sint32)((uint32)impact * (uint32)nx) / 4096;
                    vx = r_u32(object + 128);
                    w_u32(object + 128, vx - correction);
                    ny = r_s16(value + 34);
                    correction = (sint32)((uint32)impact * (uint32)ny) / 4096;
                    vy = r_u32(object + 132);
                    w_u32(object + 132, vy - correction);
                    nz = r_s16(value + 36);
                    correction = (sint32)((uint32)impact * (uint32)nz) / 4096;
                    vz = r_u32(object + 136);
                    w_u32(object + 136, vz - correction);
                }
            }
        }
            /* fall through to the original shared detach entry */
        case 0x1D6C:
            if (r_u32(object + 60) != 0)
            {
                uint32 parent = sub_8001D5A0(object);
                sint32 state = r_s32(parent + 220);
                uint32 matrix;
                uint32 detached;
                w_u32(parent + 220, state / 4);
                matrix = sub_8001D624(object);
                wildwest_copy_matrix_words(object + 16, matrix);
                wildwest_copy_matrix_words(object + 32, matrix + 16);
                detached = sub_8001D564(object);
                sub_8001FE50(0x80065A18, detached);
                sub_80020890(object, 120);
            }
            return 0;
        case 0x1E14:
            return 152;
        case 0x1E1C:
        {
            uint32 radius = r_u32(object + 84);
            uint32 flags = r_u32(object);
            sint32 size = (sint32)(radius * 2364) / 4096;
            sint32 denominator;
            w_u32(object, flags | 0x80);
            w_u32(object + 84, size);
            denominator = (sint32)((uint32)size * 12867) / 4096;
            w_u16(object + 148, denominator != 0 ? 16777216 / denominator : -1);
        }
            return 0;
        case 0x1E9C:
            return 0;
        default:
            abort();
    }
}
