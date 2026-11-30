#include "batch.h"

uint32 sub_80031AFC(uint32 object, uint32 mode)
{
    uint32 parent, timer, voice, table, detached;
    FUNCTION_MARKER(0x80031AFC, "SLUS_005.10");
    if (mode != 0) return 0;
    parent = sub_8001D5A0(object);
    sub_80017594(parent, object + 136, object + 36);
    timer = r_u16(object + 148) - 1;
    w_u16(object + 148, timer);
    if ((timer & 65535) != 0) return 0;
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    sub_8004483C(voice, table, 54, object + 36);
    sub_8003FD24(object + 36, 16);
    parent = sub_8001D5A0(object);
    sub_8002C958(parent, -40, object + 36, 1);
    detached = sub_8001D564(object);
    sub_800204DC(detached);
    return 0xFFFFFFFF;
}

uint32 sub_800372B0(uint32 object, uint32 mode)
{
    uint32 position, velocity, z, timer;
    FUNCTION_MARKER(0x800372B0, "SLUS_005.10");
    if (mode != 0) return 0;
    position = r_u32(object + 36);
    velocity = r_u32(object + 136);
    w_u32(object + 36, position + velocity);
    position = r_u32(object + 40);
    velocity = r_u32(object + 140);
    z = r_u32(object + 44);
    w_u32(object + 40, position + velocity);
    velocity = r_u32(object + 144);
    w_u32(object + 44, z + velocity);
    timer = r_u8(object + 134) - 1;
    w_u8(object + 134, timer);
    if ((timer & 255) != 0) return 0;
    sub_800205F8(object);
    return 0xFFFFFFFF;
}

uint32 sub_8003828C(uint32 object, uint32 mode)
{
    uint32 height, child, timer;
    FUNCTION_MARKER(0x8003828C, "SLUS_005.10");
    if (mode == 0) {
        height = r_u32(object + 40);
        child = r_u32(object + 128);
        height += 51200;
        w_u32(object + 40, height);
        w_u32(child + 40, height);
        timer = r_u16(object + 148) + 1;
        w_u16(object + 148, timer);
        if ((timer & 65535) == 16) sub_80020778(object);
    } else if (mode == 5) {
        child = r_u32(object + 128);
        sub_800205F8(child);
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_80038CF8(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x80038CF8, "SLUS_005.10");
    if (mode != 5) return 0;
    w_u32(object + 96, 0);
    return 0xFFFFFFFF;
}

uint32 sub_80039274(uint32 object, uint32 mode)
{
    uint32 position, velocity, z, product, y_product, z_product, angle, spin;
    FUNCTION_MARKER(0x80039274, "SLUS_005.10");
    if (mode == 0) {
        position = r_u32(object + 72);
        velocity = r_u32(object + 136);
        w_u32(object + 72, position + velocity);
        position = r_u32(object + 76);
        velocity = r_u32(object + 140);
        z = r_u32(object + 80);
        w_u32(object + 76, position + velocity);
        velocity = r_u32(object + 144);
        w_u32(object + 80, z + velocity);
        velocity = r_u32(object + 136);
        product = velocity * 3968;
        w_u32(object + 136, (sint32)product >> 12);
        velocity = r_u32(object + 140);
        y_product = velocity * 3968;
        velocity = r_u32(object + 144);
        z_product = velocity * 3968;
        w_u32(object + 140, (sint32)y_product >> 12);
        w_u32(object + 144, (sint32)z_product >> 12);
        angle = r_u16(object + 68);
        spin = r_u16(object + 150);
        w_u16(object + 68, angle + spin);
        sub_8001D708(object);
    } else if (mode == 5) {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_8003935C(uint32 object, uint32 mode, uint32 contact)
{
    uint32 target, first, second, flags;
    sint32 force[3], damage;
    FUNCTION_MARKER(0x8003935C, "SLUS_005.10");
    if (mode == 3) {
        target = r_u32(contact);
        if (r_u8(target + 4) != 2) return 0;
        first = r_u32(target + 36);
        second = r_u32(object + 36);
        force[0] = (first - second) << 1;
        first = r_u32(target + 40);
        second = r_u32(object + 40);
        force[1] = first - second;
        first = r_u32(target + 44);
        second = r_u32(object + 44);
        force[2] = (first - second) << 1;
        v8_native_176F8(target, force, object + 36);
        damage = -(sint32)r_u16(object + 12);
        sub_8002C958(target, damage, 0x800657C0, 1);
        sub_8003FEA8(object + 36, 0x08404040);
        flags = r_u32(object);
        w_u32(object, flags | 32);
    } else if (mode == 5) {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}
