#include "batch.h"

static void advance_particle_position(uint32 object)
{
    uint32 x, y, z, velocity_x, velocity_y, velocity_z;
    x = r_u32(object + 36);
    velocity_x = r_u32(object + 136);
    y = r_u32(object + 40);
    velocity_y = r_u32(object + 140);
    z = r_u32(object + 44);
    velocity_z = r_u32(object + 144);
    w_u32(object + 36, x + velocity_x);
    w_u32(object + 40, y + velocity_y);
    w_u32(object + 44, z + velocity_z);
}

uint32 sub_80040470(uint32 object, uint32 mode)
{
    uint32 pool, head;
    FUNCTION_MARKER(0x80040470, "SLUS_005.10");
    if (mode != 5)
        return 0;
    sub_8001D564(object);
    pool = r_u32(object + 120);
    head = r_u32(pool);
    w_u32(object + 52, head);
    w_u32(pool, object);
    return 0xFFFFFFFF;
}

uint32 sub_800404C4(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x800404C4, "SLUS_005.10");
    if (mode == 0)
        advance_particle_position(object);
    else if (mode == 5)
    {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_80040894(uint32 object, uint32 mode)
{
    uint32 parent, matrix, count, random, asset, kind, child, table, spread, product, velocity;
    sint32 sine, cosine;
    MATRIX *source, *destination;
    FUNCTION_MARKER(0x80040894, "SLUS_005.10");
    if (mode != 0)
    {
        if (mode == 2)
            w_u16(object + 128, 0xFFFF);
        return 0;
    }
    if ((r_u32(object) & 0x20000) != 0)
    {
        parent = sub_8001D5A0(object);
        matrix = sub_8001D624(parent);
        source = psx_addr(matrix, 18);
        destination = psx_addr(object + 16, 18);
        TransposeMatrix(source, destination);
    }
    count = r_u16(object + 128) - 1;
    w_u16(object + 128, count);
    if ((count & 0xFFFF) == 0xFFFF)
    {
        random = sub_80017160();
        asset = r_u32(object + 152);
        kind = r_u16(object + 150);
        child = sub_8001AC44(asset, kind, 160, 8);
        w_u32(child, r_u32(child) | 0x410);
        table = 0x800607B4 + (random & 0xFFF) * 4;
        sine = r_s16(table);
        spread = r_u32(object + 132);
        product = spread * sine;
        w_u32(child + 136, (sint32)product / 4096);
        cosine = r_s16(table + 2);
        spread = r_u32(object + 132);
        product = spread * cosine;
        w_u32(child + 144, (sint32)product / 4096);
        random = sub_80017160();
        velocity = r_u32(object + 136);
        product = random * velocity;
        w_u32(child + 44, 0);
        w_u32(child + 40, 0);
        w_u32(child + 36, 0);
        w_u32(child + 100, 0x8004042C);
        w_u32(child + 140, velocity + ((sint32)product >> 15));
        sub_8001D4F0(object, child);
        count = r_u16(object + 130);
        w_u16(object + 128, count);
    }
    child = r_u32(object + 56);
    if (child == 0)
    {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    do
    {
        advance_particle_position(child);
        child = r_u32(child + 52);
    } while (child != 0);
    return 0;
}
