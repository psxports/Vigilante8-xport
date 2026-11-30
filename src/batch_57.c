#include "batch.h"

uint32 sub_80018FC0(uint32 table)
{
    uint32 index, descriptor, last, tag;
    FUNCTION_MARKER(0x80018FC0, "SLUS_005.10");
    index = r_u32(0x80065308);
    descriptor = r_u32(table + (index << 2));
    last = r_u32(descriptor);
    tag = r_u32(last);
    w_u32(last, tag | 0xFFFFFF);
    return DrawOTagPSX(descriptor + 4);
}

uint32 sub_80018FC4(uint32 table, uint32 incoming_v0)
{
    uint32 descriptor, last, tag;
    FUNCTION_MARKER(0x80018FC4, "SLUS_005.10");
    descriptor = r_u32(table + (incoming_v0 << 2));
    last = r_u32(descriptor);
    tag = r_u32(last);
    w_u32(last, tag | 0xFFFFFF);
    return DrawOTagPSX(descriptor + 4);
}

uint32 sub_8001A5D4(uint32 link, uint32 descriptor)
{
    uint32 packet, previous, tag;
    FUNCTION_MARKER(0x8001A5D4, "SLUS_005.10");
    packet = r_u32(descriptor);
    previous = r_u32(link);
    w_u32(link, (descriptor + 4) & 0xFFFFFF);
    tag = ((uint32)r_u8(packet + 3) << 24) | previous;
    w_u32(packet, tag);
    return tag;
}

uint32 sub_800217E0(uint32 object)
{
    FUNCTION_MARKER(0x800217E0, "SLUS_005.10");
    return sub_800210A4(r_u32(0x80065A00), object);
}

uint32 sub_800217E8(uint32 tree, uint32 object)
{
    FUNCTION_MARKER(0x800217E8, "SLUS_005.10");
    return sub_800210A4(tree, object);
}

uint32 sub_80021810(uint32 tree, sint32 kind)
{
    FUNCTION_MARKER(0x80021810, "SLUS_005.10");
    return sub_8002111C(tree, kind, 0);
}
