#include "batch.h"

static sint32 ballistic_divide_nonzero(sint32 numerator, sint32 divisor)
{
    if (numerator == (-2147483647 - 1) && divisor == -1)
        return numerator;
    return numerator / divisor;
}

uint32 sub_8003403C(uint32 object, uint32 mode, uint32 contact)
{
    uint32 asset, kind, created, flags, time, node, next, child, target;
    uint32 first, second, position_x, position_y, position_z, velocity;
    uint32 table, root, divisor, term, quotient, error, count;
    sint32 phase, voice, variant, player, relative_x, relative_y, relative_z, ground, vertical_speed;
    uint64 square_x, square_z, radicand;
    FUNCTION_MARKER(0x8003403C, "SLUS_005.10");
    if (mode == 0) {
        if (r_s16(object + 148) < 20) {
            asset = r_u32(0x800737D8);
            kind = r_u16(object + 10);
            created = sub_8001AC44(asset, kind, 152, 8);
            flags = r_u32(created);
            phase = r_s16(0x800659D0);
            w_u32(created, flags | 0x410);
            time = phase * 2 - r_u16(object + 70);
            (void)sub_8001F9CC(created, time);
            (void)sub_8001D544(object, created);
            time = r_u16(object + 148);
            w_u16(object + 148, time + 1);
        }
        node = r_u32(object + 56);
        next = r_u32(node + 52);
        while (next != 0) {
            first = r_u32(next + 36);
            second = r_u32(object + 136);
            w_u32(node + 36, first - second);
            first = r_u32(next + 40);
            second = r_u32(object + 140);
            w_u32(node + 40, first - second);
            first = r_u32(next + 44);
            second = r_u32(object + 144);
            w_u32(node + 44, first - second);
            node = next;
            next = r_u32(node + 52);
        }
        velocity = r_u32(object + 136);
        w_u32(node + 36, 0 - velocity);
        velocity = r_u32(object + 140);
        w_u32(node + 40, 0 - velocity);
        velocity = r_u32(object + 144);
        w_u32(node + 44, 0 - velocity);
        first = r_u32(object + 72);
        second = r_u32(object + 136);
        w_u32(object + 72, first + second);
        first = r_u32(object + 76);
        second = r_u32(object + 140);
        position_z = r_u32(object + 80);
        w_u32(object + 76, first + second);
        velocity = r_u32(object + 144);
        w_u32(object + 80, position_z + velocity);
        position_x = r_u32(object + 72);
        position_y = r_u32(object + 76);
        position_z = r_u32(object + 80);
        w_u32(object + 36, position_x);
        w_u32(object + 40, position_y);
        w_u32(object + 44, position_z);
        velocity = r_u32(object + 140);
        if (velocity + 56 < 56) {
            voice = r_s8(object + 5);
            table = r_u32(0x800658FC);
            (void)sub_800447E8(voice, table, 53, object + 72);
            flags = r_u32(object);
            w_u16(object + 6, 0);
            w_u32(object, flags & 0xFFFFFFDF);
        }
        velocity = r_u32(object + 140);
        target = r_u32(object + 132);
        w_u32(object + 140, velocity + 56);
        if (target != 0) {
            first = r_u32(target + 72);
            second = r_u32(object + 72);
            relative_x = first - second;
            first = r_u32(target + 76);
            second = r_u32(object + 76);
            relative_y = first - second;
            first = r_u32(target + 80);
            second = r_u32(object + 80);
            relative_z = first - second;
            square_x = (sint64)relative_x * relative_x;
            square_z = (sint64)relative_z * relative_z;
            radicand = square_x + square_z;
            (void)sub_800170C8(radicand, radicand >> 32);
            vertical_speed = r_s32(object + 140);
            square_x = (sint64)vertical_speed * vertical_speed;
            term = (uint32)relative_y * 112;
            radicand = square_x + (sint64)(sint32)term;
            root = sub_800170C8(radicand, radicand >> 32);
            velocity = r_u32(object + 140);
            divisor = root - velocity;
            if (divisor != 0) {
                term = (uint32)relative_x * 56;
                quotient = ballistic_divide_nonzero((sint32)term, (sint32)divisor);
                velocity = r_u32(object + 136);
                error = quotient - velocity;
                w_u32(object + 136, velocity + (sint32)error / 32);
                term = (uint32)relative_z * 56;
                quotient = ballistic_divide_nonzero((sint32)term, (sint32)divisor);
                velocity = r_u32(object + 144);
                error = quotient - velocity;
                w_u32(object + 144, velocity + (sint32)error / 32);
            }
        }
        (void)sub_8001DC1C(object);
        position_x = r_u32(object + 72);
        position_z = r_u32(object + 80);
        ground = sub_80025400(position_x, position_z);
        if (ground >= r_s32(object + 76))
            return 0;
        variant = r_s8(object + 8);
        if (variant < 0 || variant > 2)
            return 0;
        if (variant < 2) {
            (void)sub_8003FD24(object + 72, 0);
            voice = r_s8(object + 5);
            table = r_u32(0x800658FC);
            (void)sub_8004483C(voice, table, 57, object + 72);
        } else {
            count = r_u16(object + 12);
            created = sub_8003FDCC(object + 72, 39, count);
            flags = r_u32(created);
            table = r_u32(0x800658FC);
            w_u32(created, flags | 0x10);
            voice = r_s8(object + 5);
            (void)sub_8004483C(voice, table, 57, object + 72);
            position_x = r_u32(object + 72);
            count = r_u16(object + 12);
            position_z = r_u32(object + 80);
            (void)sub_80033DB4(position_x, position_z, 0x20000, count << 7);
            (void)sub_8003FD24(object + 72, 0);
            (void)sub_8003FEA8(object + 72, 0x08000080);
        }
        (void)sub_80020620(object, 1);
        return 0xFFFFFFFF;
    }
    if (mode == 3) {
        target = r_u32(contact);
        if (r_u8(target + 4) == 3)
            return 0;
        variant = r_s8(object + 8);
        if (variant == 0)
            return sub_80031454(object, contact, 26, 57);
        if (variant == 1) {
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
                player = r_s16(target + 6);
                w_u32(target + 132, 0xFFF70F80);
                w_u32(target + 152, 52000);
                if (player < 0)
                    (void)sub_80012068(~player, 255, 2, 128);
            }
            (void)sub_800205F8(object);
            return 0xFFFFFFFF;
        }
        if (variant == 2) {
            (void)sub_8003FEA8(object + 72, 0x08000080);
            target = r_u32(contact);
            if (r_u8(target + 4) == 2 && (r_u32(target) & 0x100000) != 0) {
                created = sub_8003FDCC(object + 72, 39, 0);
                (void)sub_8001D840(created, created + 72, created + 16);
                flags = r_u32(created);
                w_u32(created, flags | 0x10);
                position_x = r_u32(object + 72);
                count = r_u16(object + 12);
                position_z = r_u32(object + 80);
                (void)sub_80033DB4(position_x, position_z, 0x20000, count << 8);
                return sub_80031454(object, contact, 26, 57);
            }
            (void)sub_8003FDCC(object + 72, 48, 200);
            voice = sub_8004410C();
            table = r_u32(0x800658FC);
            (void)sub_800447E8(voice, table, 57, object + 72);
            (void)sub_800205F8(object);
            return 0xFFFFFFFF;
        }
    } else if (mode != 9) {
        return 0;
    }
    target = r_u32(object + 132);
    if (target == contact) {
        first = r_u32(object + 128);
        w_u32(object + 132, first);
    }
    return 0;
}

