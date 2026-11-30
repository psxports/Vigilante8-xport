#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include <stdlib.h>

uint32 sub_80038324(uint32 object, uint32 mode, uint32 contact)
{
    uint32 effect, position[3], i, flags, voice, table, target, weapon, random;
    sint32 timer;
    FUNCTION_MARKER(0x80038324, "SLUS_005.10");
    if (mode != 3) return 0;
    effect = sub_8001AC44(r_u32(0x800737D8), 20, 128, 8);
    w_u8(effect + 4, 4);
    w_u32(effect, 0xB4);
    for (i = 0; i < 3; ++i) position[i] = r_u32(object + 36 + i * 4);
    for (i = 0; i < 3; ++i) w_u32(effect + 72 + i * 4, position[i]);
    w_u32(effect + 100, 0x800380C8);
    (void)sub_8002036C(effect, object);
    flags = r_u32(object);
    w_u32(object, flags | 0x20);
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    (void)sub_800447E8(voice, table, 65, effect + 72);
    target = r_u32(contact);
    if (r_u8(target + 4) != 2) return 0;
    (void)sub_8003FEA8(effect + 72, 0x08C0C000);
    for (i = 0; i < 3; ++i) {
        weapon = r_u32(target + 272 + i * 4);
        if (weapon != 0) {
            timer = r_s16(weapon + 6);
            if (timer < 180) timer = 180;
            w_u16(weapon + 6, timer);
        }
    }
    random = sub_80017160();
    if ((random & 1) != 0) (void)sub_8002C4BC(target);
    return 0;
}

