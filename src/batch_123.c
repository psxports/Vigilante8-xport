#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include <stdlib.h>
#include <string.h>

uint32 sub_8003B8D4(uint32 object, uint32 mode, uint32 value)
{
    uint32 target, timer, velocity, raw, x, y, z, count, other, flags;
    uint32 voice, asset, table, volume, normal_word, product, dot, i;
    sint16 normal[3];
    sint32 desired, vertical, height, correction, impact, impulse[3], kind;
    FUNCTION_MARKER(0x8003B8D4, "SLUS_005.10");
    if (mode >= 10) return 0;
    target = r_u32(0x80010A68 + mode * 4);
    switch (target) {
    case 0x8003B920:
        timer = r_u16(object + 150) - 1;
        w_u16(object + 150, timer);
        if ((sint16)timer < 0) {
            if ((sint16)timer < -120) {
                sub_800205F8(object);
                count = r_u32(0x80065A5C);
                w_u32(0x80065A5C, count - 1);
                return 0xFFFFFFFF;
            }
            normal[0] = 0;
            normal[1] = -4096;
            normal[2] = 0;
        } else {
            other = r_u32(object + 132);
            sub_80016BD8(normal, object + 72, other + 72);
        }
        velocity = r_u32(object + 136);
        desired = (sint32)(velocity + (uint32)(normal[0] / 16) - (uint32)((sint32)velocity / 128));
        if (desired < -15258) desired = -15258;
        else if (desired > 18310) desired = 18310;
        w_u32(object + 136, (uint32)desired);
        velocity = r_u32(object + 140);
        vertical = (sint32)(velocity + (uint32)(normal[1] / 16) - (uint32)((sint32)velocity / 128));
        height = sub_8001D748(object, (const sint32 *)psx_addr(object + 72, 12), NULL, NULL);
        y = r_u32(object + 76);
        correction = (sint32)((uint32)height - (y + 10240)) / 16;
        if (correction >= 0) correction = 0;
        desired = (sint32)((uint32)vertical + (uint32)correction);
        if (desired < -3051) desired = -3051;
        else if (desired > 18310) desired = 18310;
        w_u32(object + 140, (uint32)desired);
        velocity = r_u32(object + 144);
        desired = (sint32)(velocity + (uint32)(normal[2] / 16) - (uint32)((sint32)velocity / 128));
        if (desired < -15258) desired = -15258;
        else if (desired > 18310) desired = 18310;
        x = r_u32(object + 72);
        velocity = r_u32(object + 136);
        w_u32(object + 144, (uint32)desired);
        w_u32(object + 72, x + velocity);
        y = r_u32(object + 76);
        velocity = r_u32(object + 140);
        z = r_u32(object + 80);
        w_u32(object + 76, y + velocity);
        velocity = r_u32(object + 144);
        w_u32(object + 80, z + velocity);
        raw = r_u16(object + 66);
        w_u16(object + 66, raw + 136);
        if (value != 0) {
            sub_8001D708(object);
            volume = sub_800449BC(object + 36);
            voice = (uint32)r_s8(object + 5);
            sub_80044574(voice, volume, volume);
            flags = r_u32(object);
            raw = flags & 0xFFFE7FFF;
            if ((flags & 0x10000) != 0) raw |= 0x8000;
            w_u32(object, raw);
        }
        return 0;
    case 0x8003BB8C:
        other = r_u32(value);
        if (r_u8(other + 4) == 3) return 0;
        sub_8001F5A0(object, value);
        normal_word = (uint32)r_s16(value + 32);
        velocity = r_u32(object + 136);
        dot = velocity * normal_word;
        normal_word = (uint32)r_s16(value + 34);
        raw = r_u32(object + 140);
        dot += raw * normal_word;
        normal_word = (uint32)r_s16(value + 36);
        raw = r_u32(object + 144);
        dot += raw * normal_word;
        impact = (sint32)dot / 2048;
        if (impact >= 0) return 0;
        if (r_u8(other + 4) == 2) {
            impulse[0] = (sint32)(velocity << 4);
            raw = r_u32(object + 140);
            impulse[1] = (sint32)(raw << 4);
            raw = r_u32(object + 144);
            impulse[2] = (sint32)(raw << 4);
            v8_native_176F8(other, impulse, object + 72);
            if ((r_u32(object) & 0x8000) == 0) {
                voice = sub_8004410C();
                table = r_u32(0x800658FC);
                sub_8004483C(voice, table, 5, object + 72);
                sub_8003FD24(object + 72, 45);
                sub_8003FEA8(object + 72, 0x08404040);
                kind = r_s16(other + 6);
                if (kind < 0) sub_80012068(~(uint32)kind, 192, 0, 64);
            }
            flags = r_u32(object);
            w_u32(object, flags | 0x18000);
        }
        for (i = 0; i < 3; ++i) {
            normal_word = (uint32)r_s16(value + 32 + i * 2);
            product = (uint32)impact * normal_word;
            velocity = r_u32(object + 136 + i * 4);
            w_u32(object + 136 + i * 4, velocity - (uint32)((sint32)product / 4096));
        }
        return 0;
    case 0x8003BD64:
        if (r_u32(object + 132) == value) {
            raw = r_u32(object + 128);
            w_u32(object + 132, raw);
        }
        return 0;
    case 0x8003BD80:
        voice = sub_8004410C();
        asset = r_u32(object + 88);
        w_u8(object + 5, voice);
        table = r_u32(asset + 8);
        sub_800443C8((uint32)(sint32)(sint8)voice, table, 0, 0, voice << 24);
        return 0;
    case 0x8003BDB0:
        voice = (uint32)r_s8(object + 5);
        sub_800441C8(voice, 0x8003BDB0);
        return 0;
    case 0x8003BDBC:
        return 0;
    default:
        V8_DEBUG_FPRINTF(stderr, "Unsupported controller3B8D4 table target %08X\n", target);
        abort();
    }
}

