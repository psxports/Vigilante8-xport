#include "batch.h"

uint32 sub_80033C74(uint32 object, uint32 mode)
{
    uint32 x, z, radius, first_x, last_x, first_z, last_z;
    uint32 grid_x, grid_z, counter, cell, value, active = 0;
    FUNCTION_MARKER(0x80033C74, "SLUS_005.10");
    if (mode != 2) return 0;
    x = r_u32(object + 72);
    radius = r_u32(object + 84);
    z = r_u32(object + 80);
    first_x = (x - radius + 65535) >> 16;
    last_x = (x + radius) >> 16;
    first_z = (z - radius + 65535) >> 16;
    last_z = (z + radius) >> 16;
    counter = object + 128;
    for (grid_x = first_x; grid_x <= last_x; ++grid_x) {
        for (grid_z = first_z; grid_z <= last_z; ++grid_z) {
            value = r_u16(counter);
            counter += 2;
            if (value != 0) {
                value = r_u16(counter - 2);
                w_u16(counter - 2, value - 1);
                cell = r_u32(0x800911A0 + ((grid_x >> 6) << 7) + ((grid_z >> 6) << 2));
                cell += ((grid_x & 63) << 7) + ((grid_z & 63) << 1);
                value = r_u16(cell);
                active = 1;
                w_u16(cell, value - 1);
            }
        }
    }
    sub_800422D8(x, z, radius, 1);
    if (active == 0) {
        sub_80045088(object);
        return 0xFFFFFFFF;
    }
    sub_80020890(object, 60);
    return 0;
}

uint32 sub_80033DB4(uint32 x, uint32 z, uint32 radius, sint32 intensity)
{
    uint32 first_x, last_x, first_z, last_z, grid_x, grid_z;
    uint32 object, counter, value, radius_squared, row_squared, distance_squared;
    uint32 numerator, amount, cell;
    sint32 scale;
    FUNCTION_MARKER(0x80033DB4, "SLUS_005.10");
    value = x - radius + 65535;
    first_x = (sint32)value / 65536;
    value = x + radius;
    last_x = (sint32)value / 65536;
    value = z - radius + 65535;
    first_z = (sint32)value / 65536;
    value = z + radius;
    last_z = (sint32)value / 65536;
    object = sub_8001D470(2 * (last_x - first_x + 1) * (last_z - first_z + 1) + 128);
    w_u32(object + 72, x);
    w_u32(object + 80, z);
    w_u32(object + 100, 0x80033C74);
    value = (sint32)radius >> 8;
    radius_squared = value * value;
    counter = object + 128;
    w_u32(object + 84, radius);
    scale = intensity / 2048;
    for (grid_x = first_x; grid_x <= last_x; ++grid_x) {
        if (first_z > last_z) continue;
        value = (sint32)((grid_x << 16) - x) >> 8;
        row_squared = value * value;
        for (grid_z = first_z; grid_z <= last_z; ++grid_z) {
            if (r_s16(sub_80029C64(grid_x, grid_z) + 22) != 0) {
                w_u16(counter, 0);
            } else {
                value = (sint32)((grid_z << 16) - z) >> 8;
                distance_squared = row_squared + value * value;
                if ((sint32)radius_squared < (sint32)distance_squared) {
                    w_u16(counter, 0);
                } else {
                    numerator = (radius_squared - distance_squared) * scale;
                    if (radius_squared == 0) amount = (sint32)numerator < 0 ? 1 : 0xFFFFFFFF;
                    else if (radius_squared == 0xFFFFFFFF && numerator == 0x80000000) amount = numerator;
                    else amount = (sint32)numerator / (sint32)radius_squared;
                    cell = r_u32(0x800911A0 + ((grid_z >> 6) << 2) + ((grid_x >> 6) << 7));
                    cell += ((grid_x & 63) << 7) + ((grid_z & 63) << 1);
                    value = r_u16(cell);
                    w_u16(cell, (value + amount) & 2047);
                    w_u16(counter, amount);
                }
            }
            counter += 2;
        }
    }
    sub_800422D8(x, z, radius, 1);
    return sub_80020890(object, 60);
}
