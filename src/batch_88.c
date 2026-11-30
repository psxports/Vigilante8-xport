#include "batch.h"

uint32 sub_8001ADD0(uint32 object, uint32 asset, uint32 kind, uint32 flags)
{
    uint32 part, encoded, value, root, table, child;
    sint32 signed_kind, index;
    FUNCTION_MARKER(0x8001ADD0, "SLUS_005.10");
    part = r_u32(asset) + (kind & 0xFFFF) * 28 + 28;
    signed_kind = r_s16(part);
    encoded = r_u16(part);
    if (signed_kind >= 0)
        value = sub_8001B49C(asset, encoded & 0x7FF, part);
    else
        value = 0;
    w_u32(object + 48, value);
    index = r_s16(part + 2);
    value = 0;
    if (index >= 0) {
        root = r_u32(asset);
        table = r_u32(root + 12);
        value = r_u32(table + index * 4);
    }
    w_u32(object + 92, value);
    w_u32(object + 88, asset);
    w_u16(object + 10, kind);
    if ((flags & 8) != 0)
        value = sub_8001AB98(asset, kind & 0xFFFF);
    else
        value = 0;
    w_u32(object + 96, value);
    w_u16(object + 70, r_u16(0x800659D0));
    if ((flags & 1) != 0 && r_u16(part + 24) != 0xFFFF) {
        child = sub_8001AC44(asset, r_u16(part + 24), 128, flags);
        w_u32(object + 52, child);
        w_u32(child + 60, object);
    } else
        w_u32(object + 52, 0);
    if ((flags & 2) == 0 && r_u16(part + 26) != 0xFFFF) {
        child = sub_8001AC44(asset, r_u16(part + 26), 128, flags | 1);
        w_u32(object + 56, child);
        w_u32(child + 60, object);
    } else
        w_u32(object + 56, 0);
    w_u32(object + 60, 0);
    return object;
}

uint32 sub_8001B448(uint32 asset, uint32 index)
{
    uint32 descriptor;
    uint16 next;
    FUNCTION_MARKER(0x8001B448, "SLUS_005.10");
    descriptor = asset + (index & 0xFFFF) * 12 + 12;
    next = r_u16(descriptor) - 1;
    w_u16(descriptor, next);
    if (next != 0)
        return 1;
    w_u16(descriptor, 1);
    return sub_8001884C(descriptor);
}

uint32 sub_80020210(uint32 list, uint32 required, uint32 excluded, uint32 position)
{
    uint32 current, next, object, flags, distance;
    uint32 nearest = 0, minimum = 0xFFFFFFFF;
    FUNCTION_MARKER(0x80020210, "SLUS_005.10");
    current = r_u32(list);
    next = r_u32(current);
    while (next != 0) {
        object = r_u32(current + 8);
        if (r_s16(object + 6) >= 32) {
            flags = r_u32(object);
            if ((flags & required) != 0 && (flags & excluded) == 0) {
                distance = sub_80016AAC(position, object + 72);
                if (distance < minimum) {
                    minimum = distance;
                    nearest = object;
                }
            }
        }
        current = next;
        next = r_u32(next);
    }
    return nearest;
}

uint32 sub_8002A1E8(uint32 screen, uint32 ordering, uint32 packet, uint32 polygon, uint32 incoming_t1, uint32 *native_ordering)
{
    uint32 buffer, count, old_head, tag;
    uint32 entry = incoming_t1;
    FUNCTION_MARKER(0x8002A1E8, "SLUS_005.10");
    buffer = r_u32(0x80065308) != 0 ? 0x800A2324 : 0x800A1E20;
    count = r_u32(buffer);
    if ((sint32)count < 64) {
        entry = buffer + count * 20 + 4;
        w_u32(buffer, count + 1);
    }
    w_u32(entry + 8, screen);
    w_u32(entry + 12, polygon);
    w_u32(entry + 16, packet);
    old_head = native_ordering != NULL ? *native_ordering : r_u32(ordering);
    if (native_ordering != NULL)
        *native_ordering = entry & 0xFFFFFF;
    else
        w_u32(ordering, entry & 0xFFFFFF);
    tag = r_u8(entry + 3);
    w_u32(entry, (tag << 24) | old_head);
    return old_head;
}
