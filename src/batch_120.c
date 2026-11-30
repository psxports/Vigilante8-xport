#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include <stdlib.h>

uint32 sub_8003A56C(uint32 weapon, uint32 mode, uint32 value)
{
    uint32 target, ammo, source, asset, kind, created, owner_kind, matrix;
    uint32 words[4], group, i, tracked, voice, table, detached, flags;
    sint32 desired_kind, velocity, direction, basis, distance, tracked_tag;
    FUNCTION_MARKER(0x8003A56C, "SLUS_005.10");
    if (mode >= 16) return 0;
    target = r_u32(0x800109A8 + mode * 4);
    switch (target) {
    case 0x8003A5B0:
        (void)sub_8003C538(weapon, value);
        return 0;
    case 0x8003A5C4:
        return 6;
    case 0x8003A5CC:
        ammo = r_u16(weapon + 12);
        source = r_u32(weapon + 56);
        desired_kind = 3 - (sint32)ammo;
        if (desired_kind < 0) desired_kind = 0;
        while (r_s16(source + 6) != desired_kind) source = r_u32(source + 52);
        asset = r_u32(source + 88);
        kind = r_u16(source + 10);
        created = sub_8001AC44(asset, kind, 168, 0);
        owner_kind = r_u16(value + 6);
        w_u16(created + 6, owner_kind);
        matrix = sub_8001D624(source);
        for (group = 0; group < 2; ++group) {
            for (i = 0; i < 4; ++i) words[i] = r_u32(matrix + group * 16 + i * 4);
            for (i = 0; i < 4; ++i) w_u32(created + 16 + group * 16 + i * 4, words[i]);
        }
        (void)sub_80016CEC(created + 16, created + 64);
        for (i = 0; i < 3; ++i) words[i] = r_u32(created + 36 + i * 4);
        for (i = 0; i < 3; ++i) w_u32(created + 72 + i * 4, words[i]);
        w_u8(created + 4, 7);
        w_u32(created, 0x01800080);
        w_u16(created + 12, 0);
        w_u32(created + 100, 0x8003A084);
        for (i = 0; i < 3; ++i) {
            velocity = r_s32(value + 128 + i * 4);
            direction = r_s16(created + 18 + i * 6);
            basis = r_s16(created + 16 + i * 6);
            w_u32(created + 140 + i * 4,
                velocity / 128 - (1750 * direction) / 4096 + (800 * basis) / 4096);
        }
        w_u32(created + 128, value);
        tracked = r_u32(value + 228);
        if (tracked == 0) tracked = value;
        w_u32(created + 132, tracked);
        tracked_tag = r_s16(tracked + 6);
        w_u32(created + 136, tracked_tag);
        (void)sub_8002036C(created, source);
        (void)sub_80020890(created, 1800);
        (void)sub_80017594(value, 0x800657CC, source + 72);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        (void)sub_800447E8(voice, table, 20, created + 72);
        voice = sub_8004410C();
        asset = r_u32(weapon + 88);
        table = r_u32(asset + 8);
        (void)sub_8004445C(voice, table, 1);
        if (r_u16(weapon + 12) < 4) {
            detached = sub_8001D564(source);
            (void)sub_8001AF48(detached, detached);
        }
        ammo = r_u16(weapon + 12) - 1;
        w_u16(weapon + 12, ammo);
        if ((ammo & 0xFFFF) == 0) (void)sub_8002CB7C(weapon);
        return r_s16(value + 6) < 0 ? 180 : 240;
    case 0x8003A910:
        source = r_u32(value + 56);
        detached = sub_8001D564(source);
        ammo = r_u16(weapon + 12);
        desired_kind = 2 - (sint32)ammo;
        if (desired_kind < 0) desired_kind = 0;
        w_u16(detached + 12, desired_kind);
        (void)sub_8001D544(weapon, detached);
        return 0;
    case 0x8003A94C:
        if (r_u32(0x80065A5C) != 0) return 0;
        target = r_u32(value + 228);
        distance = sub_80016AAC(value + 72, target + 72);
        return distance > 0xFA000 && distance <= 0x3E7FFF;
    case 0x8003A998:
        return 0x801F;
    case 0x8003A9A0:
        flags = r_u32(weapon);
        w_u16(weapon + 12, 3);
        w_u8(weapon + 8, 6);
        w_u32(weapon, flags | 0x4000);
        return 0;
    case 0x8003A9BC:
        return 0;
    default:
        V8_DEBUG_FPRINTF(stderr, "Unsupported 8003A56C jump target %08X mode %u\n", target, mode);
        abort();
    }
}

uint32 sub_8003A9DC(uint32 object, uint32 mode, uint32 contact)
{
    uint32 position, velocity, z, words[3], i, x, height, effect, target, voice, table;
    FUNCTION_MARKER(0x8003A9DC, "SLUS_005.10");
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
        for (i = 0; i < 3; ++i) words[i] = r_u32(object + 72 + i * 4);
        for (i = 0; i < 3; ++i) w_u32(object + 36 + i * 4, words[i]);
        x = r_u32(object + 72);
        velocity = r_u32(object + 140);
        z = r_u32(object + 80);
        w_u32(object + 140, velocity + 56);
        height = sub_80025400(x, z);
        if ((sint32)height >= r_s32(object + 76)) return 0;
        effect = sub_8003FDCC(object + 72, 46, 40);
        (void)sub_8001D840(effect, effect + 72, effect + 16);
        (void)sub_80020620(object, 1);
        return 0xFFFFFFFF;
    }
    if (mode == 3) {
        target = r_u32(contact);
        (void)sub_8003FDCC(object + 72, 46, 0);
        (void)sub_8003FD24(object + 72, 12);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 57, object + 72);
        if (r_u8(target + 4) == 2 && r_u16(target + 286) == 0) {
            (void)sub_8003FEA8(target + 36, 0x080000FF);
            (void)sub_8002C3AC(target);
        }
        (void)sub_80020620(object, 0);
        return 0xFFFFFFFF;
    }
    return 0;
}
