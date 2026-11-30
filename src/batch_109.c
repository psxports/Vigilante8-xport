#include "batch.h"

uint32 sub_8003502C(uint32 object, uint32 mode, uint32 contact)
{
    uint32 target, random, kind, descriptor, first, second, velocity, asset, created, flags, table;
    sint32 relative[3], player;
    sint16 normal[4];
    sint8 voice;
    FUNCTION_MARKER(0x8003502C, "SLUS_005.10");
    if (mode == 2) {
        w_u16(object + 6, 0);
    } else if (mode == 0) {
        if (sub_80034B5C(object) != 0) {
            (void)sub_80020778(object);
            flags = r_u32(object);
            w_u32(object, flags | 0x100);
            (void)sub_80020890(object, 120);
        }
    } else if (mode == 3) {
        target = r_u32(contact);
        if (r_u8(target + 4) != 2)
            return 0;
        random = sub_80017160();
        kind = (((random * 7) >> 15) - 32752) & 0xFFFF;
        descriptor = sub_8001B038(target, kind);
        first = r_u32(object + 36);
        second = r_u32(target + 36);
        relative[0] = first - second;
        first = r_u32(object + 40);
        second = r_u32(target + 40);
        relative[1] = first - second - 20480;
        first = r_u32(object + 44);
        second = r_u32(target + 44);
        relative[2] = first - second;
        (void)sub_80016B08(relative, normal);
        velocity = r_u32(target + 128);
        w_u32(target + 128, velocity + normal[0] * 8);
        velocity = r_u32(target + 132);
        w_u32(target + 132, velocity + normal[1] * 8);
        velocity = r_u32(target + 136);
        player = r_s16(target + 6);
        w_u32(target + 136, velocity + normal[2] * 8);
        if (player < 0)
            (void)sub_80012050(~player, 4);
        if (descriptor != 0) {
            asset = r_u32(0x800737D8);
            created = sub_8001AC44(asset, 21, 148, 8);
            (void)sub_8001D68C(created + 16, target, descriptor);
            w_u32(created + 136, normal[0]);
            w_u32(created + 140, normal[1]);
            w_u32(created + 144, normal[2]);
            w_u32(created + 100, 0x80034E70);
            w_u32(created, 180);
            (void)sub_800202F4(created);
        }
        if (r_u32(object + 56) == 0) {
            asset = r_u32(object + 88);
            created = sub_8001AC44(asset, 25, 128, 8);
            w_u32(created, 16);
            w_u32(created + 72, 0);
            w_u32(created + 76, 0);
            w_u32(created + 80, 0);
            w_u32(created + 100, 0x80034EF8);
            (void)sub_8001D4F0(object, created);
            voice = sub_8004410C();
            w_u8(object + 5, voice);
            table = r_u32(0x800658FC);
            (void)sub_8004483C(voice, table, 51, object + 36);
        }
    } else if (mode == 4) {
        voice = r_s8(object + 5);
        (void)sub_800441C8(voice, 4);
    }
    return 0;
}

uint32 sub_800352AC(uint32 object, uint32 mode, uint32 contact)
{
    uint32 target, flags, voice, table, count, asset, created, owner_kind;
    uint32 position_x, position_y, position_z, random, velocity;
    FUNCTION_MARKER(0x800352AC, "SLUS_005.10");
    if (mode == 2) {
        w_u16(object + 6, 0);
        return 0;
    }
    if (mode == 0) {
        if (sub_80034B5C(object) != 0) {
            (void)sub_80020778(object);
            flags = r_u32(object);
            w_u32(object, flags | 0x100);
            (void)sub_80020890(object, 120);
        }
        return 0;
    }
    if (mode != 3)
        return 0;
    target = r_u32(contact);
    if (r_u8(target + 4) != 2)
        return 0;
    if ((r_u32(object) & 0x80) != 0)
        return 0;
    (void)sub_8003FD24(object + 36, 23);
    (void)sub_8003FEA8(object + 36, 0x08FFFFFF);
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    (void)sub_8004445C(voice, table, 22);
    count = 0;
    if (r_u16(object + 12) != 0) {
        do {
            asset = r_u32(object + 88);
            created = sub_8001AC44(asset, 15, 152, 0);
            w_u8(created + 4, 7);
            target = r_u32(contact);
            owner_kind = r_u16(target + 6);
            w_u16(created + 6, owner_kind);
            position_x = r_u32(object + 72);
            position_y = r_u32(object + 76);
            position_z = r_u32(object + 80);
            w_u32(created + 72, position_x);
            w_u32(created + 76, position_y);
            w_u32(created + 80, position_z);
            w_u32(created, 128);
            w_u16(created + 12, 150);
            w_u32(created + 100, 0x80034CEC);
            w_u16(created + 148, 0);
            random = sub_80017160();
            velocity = ((random * 7629) >> 15) - 3814;
            w_u32(created + 136, velocity);
            w_u32(created + 140, 0xFFFFF415);
            random = sub_80017160();
            velocity = ((random * 7629) >> 15) - 3814;
            w_u32(created + 144, velocity);
            (void)sub_800202F4(created);
            ++count;
        } while (count < r_u16(object + 12));
    }
    (void)sub_800205F8(object);
    return 0xFFFFFFFF;
}

uint32 sub_800354E0(uint32 weapon, uint32 owner, sint16 kind, uint32 callback)
{
    uint32 created, flags, lifetime, voice, table;
    sint32 owner_velocity, direction;
    FUNCTION_MARKER(0x800354E0, "SLUS_005.10");
    created = sub_80031300(owner, weapon, kind, 152, 0);
    flags = r_u32(created + 96) != 0 ? 0x00800084 : 0x00800080;
    w_u32(created, flags);
    lifetime = r_u16(owner + 284) != 0 ? 300 : 150;
    w_u16(created + 12, lifetime);
    w_u32(created + 100, callback);
    (void)sub_800202F4(created);
    (void)sub_8001DC1C(created);
    w_u16(created + 148, 0);
    owner_velocity = r_s32(owner + 128);
    direction = r_s16(created + 18);
    w_u32(created + 136, owner_velocity / 128 - direction / 4);
    owner_velocity = r_s32(owner + 132);
    direction = r_s16(created + 24);
    w_u32(created + 140, owner_velocity / 128 - direction / 4);
    owner_velocity = r_s32(owner + 136);
    direction = r_s16(created + 30);
    w_u32(created + 144, owner_velocity / 128 - direction / 4);
    (void)sub_80017594(owner, 0x800657A4, weapon + 72);
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    (void)sub_800447E8(voice, table, 49, created + 72);
    return created;
}
