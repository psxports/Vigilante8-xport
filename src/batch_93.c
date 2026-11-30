#include "batch.h"

uint32 sub_8002C210(uint32 object, uint32 mode)
{
    uint32 asset, kind, child, random, phase, flags, product, velocity, matrix, x, y, z, owner, removed;
    sint32 component, damage;
    uint16 next;
    FUNCTION_MARKER(0x8002C210, "SLUS_005.10");
    if (mode == 0) {
        next = r_u16(object + 128) - 1;
        w_u16(object + 128, next);
        if (next != 0xFFFF)
            return 0;
        asset = r_u32(object + 152);
        kind = r_u16(object + 150);
        child = sub_8001AC44(asset, kind, 160, 8);
        random = sub_80017160();
        flags = r_u32(child);
        phase = 0x800607B4 + ((random & 0xFFF) << 2);
        w_u32(child, flags | 0x4B4);
        component = r_s16(phase);
        product = r_u32(object + 132) * component;
        w_u32(child + 136, (sint32)product / 4096);
        component = r_s16(phase + 2);
        product = r_u32(object + 132) * component;
        w_u32(child + 144, (sint32)product / 4096);
        random = sub_80017160();
        velocity = r_u32(object + 136);
        product = random * velocity;
        w_u32(child + 140, velocity + ((sint32)product >> 15));
        matrix = sub_8001D624(object);
        x = r_u32(matrix + 20);
        y = r_u32(matrix + 24);
        z = r_u32(matrix + 28);
        w_u32(child + 36, x);
        w_u32(child + 40, y);
        w_u32(child + 44, z);
        w_u32(child + 100, 0x800404C4);
        sub_800202F4(child);
        w_u16(object + 128, r_u16(object + 130));
        owner = sub_8001D5E0(object);
        damage = -r_u16(object + 12);
        sub_8002C6FC(owner, damage, object + 36, 1);
        return 0;
    }
    if (mode == 2) {
        owner = sub_8001D5E0(object);
        w_u32(owner, r_u32(owner) & 0xFBFFFFFF);
        removed = sub_8001D564(object);
        sub_800204DC(removed);
        return 0xFFFFFFFF;
    }
    return 0;
}