uint32 sub_8003BEA8(uint32 weapon, uint32 mode, uint32 owner)
{
    uint32 target, child, angle, followed, descriptor, damage, effect;
    uint32 i, group, word, words[4], timer, velocity, asset, voice, table;
    uint32 x, y, z, count, ammo, phase, coefficient;
    sint32 direction, distance;
    MATRIX world;
    FUNCTION_MARKER(0x8003BEA8, "SLUS_005.10");
    if (mode >= 15) return 0;
    target = r_u32(0x80010A90 + mode * 4);
    switch (target) {
    case 0x8003BF00:
        if (sub_8003C538(weapon, owner) != 0) {
            child = r_u32(weapon + 56);
            angle = r_u16(child + 66);
            w_u16(child + 66, angle + 34);
            child = r_u32(weapon + 56);
            sub_8001D708(child);
        }
        return 0;
    case 0x8003BF40:
        return 6;
    case 0x8003BF48:
        followed = r_u32(owner + 228);
        if (followed == 0) followed = owner;
        child = r_u32(weapon + 56);
        descriptor = sub_8001B038(child, 0x8000);
        damage = r_s16(followed + 6) < 0 ? 7 : 4;
        child = r_u32(weapon + 56);
        memset(&world, 0, sizeof(world));
        v8_native_1D68C(&world, child, descriptor);
        timer = 1;
        for (i = 0; i < 4; ++i) {
            asset = r_u32(weapon + 88);
            effect = sub_8001AC44(asset, 61, 152, 8);
            w_u8(effect + 4, 4);
            w_u16(effect + 6, i);
            w_u32(effect, 0xA2);
            for (group = 0; group < 2; ++group) {
                memcpy(words, (const uint8 *)&world + group * 16, sizeof(words));
                for (word = 0; word < 4; ++word)
                    w_u32(effect + 16 + group * 16 + word * 4, words[word]);
            }
            child = r_u32(effect + 56);
            w_u32(effect + 100, 0x8003BDE0);
            w_u32(child + 100, 0x8003E7B4);
            w_u16(effect + 150, timer);
            velocity = r_u32(owner + 128);
            w_u32(effect + 136, (uint32)((sint32)velocity / 128) + (uint32)(sint32)world.m[0][2]);
            velocity = r_u32(owner + 132);
            w_u32(effect + 140, (uint32)((sint32)velocity / 128) + (uint32)(sint32)world.m[1][2]);
            velocity = r_u32(owner + 136);
            timer += 8;
            w_u32(effect + 144, (uint32)((sint32)velocity / 128) + (uint32)(sint32)world.m[2][2]);
            sub_8001DC1C(effect);
            sub_800202F4(effect);
        }
        timer = 360;
        for (i = 0; i < 3; ++i) {
            asset = r_u32(weapon + 88);
            effect = sub_8001AC44(asset, 60, 152, 8);
            w_u8(effect + 4, 7);
            w_u32(effect, 0x01800080);
            x = r_u32(followed + 72);
            w_u32(effect + 72, x);
            y = r_u32(followed + 76);
            w_u32(effect + 76, y - 786432);
            z = r_u32(followed + 80);
            count = r_u32(0x80065A5C);
            w_u32(effect + 100, 0x8003B8D4);
            w_u16(effect + 12, damage);
            w_u32(effect + 80, z);
            phase = ((i << 12) / 3) & 0xFFF;
            coefficient = 0x800607B4 + phase * 4;
            direction = r_s16(coefficient + 2);
            w_u32(effect + 140, 0);
            w_u32(effect + 136, (uint32)direction);
            direction = r_s16(coefficient);
            w_u32(0x80065A5C, count + 1);
            w_u16(effect + 150, timer);
            timer += 60;
            w_u32(effect + 128, owner);
            w_u32(effect + 132, followed);
            w_u32(effect + 144, (uint32)direction);
            sub_8002036C(effect, i + 1);
        }
        voice = sub_8004410C();
        asset = r_u32(weapon + 88);
        table = r_u32(asset + 8);
        sub_8004445C(voice, table, 2);
        voice = sub_8004410C();
        asset = r_u32(weapon + 88);
        table = r_u32(asset + 8);
        v8_native_447E8(voice, table, 1, world.t);
        ammo = r_u16(weapon + 12) - 1;
        w_u16(weapon + 12, ammo);
        if ((uint16)ammo == 0) sub_8002CB7C(weapon);
        return 720;
    case 0x8003C1F8:
        if (r_u32(0x80065A5C) != 0) return 0;
        if ((r_u32(weapon) & 1) != 0) return 0;
        followed = r_u32(owner + 228);
        distance = (sint32)sub_80016AAC(owner + 72, followed + 72);
        return distance > 409600;
    case 0x8003C23C:
        return 0x801F;
    case 0x8003C244:
        w_u16(weapon + 12, 3);
        w_u8(weapon + 8, 6);
        return 0;
    case 0x8003C254:
        return 0;
    default:
        V8_DEBUG_FPRINTF(stderr, "Unsupported weapon3BEA8 table target %08X\n", target);
        abort();
    }
}
