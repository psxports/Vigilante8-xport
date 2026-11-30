#include "batch.h"

uint32 sub_80033290(uint32 object, uint32 mode, uint32 contact)
{
    uint32 position_x, position_y, position_z, velocity_x, velocity_y, velocity_z;
    uint32 target, created, child, asset, voice, table, momentum_y, momentum_z;
    sint32 ground, player, impulse[3];
    FUNCTION_MARKER(0x80033290, "SLUS_005.10");
    if (mode == 0) {
        position_x = r_u32(object + 72);
        velocity_x = r_u32(object + 136);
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
        position_x = r_u32(object + 72);
        velocity_y = r_u32(object + 140);
        position_z = r_u32(object + 80);
        w_u32(object + 140, velocity_y + 56);
        ground = sub_80025400(position_x, position_z);
        if (ground < r_s32(object + 76)) {
            (void)sub_8003FD24(object + 72, 0);
            voice = sub_8004410C();
            table = r_u32(0x800658FC);
            (void)sub_8004483C(voice, table, 57, object + 72);
            (void)sub_80020620(object, 1);
            return 0xFFFFFFFF;
        }
        return 0;
    }
    if (mode != 3)
        return 0;
    if (r_s8(object + 8) == 0)
        return sub_80031454(object, contact, 26, 57);
    target = r_u32(contact);
    if (r_u8(target + 4) == 3)
        return 0;
    asset = r_u32(0x800737D8);
    created = sub_8001AC44(asset, 43, 128, 8);
    w_u32(created, 52);
    position_x = r_u32(object + 72);
    position_y = r_u32(object + 76);
    position_z = r_u32(object + 80);
    w_u32(created + 72, position_x);
    w_u32(created + 76, position_y);
    w_u32(created + 80, position_z);
    child = r_u32(created + 56);
    w_u32(created + 100, 0x8003E80C);
    w_u32(child + 100, 0x8003E7B4);
    (void)sub_8002036C(created, object);
    (void)sub_8003FD24(object + 72, 22);
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    (void)sub_8004483C(voice, table, 55, object + 36);
    target = r_u32(contact);
    if (r_u8(target + 4) == 2) {
        impulse[0] = (sint32)(r_u32(object + 136) * 96);
        impulse[1] = (sint32)(r_u32(object + 140) * 96);
        impulse[2] = (sint32)(r_u32(object + 144) * 96);
        (void)v8_native_176F8(target, impulse, object + 36);
        momentum_z = r_u32(target + 152);
        momentum_y = r_u32(target + 144);
        player = r_s16(target + 6);
        w_u32(target + 132, 0xFFFB8800);
        w_u32(target + 152, momentum_z << 4);
        w_u32(target + 144, momentum_y << 4);
        if (player < 0)
            (void)sub_80012068(~player, 255, 8, 32);
    }
    (void)sub_800205F8(object);
    return 0xFFFFFFFF;
}

uint32 sub_8003351C(uint32 weapon, uint32 owner, sint16 kind, uint16 parameter)
{
    uint32 asset, weapon_child, effect, created, flags, voice, table, ammunition;
    sint32 owner_velocity, direction, impulse[3];
    FUNCTION_MARKER(0x8003351C, "SLUS_005.10");
    asset = r_u32(0x800737D8);
    weapon_child = r_u32(weapon + 56);
    effect = sub_8001AC44(asset, 4, 128, 8);
    created = sub_80031300(owner, weapon_child, kind, 152, effect);
    w_u32(created, 0x00800094);
    w_u16(created + 12, parameter);
    w_u32(created + 100, 0x80033290);
    (void)sub_800202F4(created);
    w_u16(created + 148, 60);
    owner_velocity = r_s32(owner + 128);
    direction = r_s16(created + 20) * 6;
    w_u32(created + 136, owner_velocity / 128 + direction);
    owner_velocity = r_s32(owner + 132);
    direction = r_s16(created + 26) * 6;
    w_u32(created + 140, owner_velocity / 128 + direction);
    owner_velocity = r_s32(owner + 136);
    direction = r_s16(created + 32) * 6;
    w_u32(created + 144, owner_velocity / 128 + direction);
    w_u32(effect + 100, 0x8003E80C);
    flags = r_u32(owner);
    if ((flags & 4) == 0)
        (void)sub_800207C4(effect);
    (void)v8_native_43358_guest(weapon_child + 16, 0x80065778, impulse);
    (void)v8_native_17594(owner, impulse, weapon + 72);
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    (void)sub_800447E8(voice, table, 48, created + 72);
    ammunition = r_u16(weapon + 12) - 1;
    w_u16(weapon + 12, ammunition);
    if ((ammunition & 0xFFFF) == 0)
        (void)sub_8002CB7C(weapon);
    return created;
}
