#include "batch.h"

uint32 sub_80034B5C(uint32 object)
{
    uint32 position_x, position_y, position_z, velocity_x, velocity_y, velocity_z;
    uint32 volume, voice, table, shift, mask, timer, bounce;
    sint16 normal[4];
    sint32 height;
    FUNCTION_MARKER(0x80034B5C, "SLUS_005.10");
    position_x = r_u32(object + 72);
    velocity_x = r_u32(object + 136);
    w_u32(object + 72, position_x + velocity_x);
    position_y = r_u32(object + 76);
    velocity_y = r_u32(object + 140);
    position_z = r_u32(object + 80);
    w_u32(object + 76, position_y + velocity_y);
    velocity_z = r_u32(object + 144);
    w_u32(object + 80, position_z + velocity_z);
    velocity_x = r_u32(object + 136);
    velocity_y = r_u32(object + 140);
    velocity_z = r_u32(object + 144);
    w_u32(object + 136, velocity_x - ((sint32)velocity_x >> 4));
    w_u32(object + 140, velocity_y - ((sint32)velocity_y >> 4));
    w_u32(object + 144, velocity_z - ((sint32)velocity_z >> 4));
    position_x = r_u32(object + 72);
    position_y = r_u32(object + 76);
    position_z = r_u32(object + 80);
    w_u32(object + 36, position_x);
    w_u32(object + 40, position_y);
    w_u32(object + 44, position_z);
    velocity_y = r_u32(object + 140);
    w_u32(object + 140, velocity_y + 56);
    height = sub_8001D748(object, (const sint32 *)psx_addr(object + 72, 12), normal, NULL);
    if (height >= r_s32(object + 76))
        return 0;
    volume = sub_800446DC(object + 72);
    w_u32(object + 76, height);
    voice = sub_8004410C();
    shift = r_s16(object + 148);
    table = r_u32(0x800658FC);
    shift &= 31;
    mask = (0x40004000 >> shift) + 0xFFFEFFFF;
    (void)sub_800443C8(voice, table, 50, (volume >> shift) & mask, voice);
    timer = r_u16(object + 148);
    velocity_y = r_u32(object + 140);
    w_u16(object + 148, timer + 1);
    if ((sint32)velocity_y < 762)
        return 1;
    (void)v8_native_16FA8_host(object + 16, normal);
    velocity_y = r_u32(object + 140);
    velocity_x = r_u32(object + 136);
    velocity_z = r_u32(object + 144);
    bounce = 0 - velocity_y;
    bounce += bounce >> 31;
    w_u32(object + 140, (sint32)bounce >> 1);
    w_u32(object + 136, (sint32)velocity_x >> 2);
    w_u32(object + 144, (sint32)velocity_z >> 2);
    return 0;
}

uint32 sub_80034CEC(uint32 object, uint32 mode, uint32 contact)
{
    uint32 flags, count, head, victim, callback, target, kind, voice, table;
    sint32 player;
    FUNCTION_MARKER(0x80034CEC, "SLUS_005.10");
    if (mode == 0) {
        if (sub_80034B5C(object) == 0)
            return 0;
        w_u16(object + 6, 0);
        (void)sub_80020778(object);
        flags = r_u32(object);
        w_u32(object, flags | 0x300);
        (void)sub_8001FE50(0x80065A90, object);
        count = sub_800166DC(0x80065A90);
        if ((sint32)count < 16)
            return 0;
        head = r_u32(0x80065A90);
        victim = r_u32(head + 8);
        callback = r_u32(victim + 100);
        if (callback != 0)
            (void)v8_native_terrain_call3(callback, victim, 2, 0);
        return 0;
    }
    if (mode == 3) {
        target = r_u32(contact);
        kind = r_u8(target + 4);
        if (kind == 0)
            return 1;
        if (kind == 2) {
            (void)sub_800176F8(target, 0x80065798, object + 72);
            player = r_s16(target + 6);
            if (player < 0)
                (void)sub_80012068(~player, 255, 4, 64);
        }
    } else if (mode != 2) {
        return 0;
    }
    (void)sub_8001FE8C(0x80065A90, object);
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    (void)sub_8004483C(voice, table, 56, object + 72);
    (void)sub_8003FD24(object + 72, 0);
    (void)sub_80020620(object, 0);
    return 0xFFFFFFFF;
}
