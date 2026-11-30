#include "batch.h"

uint32 sub_8003B138(uint32 object, uint32 mode, uint32 contact)
{
    uint32 other;
    sint32 identifier;
    FUNCTION_MARKER(0x8003B138, "SLUS_005.10");
    if (mode == 3) {
        other = r_u32(contact);
        if (r_u8(other + 4) == 2) {
            sub_8003FEA8(object + 36, 0x08808000);
            w_u32(object, r_u32(object) | 0x20);
            sub_8002C4BC(other);
            identifier = r_s16(other + 6);
            if (identifier < 0)
                sub_80012050(~identifier, 10);
        }
        return 0;
    }
    if (mode == 5) {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_8003BDE0(uint32 object, uint32 mode)
{
    sint32 signed_count;
    uint32 count, x, y, z, dx, dy, dz;
    uint16 next;
    FUNCTION_MARKER(0x8003BDE0, "SLUS_005.10");
    if (mode == 0) {
        signed_count = r_s16(object + 150);
        count = r_u16(object + 150);
        if (signed_count != 0) {
            next = count - 1;
            w_u16(object + 150, next);
            if (next == 0) {
                w_u32(object, r_u32(object) & 0xFFFFFFFD);
                sub_800207C4(object);
            }
            return 0;
        }
        x = r_u32(object + 36);
        dx = r_u32(object + 136);
        w_u32(object + 36, x + dx);
        y = r_u32(object + 40);
        dy = r_u32(object + 140);
        z = r_u32(object + 44);
        w_u32(object + 40, y + dy);
        dz = r_u32(object + 144);
        w_u32(object + 44, z + dz);
        return 0;
    }
    if (mode == 5) {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_8003DA68(uint32 object, uint32 position)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x8003DA68, "SLUS_005.10");
    x = r_u32(position);
    y = r_u32(position + 4);
    z = r_u32(position + 8);
    return sub_8003D988(object, x, y, z);
}
