#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include <stdlib.h>

uint32 sub_80038D18(uint32 object, uint32 mode, uint32 refresh)
{
    uint32 y, velocity, pitch, yaw, timer, random, choice, asset, kind, created;
    uint32 first_angle, second_angle, radius, owner_kind, first_table, second_table;
    uint32 product, ammo, parent, flags, detached, count, value;
    sint32 first_coefficient, second_coefficient, mixed;
    FUNCTION_MARKER(0x80038D18, "SLUS_005.10");
    if (mode != 0) return 0;
    y = r_u32(object + 76);
    velocity = r_u32(object + 140);
    pitch = r_u16(object + 64);
    yaw = r_u16(object + 66);
    w_u32(object + 76, y + velocity);
    w_u16(object + 64, pitch + 91);
    w_u16(object + 66, yaw + 68);
    if (refresh != 0) (void)sub_8001D708(object);
    velocity = r_u32(object + 140);
    if ((sint32)velocity < 0) w_u32(object + 140, velocity + 56);
    else w_u32(object + 140, 0);
    timer = r_u16(object + 148) + 1;
    w_u16(object + 148, timer);
    if ((timer & 15) == 0) {
        random = sub_80017160();
        choice = (random * 3) >> 15;
        asset = r_u32(object + 88);
        kind = r_u16(0x8005ECA8 + choice * 2);
        created = sub_8001AC44(asset, kind, 152, 8);
        first_angle = sub_80017160();
        second_angle = sub_80017160();
        radius = r_u32(object + 84);
        w_u8(created + 4, 7);
        w_u16(created + 10, 48);
        w_u8(created + 8, choice);
        owner_kind = r_u16(object + 6);
        w_u16(created + 6, owner_kind);
        first_table = 0x800607B4 + (first_angle & 0xFFF) * 4;
        second_table = 0x800607B4 + (second_angle & 0xFFF) * 4;
        first_coefficient = r_s16(second_table + 2);
        second_coefficient = r_s16(first_table);
        mixed = (first_coefficient * second_coefficient) / 4096;
        product = (uint32)mixed * radius;
        w_u32(created + 72, (sint32)product / 4096);
        first_coefficient = r_s16(second_table);
        product = (uint32)first_coefficient * radius;
        w_u32(created + 76, (sint32)product / 4096);
        first_coefficient = r_s16(second_table + 2);
        second_coefficient = r_s16(first_table + 2);
        mixed = (first_coefficient * second_coefficient) / 4096;
        product = (uint32)mixed * radius;
        /* the original overwrites x again and leaves z untouched */
        w_u32(created + 72, (sint32)product / 4096);
        w_u32(created, 0x01800410);
        w_u32(created + 100, 0x80038A0C);
        ammo = r_u16(object + 12);
        w_u16(created + 12, ammo);
        value = r_u32(object + 132);
        w_u32(created + 132, value);
        value = r_u32(object + 128);
        w_u32(created + 128, value);
        (void)sub_8001D708(created);
        (void)sub_8001D4F0(object, created);
        (void)sub_80020890(created, 120);
    }
    if (r_s16(object + 148) != 240) return 0;
    parent = sub_8001D5A0(object);
    ammo = r_u16(parent + 12);
    if (ammo == 0) {
        (void)sub_8002CB7C(parent);
    } else {
        flags = r_u32(parent);
        w_u32(parent, flags & 0xFFF7FFFF);
    }
    (void)sub_8003FC50(object);
    detached = sub_8001D564(object);
    sub_800204DC(detached);
    count = r_u32(0x80065A5C);
    w_u32(0x80065A5C, count - 1);
    return 0xFFFFFFFF;
}

uint32 sub_80038FC0(uint32 weapon, uint32 mode, uint32 owner)
{
    uint32 target, descriptor, created, effect, owner_kind, words[3], i;
    uint32 node, velocity, tracked, flags, child, voice, asset, table, count, ammo;
    sint32 distance;
    FUNCTION_MARKER(0x80038FC0, "SLUS_005.10");
    if (mode >= 15) return 0;
    target = r_u32(0x80010928 + mode * 4);
    switch (target) {
    case 0x80039008:
        (void)sub_8003C538(weapon, owner);
        return 0;
    case 0x8003901C:
        return 6;
    case 0x80039024:
        descriptor = sub_8001B038(weapon, 0x8000);
        created = sub_8001AC44(r_u32(weapon + 88), 49, 152, 8);
        effect = sub_8001AC44(r_u32(0x800737D8), 2, 128, 8);
        owner_kind = r_u16(owner + 6);
        w_u16(created + 6, owner_kind);
        for (i = 0; i < 3; ++i) words[i] = r_u32(descriptor + 4 + i * 4);
        for (i = 0; i < 3; ++i) w_u32(created + 72 + i * 4, words[i]);
        node = r_u32(created + 56);
        velocity = r_u32(created + 140);
        w_u32(created, 0x80);
        w_u32(created + 100, 0x80038D18);
        w_u16(created + 12, 50);
        w_u32(created + 140, velocity - 2048);
        tracked = r_u32(owner + 228);
        w_u32(created + 128, owner);
        w_u32(created + 132, tracked);
        while (node != 0) {
            flags = r_u32(node);
            w_u32(node + 100, 0x80038CF8);
            if ((flags & 0x10) != 0) w_u32(node, flags | 0x400);
            node = r_u32(node + 52);
        }
        (void)sub_8001DC1C(created);
        (void)sub_80020744(created);
        (void)sub_8001D4F0(weapon, created);
        flags = r_u32(effect);
        w_u32(effect + 100, 0x8003E80C);
        w_u32(effect, flags | 0x10);
        (void)sub_8001B2FC(weapon, descriptor, effect);
        child = r_u32(weapon + 56);
        (void)sub_8001AC08(child);
        if ((r_u32(owner) & 4) == 0) (void)sub_800207C4(weapon);
        voice = sub_8004410C();
        asset = r_u32(weapon + 88);
        table = r_u32(asset + 8);
        (void)sub_8004445C(voice, table, 1);
        count = r_u32(0x80065A5C);
        ammo = r_u16(weapon + 12);
        flags = r_u32(weapon);
        w_u32(0x80065A5C, count + 1);
        w_u16(weapon + 12, ammo - 1);
        w_u32(weapon, flags | 0x80000);
        return 360;
    case 0x800391BC:
        if (r_u32(0x80065A5C) != 0) return 0;
        tracked = r_u32(owner + 228);
        distance = sub_80016AAC(owner + 72, tracked + 72);
        return distance <= 0x12BFFF && distance > 0x32000;
    case 0x80039204:
        child = r_u32(weapon + 56);
        w_u32(child + 96, 0);
        (void)sub_800207F8(weapon);
        return 0xFFFFFFFF;
    case 0x8003921C:
        return 0x801F;
    case 0x80039224:
        child = r_u32(weapon + 56);
        w_u32(child + 100, 0x8003E7B4);
        flags = r_u32(weapon);
        w_u16(weapon + 12, 3);
        w_u8(weapon + 8, 6);
        w_u32(weapon, flags | 0x4000);
        return 0;
    case 0x80039250:
        return 0;
    default:
        V8_DEBUG_FPRINTF(stderr, "Unsupported 80038FC0 jump target %08X mode %u\n", target, mode);
        abort();
    }
}
