#include "batch.h"

static void sample_terrain_vertex(uint32 object, uint32 vertex)
{
    sint32 offset_x = r_s16(vertex + 32);
    uint32 origin_x = r_u32(object + 12);
    sint32 offset_z = r_s16(vertex + 36);
    uint32 origin_z = r_u32(object + 20);
    uint32 x = origin_x + ((uint32)offset_x << 8);
    uint32 z = origin_z + ((uint32)offset_z << 8);
    uint32 height = sub_80025400(x, z);
    uint32 origin_y = r_u32(object + 16);
    uint32 cell_x;
    uint32 cell_z;
    uint32 cell;
    uint32 material;
    w_u16(vertex + 34, (sint32)(height - origin_y) >> 8);
    cell_x = (sint32)x / 65536;
    cell_z = (sint32)z / 65536;
    cell = r_u32(0x800911A0 + ((cell_z >> 6) << 2) + ((cell_x >> 6) << 7));
    material = r_u16(cell + ((cell_z & 63) << 1) + ((cell_x & 63) << 7));
    w_u16(vertex + 38, (material >> 11) << 2);
}

uint32 sub_80041D40(uint32 object_count, uint32 index_count)
{
    uint32 objects;
    uint32 indices;
    FUNCTION_MARKER(0x80041D40, "SLUS_005.10");
    w_u32(0x80065BC8, 0x80065BCC);
    w_u32(0x80065BCC, 0);
    w_u32(0x80065BD0, 0x80065BC8);
    w_u32(0x80065BC0, object_count);
    objects = sub_8001178C(object_count, 52);
    w_u32(0x80065BD4, objects);
    w_u32(0x80065BC4, index_count);
    indices = sub_8001178C(index_count, 4);
    w_u32(0x80065BD8, indices);
    return indices;
}

uint32 sub_800420F4(uint32 object)
{
    uint32 count;
    uint32 iteration = 0;
    uint32 vertex = object;
    FUNCTION_MARKER(0x800420F4, "SLUS_005.10");
    count = r_u32(object + 28);
    if ((sint32)count < 0) return count;
    for (;;) {
        sample_terrain_vertex(object, vertex);
        sample_terrain_vertex(object, vertex + 8);
        count = r_u32(object + 28);
        iteration += 1;
        vertex += 16;
        if ((sint32)count < (sint32)iteration) return 1;
    }
}

uint32 sub_800422D8(uint32 x, uint32 z, uint32 radius, uint32 incoming_v0)
{
    uint32 object;
    uint32 next;
    uint32 result = incoming_v0;
    FUNCTION_MARKER(0x800422D8, "SLUS_005.10");
    object = r_u32(0x80065BC8);
    next = r_u32(object);
    while (next != 0) {
        uint32 delta_z = r_u32(object + 20);
        uint32 delta_x = r_u32(object + 12);
        uint32 extent;
        delta_z -= z;
        if ((sint32)delta_z < 0) delta_z = 0 - delta_z;
        delta_x -= x;
        if ((sint32)delta_x < 0) delta_x = 0 - delta_x;
        if ((sint32)delta_z < (sint32)delta_x) delta_z = delta_x;
        extent = r_u32(object + 24);
        result = (sint32)delta_z < (sint32)(extent + radius);
        if (result != 0) result = sub_800420F4(object);
        object = next;
        next = r_u32(next);
    }
    return result;
}
