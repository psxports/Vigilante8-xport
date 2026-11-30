#include "batch.h"

uint32 sub_80040B38(uint32 object, uint32 mode)
{
    uint32 child, next, remaining, x, y, z, delta, carrier;
    FUNCTION_MARKER(0x80040B38, "SLUS_005.10");
    if (mode != 0)
        return 0;
    child = r_u32(object + 56);
    if (child == 0) {
        sub_800205F8(object);
        return 0;
    }
    do {
        remaining = r_u32(child + 148);
        next = r_u32(child + 52);
        --remaining;
        w_u32(child + 148, remaining);
        if (remaining == 0) {
            carrier = sub_8001D564(child);
            sub_8001AF48(child, carrier);
        }
        else {
            x = r_u32(child + 72);
            delta = r_u32(child + 136);
            w_u32(child + 72, x + delta);
            y = r_u32(child + 76);
            delta = r_u32(child + 140);
            z = r_u32(child + 80);
            w_u32(child + 76, y + delta);
            delta = r_u32(child + 144);
            w_u32(child + 80, z + delta);
            x = r_u16(child + 64);
            delta = r_u16(child + 128);
            w_u16(child + 64, x + delta);
            y = r_u16(child + 66);
            delta = r_u16(child + 130);
            z = r_u16(child + 68);
            w_u16(child + 66, y + delta);
            delta = r_u16(child + 132);
            w_u16(child + 68, z + delta);
            sub_8001D708(child);
            delta = r_u32(child + 140);
            w_u32(child + 140, delta + 90);
        }
        child = next;
    } while (child != 0);
    return 0;
}
