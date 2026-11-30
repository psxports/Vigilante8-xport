#include "batch.h"

uint32 sub_8003FF28(uint32 object)
{
    uint32 parent, matrix, flags, relocated, child, component, random, x, y, z;
    MATRIX *parent_matrix, *object_matrix;
    FUNCTION_MARKER(0x8003FF28, "SLUS_005.10");
    parent = sub_8001D5A0(object);
    matrix = sub_8001D624(parent);
    sub_800203FC(object);
    parent_matrix = psx_addr(matrix, sizeof(MATRIX));
    object_matrix = psx_addr(object + 16, sizeof(MATRIX));
    CompMatrixLV(parent_matrix, object_matrix, object_matrix);
    sub_8001D564(object);
    flags = r_u32(object);
    w_u8(object + 4, 1);
    w_u32(object + 100, 0x8003EAB0);
    w_u32(object, (flags | 0x80) & 0xFFFFBFFF);
    relocated = sub_80045134(object, 148);
    child = r_u32(relocated + 56);
    if (child != 0)
        w_u32(child + 60, relocated);
    component = r_u32(relocated + 72) << 9;
    w_u32(relocated + 136, (sint32)component >> 12);
    component = r_u32(relocated + 76) << 9;
    w_u32(relocated + 140, (sint32)component >> 12);
    component = r_u32(relocated + 80) << 9;
    w_u32(relocated + 144, (sint32)component >> 12);
    random = sub_80017160();
    w_u16(relocated + 128, random & 0xFF);
    random = sub_80017160();
    w_u16(relocated + 130, random & 0xFF);
    random = sub_80017160();
    w_u16(relocated + 132, random & 0xFF);
    x = r_u32(relocated + 36);
    y = r_u32(relocated + 40);
    z = r_u32(relocated + 44);
    w_u32(relocated + 72, x);
    w_u32(relocated + 76, y);
    w_u32(relocated + 80, z);
    w_u8(relocated + 135, 2);
    sub_80043358(matrix, relocated + 136, relocated + 136);
    sub_8002036C(relocated, relocated + 128);
    return relocated;
}

uint32 sub_8004007C(uint32 object, uint32 mode)
{
    uint32 index, asset, child, random, next, lifetime, x, y, z, velocity_x, velocity_y, velocity_z;
    uint32 detached;
    FUNCTION_MARKER(0x8004007C, "SLUS_005.10");
    if (mode == 1)
    {
        for (index = 0; index < 8; ++index)
        {
            asset = r_u32(0x800737D8);
            child = sub_8001AC44(asset, 21, 148, 8);
            w_u32(child + 44, 0);
            w_u32(child + 40, 0);
            w_u32(child + 36, 0);
            random = sub_80017160();
            w_u32(child + 136, ((sint32)(random << 11) >> 15) - 1024);
            random = sub_80017160();
            w_u32(child + 140, -((sint32)(random << 12) >> 15));
            random = sub_80017160();
            w_u32(child + 144, ((sint32)(random << 11) >> 15) - 1024);
            w_u32(child, 16);
            random = sub_80017160();
            w_u8(child + 134, ((sint32)(random << 3) >> 15) + 24);
            sub_8001D4F0(object, child);
        }
        return 0;
    }
    if (mode == 5)
    {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    if (mode != 0)
        return 0;
    child = r_u32(object + 56);
    while (child != 0)
    {
        lifetime = r_u8(child + 134);
        next = r_u32(child + 52);
        lifetime -= 1;
        w_u8(child + 134, lifetime);
        if ((lifetime & 0xFF) != 0)
        {
            x = r_u32(child + 36);
            velocity_x = r_u32(child + 136);
            w_u32(child + 36, x + velocity_x);
            y = r_u32(child + 40);
            velocity_y = r_u32(child + 140);
            z = r_u32(child + 44);
            w_u32(child + 40, y + velocity_y);
            velocity_z = r_u32(child + 144);
            w_u32(child + 44, z + velocity_z);
            velocity_y = r_u32(child + 140);
            w_u32(child + 140, velocity_y + 56);
        }
        else
        {
            detached = sub_8001D564(child);
            sub_8001AF48(child, detached);
        }
        child = next;
    }
    return 0;
}

uint32 sub_8004035C(uint32 object)
{
    uint32 read_pool, write_pool, head;
    FUNCTION_MARKER(0x8004035C, "SLUS_005.10");
    read_pool = r_u32(object + 120);
    write_pool = r_u32(object + 120);
    head = r_u32(read_pool);
    w_u32(object + 52, head);
    w_u32(write_pool, object);
    return head;
}

uint32 sub_800403C0(uint32 object, uint32 mode)
{
    uint32 detached;
    FUNCTION_MARKER(0x800403C0, "SLUS_005.10");
    if (mode != 5)
        return 0;
    if (r_u32(object + 60) != 0)
    {
        detached = sub_8001D564(object);
        sub_800203FC(detached);
    }
    else
        sub_800204A4(object);
    sub_8004035C(object);
    return 0xFFFFFFFF;
}
