#include "batch.h"

uint32 sub_8002C99C(uint32 object, uint32 slot)
{
    uint32 detached, axis, velocity, voice, table;
    sint32 inherited;
    FUNCTION_MARKER(0x8002C99C, "SLUS_005.10");
    detached = sub_8003FF28(r_u32(object + ((slot + 9) << 2) + 236));
    w_u16(detached + 6, r_u16(object + 6));
    for (axis = 0; axis < 3; ++axis) {
        inherited = r_s32(object + 128 + axis * 4) / 128;
        velocity = r_u32(detached + 136 + axis * 4);
        w_u32(detached + 136 + axis * 4, velocity + inherited);
    }
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    sub_8004483C(voice, table, 41, detached + 36);
    if (r_u16(detached + 12) == 0)
        return 6;
    if (r_s8(detached + 8) == 6)
        return 0x80040000;
    w_u32(detached + 100, 0x8003CB64);
    return 0x8003CB64;
}

uint32 sub_8002CA94(uint32 object, uint32 slot)
{
    uint32 selected, base, result, current, weapon;
    sint32 ammunition;
    FUNCTION_MARKER(0x8002CA94, "SLUS_005.10");
    selected = r_u8(object + 179);
    sub_8002C99C(object, slot);
    base = object + (slot << 2);
    sub_80044C44(base + 272, base + 276, (2 - slot) << 2);
    result = (sint32)slot < (sint32)selected;
    w_u32(object + 280, 0);
    if (result != 0) {
        result = selected - 1;
        w_u8(object + 179, result);
    } else if (slot != 0) {
        if (selected != slot)
            return result;
        result = r_u32(base + 272);
        if (result == 0) {
            result = selected - 1;
            w_u8(object + 179, result);
        }
    }
    if (selected == slot) {
        current = r_u8(object + 179);
        result = object + (current << 2);
        weapon = r_u32(result + 272);
        if (weapon != 0) {
            ammunition = r_s16(weapon + 6);
            result = ammunition > 30;
            w_u16(weapon + 6, result != 0 ? ammunition : 30);
        }
    }
    return result;
}
