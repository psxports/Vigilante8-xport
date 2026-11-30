#include "batch.h"

uint32 sub_8001A5B4(uint32 allocation, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x8001A5B4, "SLUS_005.10");
    sub_80045088(allocation);
    return incoming_v0;
}

uint32 sub_8001FFB4(uint32 list, uint32 kind)
{
    FUNCTION_MARKER(0x8001FFB4, "SLUS_005.10");
    return sub_8001FF58(list, kind, 0);
}

uint32 sub_800204A4(uint32 object)
{
    FUNCTION_MARKER(0x800204A4, "SLUS_005.10");
    sub_8001FE8C(0x80065A18, object);
    return sub_800203FC(object);
}

uint32 sub_80040E18(uint32 allocation, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x80040E18, "SLUS_005.10");
    sub_80045088(allocation);
    return incoming_v0;
}

uint32 sub_80041DA0(uint32 resource)
{
    uint32 cursor, pair, owner_match, other, model, allocation, result;
    sint32 count, index;
    FUNCTION_MARKER(0x80041DA0, "SLUS_005.10");
    count = r_s16(resource + 18);
    if (count > 0) {
        index = 0;
        cursor = resource;
        do {
            pair = r_u32(cursor + 28);
            owner_match = r_u32(pair + 4) == resource;
            other = r_u32(pair + (1 - owner_match) * 4);
            if (other == 0)
                sub_80045088(pair);
            else
                w_u32(pair + owner_match * 4, 0);
            count = r_s16(resource + 18);
            ++index;
            cursor += 4;
        } while (index < count);
    }
    model = r_u32(resource + 24);
    result = model;
    if (model != 0) {
        allocation = r_u32(model + 8);
        sub_80045088(allocation);
        result = sub_8001BDDC(r_u32(resource + 24), model);
    }
    sub_80045088(resource);
    return result;
}

uint32 sub_80041E80(void)
{
    uint32 node, previous, next, table, item, allocation, offset, result;
    sint32 count, index;
    sint32 more;
    FUNCTION_MARKER(0x80041E80, "SLUS_005.10");
    while (r_u32(0x80065BD0) != 0x80065BC8) {
        node = r_u32(0x80065BC8);
        previous = r_u32(node + 4);
        next = r_u32(node);
        w_u32(next + 4, previous);
        w_u32(previous, next);
        sub_80040E18(node, next);
    }
    count = r_s32(0x80065BC4);
    if (count > 0) {
        index = 0;
        do {
            table = r_u32(0x80065BD8);
            item = r_u32(table + ((uint32)index << 2));
            ++index;
            sub_80041DA0(item);
            count = r_s32(0x80065BC4);
        } while (index < count);
    }
    allocation = r_u32(0x80065BD8);
    if (allocation != 0)
        sub_80045088(allocation);
    count = r_s32(0x80065BC0);
    result = count;
    if (count > 0) {
        index = 0;
        offset = 0;
        do {
            table = r_u32(0x80065BD4);
            item = table + offset;
            if (r_u16(item) != 0) {
                allocation = r_u32(item + 12);
                if (allocation != 0)
                    sub_80045088(allocation);
                table = r_u32(0x80065BD4);
                allocation = r_u32(table + offset + 16);
                if (allocation != 0)
                    sub_80045088(allocation);
            }
            count = r_s32(0x80065BC0);
            ++index;
            more = index < count;
            offset += 52;
        } while (more);
        result = 0;
    }
    allocation = r_u32(0x80065BD4);
    if (allocation != 0)
        sub_80045088(allocation);
    return result;
}