uint32 sub_800346CC(uint32 weapon, uint32 owner, sint16 kind, uint16 trail_kind, uint16 blast_strength)
{
    uint32 asset, weapon_child, effect, created, link, flags, table, distance;
    sint32 scale, owner_velocity, direction, impulse[3];
    sint8 voice;
    FUNCTION_MARKER(0x800346CC, "SLUS_005.10");
    asset = r_u32(0x800737D8);
    weapon_child = r_u32(weapon + 56);
    effect = sub_8001AC44(asset, 10, 128, 8);
    created = sub_80031300(owner, weapon_child, kind, 152, effect);
    w_u16(created + 10, trail_kind);
    w_u32(created, 0x00800490);
    w_u16(created + 12, blast_strength);
    w_u32(created + 100, 0x8003403C);
    (void)sub_800202F4(created);
    w_u16(created + 148, 0);
    link = r_u32(owner + 228);
    if (link == 0)
        link = owner;
    w_u32(created + 132, link);
    distance = sub_80016AAC(created + 36, link + 36);
    scale = (sint32)distance >> 9;
    if (scale < 4096)
        scale = 4096;
    else if (scale > 8192)
        scale = 8192;
    owner_velocity = r_s32(owner + 128);
    direction = r_s16(created + 18) * scale;
    w_u32(created + 136, owner_velocity / 128 - direction / 4096);
    owner_velocity = r_s32(owner + 132);
    direction = r_s16(created + 24) * scale;
    w_u32(created + 140, owner_velocity / 128 - direction / 4096);
    owner_velocity = r_s32(owner + 136);
    direction = r_s16(created + 30) * scale;
    w_u32(created + 144, owner_velocity / 128 - direction / 4096);
    (void)sub_80016DA8(created + 16);
    flags = r_u32(effect);
    w_u32(effect + 100, 0x8003E80C);
    w_u32(effect, flags | 0x410);
    flags = r_u32(owner);
    if ((flags & 4) == 0)
        (void)sub_800207C4(effect);
    (void)v8_native_43358_guest(weapon_child + 16, 0x80065788, impulse);
    (void)v8_native_17594(owner, impulse, weapon + 72);
    voice = sub_8004410C();
    w_u8(created + 5, voice);
    table = r_u32(0x800658FC);
    (void)sub_800447E8(voice, table, 52, created + 72);
    return created;
}