uint32 sub_8003846C(uint32 object, uint32 mode)
{
    uint32 position, velocity, z, timer, effect, impact, child, target, coordinate;
    uint32 random, parent, ancestor, matrix, words[4], group, i, voice, table;
    sint32 tick, direction_x, direction_y, direction_z;
    FUNCTION_MARKER(0x8003846C, "SLUS_005.10");
    if (mode == 0) {
        position = r_u32(object + 36);
        velocity = r_u32(object + 136);
        w_u32(object + 36, position + velocity);
        position = r_u32(object + 40);
        velocity = r_u32(object + 140);
        z = r_u32(object + 44);
        w_u32(object + 40, position + velocity);
        velocity = r_u32(object + 144);
        w_u32(object + 44, z + velocity);
        timer = r_u16(object + 148) + 1;
        w_u16(object + 148, timer);
        tick = (sint16)timer;
        if (tick == 30 || tick == 60 || tick == 90) {
            effect = sub_8001AC44(r_u32(object + 88), 61, 152, 8);
            impact = sub_8001D470(152);
            child = r_u32(effect + 56);
            w_u32(effect, 0xB4);
            w_u32(effect + 100, 0x8003828C);
            w_u32(child + 100, 0x8003E7B4);
            target = r_u32(object + 132);
            tick = r_s16(object + 148);
            coordinate = r_u32(target + 72);
            if (tick != 30) {
                random = sub_80017160();
                coordinate += (random - 0x4000) << 3;
            }
            w_u32(effect + 72, coordinate);
            target = r_u32(object + 132);
            tick = r_s16(object + 148);
            coordinate = r_u32(target + 80);
            if (tick != 30) {
                random = sub_80017160();
                coordinate += (random - 0x4000) << 3;
            }
            w_u32(effect + 80, coordinate);
            target = r_u32(object + 132);
            coordinate = r_u32(target + 76);
            w_u32(effect + 128, impact);
            w_u32(effect + 76, coordinate + 0xFFF38000);
            w_u8(impact + 4, 7);
            w_u32(impact, 0x01800000);
            w_u32(impact + 100, 0x80038324);
            timer = r_u16(object + 12);
            w_u16(impact + 12, timer);
            for (i = 0; i < 3; ++i) words[i] = r_u32(effect + 72 + i * 4);
            for (i = 0; i < 3; ++i) w_u32(impact + 72 + i * 4, words[i]);
            parent = r_u32(object + 128);
            w_u32(impact + 128, parent);
            parent = r_u32(effect + 92);
            w_u32(impact + 92, parent);
            voice = sub_8004410C();
            table = r_u32(0x800658FC);
            (void)sub_800447E8(voice, table, 55, effect + 72);
            (void)sub_8002036C(effect, impact);
            (void)sub_8002036C(impact, impact);
            return 0;
        }
        if (tick == 121) {
            (void)sub_800205F8(object);
            timer = r_u32(0x80065A5C);
            w_u32(0x80065A5C, timer - 1);
            return 0xFFFFFFFF;
        }
        return 0;
    }
    if (mode == 5) {
        parent = sub_8001D5A0(object);
        ancestor = sub_8001D5A0(parent);
        child = r_u32(object + 52);
        w_u32(child + 96, 0);
        w_u32(object, 0x90);
        matrix = sub_8001D624(object);
        for (group = 0; group < 2; ++group) {
            for (i = 0; i < 4; ++i) words[i] = r_u32(matrix + group * 16 + i * 4);
            for (i = 0; i < 4; ++i) w_u32(object + 16 + group * 16 + i * 4, words[i]);
        }
        direction_x = r_s16(object + 18);
        direction_y = r_s16(object + 24);
        w_u32(object + 136, (-6103 * direction_x) / 4096);
        direction_z = r_s16(object + 30);
        w_u32(object + 140, (-6103 * direction_y) / 4096);
        w_u32(object + 144, (-6103 * direction_z) / 4096);
        (void)sub_8001D564(object);
        (void)sub_800202F4(object);
        if (r_u16(ancestor + 12) == 0) (void)sub_8002CB7C(ancestor);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_8003880C(uint32 weapon, uint32 mode, uint32 owner)
{
    uint32 target, created, child, nested, tracked, voice, asset, table;
    uint32 ammo, count, flags, time;
    sint32 owner_kind, distance;
    FUNCTION_MARKER(0x8003880C, "SLUS_005.10");
    if (mode >= 15) return 0;
    target = r_u32(0x800108E8 + mode * 4);
    switch (target) {
    case 0x80038850:
        (void)sub_8003C538(weapon, owner);
        return 0;
    case 0x80038864:
        return 6;
    case 0x8003886C:
        created = sub_8001AC44(r_u32(weapon + 88), 63, 152, 8);
        child = r_u32(weapon + 56);
        nested = r_u32(child + 56);
        (void)sub_8001AC08(nested);
        w_u32(created, 16);
        w_u32(created + 100, 0x8003846C);
        w_u32(created + 72, 0);
        w_u32(created + 76, 0);
        w_u32(created + 80, 0);
        w_u16(created + 12, 300);
        tracked = r_u32(owner + 228);
        if (tracked == 0) tracked = owner;
        w_u32(created + 132, tracked);
        w_u16(created + 148, 0);
        w_u32(created + 128, owner);
        child = r_u32(weapon + 56);
        (void)sub_8001D544(child, created);
        voice = sub_8004410C();
        asset = r_u32(weapon + 88);
        table = r_u32(asset + 8);
        (void)sub_800447E8(voice, table, 0, owner + 36);
        voice = sub_8004410C();
        asset = r_u32(weapon + 88);
        table = r_u32(asset + 8);
        (void)sub_8004445C(voice, table, 1);
        ammo = r_u16(weapon + 12);
        count = r_u32(0x80065A5C);
        w_u16(weapon + 12, ammo - 1);
        owner_kind = r_s16(owner + 6);
        w_u32(0x80065A5C, count + 1);
        return owner_kind < 0 ? 120 : 240;
    case 0x80038960:
        if (r_u32(0x80065A5C) != 0) return 0;
        tracked = r_u32(owner + 228);
        distance = sub_80016AAC(owner + 72, tracked + 72);
        return distance > 0x64000 && distance <= 0x1F3FFF;
    case 0x800389AC:
        return 0x801F;
    case 0x800389B4:
        time = r_u16(weapon + 70);
        flags = r_u32(weapon);
        w_u16(weapon + 12, 3);
        w_u8(weapon + 8, 6);
        w_u32(weapon, flags | 0x4000);
        (void)sub_8001FCB4(weapon, time);
        child = r_u32(weapon + 56);
        nested = r_u32(child + 56);
        w_u32(nested + 96, 0);
        return 0;
    case 0x800389F0:
        return 0;
    default:
        V8_DEBUG_FPRINTF(stderr, "Unsupported 8003880C jump target %08X mode %u\n", target, mode);
        abort();
    }
}

uint32 sub_80038A0C(uint32 object, uint32 mode, uint32 contact)
{
    uint32 position, velocity, z, x, height, voice, table, target, matrix, flags;
    uint32 words[3], i, first, second, index, color, shifted_y, shifted_z;
    sint32 relative[3], player;
    sint16 normal[3];
    FUNCTION_MARKER(0x80038A0C, "SLUS_005.10");
    if (mode == 0) {
        position = r_u32(object + 36);
        velocity = r_u32(object + 136);
        w_u32(object + 36, position + velocity);
        position = r_u32(object + 40);
        velocity = r_u32(object + 140);
        z = r_u32(object + 44);
        w_u32(object + 40, position + velocity);
        velocity = r_u32(object + 144);
        w_u32(object + 44, z + velocity);
        x = r_u32(object + 36);
        z = r_u32(object + 44);
        height = sub_80025400(x, z);
        if ((sint32)height >= r_s32(object + 40)) return 0;
    } else if (mode == 3) {
        target = r_u32(contact);
        if (r_u8(target + 4) == 2) {
            player = r_s16(target + 6);
            w_u32(target + 132, 0xFFFD0580);
            w_u32(target + 148, 50000);
            if (player < 0) (void)sub_80012068(~player, 255, 2, 128);
        }
    } else if (mode == 2) {
        (void)sub_800205F8(object);
        return 0xFFFFFFFF;
    } else if (mode == 5) {
        matrix = sub_8001D624(object);
        flags = r_u32(object);
        w_u32(object + 96, 0);
        w_u32(object, flags | 0x80);
        for (i = 0; i < 3; ++i) words[i] = r_u32(matrix + 20 + i * 4);
        for (i = 0; i < 3; ++i) w_u32(object + 36 + i * 4, words[i]);
        target = r_u32(object + 132);
        if (target != 0) {
            for (i = 0; i < 3; ++i) {
                first = r_u32(target + 72 + i * 4);
                second = r_u32(matrix + 20 + i * 4);
                relative[i] = first - second;
            }
            (void)sub_80016B08(relative, normal);
            w_u32(object + 136, (normal[0] * 22888) >> 12);
            w_u32(object + 140, (normal[1] * 22888) >> 12);
            w_u32(object + 144, (normal[2] * 22888) >> 12);
        } else {
            (void)sub_80043358(matrix, object + 72, object + 136);
            velocity = r_u32(object + 136) << 9;
            w_u32(object + 136, (sint32)velocity >> 12);
            shifted_y = r_u32(object + 140) << 9;
            shifted_z = r_u32(object + 144) << 9;
            w_u32(object + 140, (sint32)shifted_y >> 12);
            w_u32(object + 144, (sint32)shifted_z >> 12);
        }
        (void)sub_8001D564(object);
        (void)sub_800202F4(object);
        voice = sub_8004410C();
        target = r_u32(object + 88);
        table = r_u32(target + 8);
        sub_8004483C(voice, table, 0, matrix + 20);
        index = r_s8(object + 8);
        color = r_u32(0x8005EC9C + (index << 2));
        (void)sub_8003FEA8(matrix + 20, color);
        return 0xFFFFFFFF;
    } else {
        return 0;
    }
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    sub_8004483C(voice, table, 56, object + 36);
    (void)sub_8003FD24(object + 36, 22);
    (void)sub_800205F8(object);
    return 0xFFFFFFFF;
}
