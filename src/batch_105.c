#include "batch.h"

uint32 sub_80032AA4(uint32 object, uint32 mode, uint32 contact)
{
    uint32 velocity_y, position_x, velocity_x, position_y, position_z, velocity_z;
    uint32 flags, product_x, product_y, product_z, model_result, child, kind, asset;
    FUNCTION_MARKER(0x80032AA4, "SLUS_005.10");
    if (mode == 3)
        return sub_80031454(object, contact, 26, 55);
    if (mode == 0) {
        velocity_y = r_u32(object + 140);
        position_x = r_u32(object + 72);
        velocity_x = r_u32(object + 136);
        w_u32(object + 140, velocity_y + 56);
        w_u32(object + 72, position_x + velocity_x);
        position_y = r_u32(object + 76);
        velocity_y = r_u32(object + 140);
        position_z = r_u32(object + 80);
        w_u32(object + 76, position_y + velocity_y);
        velocity_z = r_u32(object + 144);
        w_u32(object + 80, position_z + velocity_z);
        position_x = r_u32(object + 72);
        position_y = r_u32(object + 76);
        position_z = r_u32(object + 80);
        w_u32(object + 36, position_x);
        w_u32(object + 40, position_y);
        w_u32(object + 44, position_z);
        flags = r_u32(object);
        if ((flags & 0x10000) != 0) {
            product_x = r_u32(object + 136) * 3968;
            w_u32(object + 136, (sint32)product_x >> 12);
            product_y = r_u32(object + 140) * 3968;
            product_z = r_u32(object + 144) * 3968;
            w_u32(object + 140, (sint32)product_y >> 12);
            w_u32(object + 144, (sint32)product_z >> 12);
        }
    } else if (mode == 5) {
        model_result = sub_8001BDDC(r_u32(object + 48), 0);
        child = r_u32(object + 56);
        (void)sub_8001AF48(child, model_result);
        flags = r_u32(object);
        kind = (flags & 0x10000) != 0 ? 31 : 19;
        asset = r_u32(object + 88);
        (void)sub_8001ADD0(object, asset, kind, 8);
        flags = r_u32(object) | 0x84;
        w_u32(object, flags);
        w_u32(object + 100, (flags & 0x10000) != 0 ? 0x8003277C : 0x800321C0);
        w_u16(object + 148, 480);
    }
    return 0;
}

uint32 sub_80032C60(uint32 object, uint32 mode)
{
    uint32 target, timer, root, asset, created, descriptor, detached, matrix, effect;
    uint32 velocity_x, velocity_y, velocity_z, flags;
    sint32 direction_x, direction_y, direction_z, angle;
    FUNCTION_MARKER(0x80032C60, "SLUS_005.10");
    if (mode != 0)
        return 0;
    target = r_u32(object + 120);
    if ((r_u32(target) & 0x02000000) != 0)
        return 0;
    timer = r_u16(object + 6) - 1;
    w_u16(object + 6, timer);
    if ((timer & 0xFFFF) == 0xFFFF) {
        root = sub_8001D5A0(object);
        asset = r_u32(object + 88);
        created = sub_8001AC44(asset, 30, 148, 0);
        descriptor = sub_8001B038(root, 0x8001);
        (void)sub_8001D68C(created + 16, root, descriptor);
        direction_x = r_s16(created + 20);
        w_u8(created + 4, 4);
        w_u32(created, 160);
        w_u32(created + 100, 0x8003EAB0);
        direction_y = r_s16(created + 26);
        w_u32(created + 136, direction_x / 4);
        w_u32(created + 140, direction_y / 4);
        direction_z = r_s16(created + 32);
        w_u32(created + 144, direction_z / 4);
        w_u8(created + 135, 2);
        (void)sub_800202F4(created);
        detached = sub_8001D564(object);
        sub_800204DC(detached);
        if (r_u16(root + 12) == 0)
            (void)sub_8002CB7C(root);
        return 0xFFFFFFFF;
    }
    direction_x = r_s16(target + 20);
    velocity_x = r_u32(target + 128);
    direction_y = r_s16(target + 26);
    velocity_y = r_u32(target + 132);
    direction_z = r_s16(target + 32);
    velocity_z = r_u32(target + 136);
    w_u32(target + 128, velocity_x + direction_x * 4);
    w_u32(target + 132, velocity_y + direction_y * 4);
    w_u32(target + 136, velocity_z + direction_z * 4);
    if ((r_u16(object + 6) & 3) != 0)
        return 0;
    matrix = sub_8001D624(object);
    effect = sub_8003FD24(matrix + 20, 9);
    flags = r_u32(effect);
    w_u32(effect, flags | 0x400);
    angle = r_s16(object + 6) * 96;
    w_u16(effect + 68, angle);
    (void)sub_8001D708(effect);
    return 0;
}

uint32 sub_80032E48(uint32 weapon, uint32 owner, sint16 kind)
{
    uint32 created, link, ammunition;
    sint32 recoil[3], owner_velocity, direction;
    FUNCTION_MARKER(0x80032E48, "SLUS_005.10");
    created = sub_80031300(owner, weapon, kind, 152, 0);
    recoil[0] = r_s16(created + 18) * 32;
    recoil[1] = r_s16(created + 24) * 32;
    recoil[2] = r_s16(created + 30) * 32;
    w_u32(created, 0x00800084);
    w_u32(created + 100, 0x80032AA4);
    (void)sub_800202F4(created);
    owner_velocity = r_s32(owner + 128);
    direction = r_s16(created + 18) * 1750;
    w_u32(created + 136, owner_velocity / 128 - direction / 4096);
    owner_velocity = r_s32(owner + 132);
    direction = r_s16(created + 24) * 1750;
    w_u32(created + 140, owner_velocity / 128 - direction / 4096);
    owner_velocity = r_s32(owner + 136);
    direction = r_s16(created + 30) * 1750;
    w_u32(created + 144, owner_velocity / 128 - direction / 4096);
    link = r_u32(owner + 228);
    if (link == 0)
        link = owner;
    w_u32(created + 132, link);
    (void)v8_native_176F8(owner, recoil, created + 72);
    ammunition = r_u16(weapon + 12) - 1;
    w_u16(weapon + 12, ammunition);
    if ((ammunition & 0xFFFF) == 0)
        (void)sub_8002CB7C(weapon);
    return created;
}
