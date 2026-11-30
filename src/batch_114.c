#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include <stdlib.h>

uint32 sub_800378D0(uint32 weapon, uint32 mode, uint32 owner)
{
    uint32 target, effect, projectile, asset, velocity, tracked, callback;
    uint32 flags, voice, table, child, count;
    sint32 distance;
    FUNCTION_MARKER(0x800378D0, "SLUS_005.10");
    if (mode >= 15) return 0;
    target = r_u32(0x80010868 + mode * 4);
    switch (target) {
    case 0x80037918:
        (void)sub_8003C538(weapon, owner);
        return 0;
    case 0x8003792C:
        return 6;
    case 0x80037934:
        effect = sub_8001AC44(r_u32(0x800737D8), 2, 128, 8);
        projectile = sub_80031300(owner, weapon, 0xFFFFFFFF, 152, effect);
        w_u32(projectile, 0x01800084);
        asset = r_u32(weapon + 88);
        w_u32(projectile + 100, 0x8003733C);
        w_u16(projectile + 12, 5);
        w_u32(projectile + 88, asset);
        velocity = r_u32(owner + 128) << 5;
        w_u32(projectile + 136, (sint32)velocity >> 12);
        velocity = r_u32(owner + 132) << 5;
        w_u32(projectile + 140, (sint32)velocity >> 12);
        velocity = r_u32(owner + 136) << 5;
        w_u32(projectile + 144, (sint32)velocity >> 12);
        velocity = r_u32(projectile + 140);
        w_u32(projectile + 140, velocity - 128);
        tracked = r_u32(owner + 228);
        if (tracked == 0) tracked = owner;
        w_u32(projectile + 132, tracked);
        w_u16(projectile + 150, 600);
        (void)sub_800202F4(projectile);
        callback = r_u32(projectile + 100);
        if (callback != 0) {
            if (callback == 0x8003733C)
                (void)sub_8003733C(projectile, 1, 0, weapon);
            else
                (void)v8_native_object_callback3(callback, projectile, 1, 0);
        }
        flags = r_u32(effect);
        w_u32(effect + 100, 0x8003E80C);
        w_u32(effect, flags | 0x10);
        (void)sub_8003FEA8(projectile + 72, 0x08008080);
        voice = sub_8004410C();
        asset = r_u32(weapon + 88);
        table = r_u32(asset + 8);
        (void)sub_8004445C(voice, table, 1);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 20, projectile + 72);
        child = r_u32(weapon + 56);
        (void)sub_8001AC08(child);
        if ((r_u32(owner) & 4) == 0) (void)sub_800207C4(weapon);
        count = r_u16(weapon + 12) - 1;
        w_u16(weapon + 12, count);
        if ((count & 0xFFFF) == 0) (void)sub_8002CB7C(weapon);
        return 600;
    case 0x80037ADC:
        child = r_u32(weapon + 56);
        w_u32(child + 96, 0);
        (void)sub_800207F8(weapon);
        return 0;
    case 0x80037AF4:
        if (r_u32(0x80065A5C) != 0) return 0;
        tracked = r_u32(owner + 228);
        distance = sub_80016AAC(owner + 72, tracked + 72);
        return distance > 0x96000 && distance <= 0x1F3FFF;
    case 0x80037B40:
        return 0x801F;
    case 0x80037B48:
        child = r_u32(weapon + 56);
        w_u32(child + 100, 0x8003E7B4);
        flags = r_u32(weapon);
        w_u16(weapon + 12, 3);
        w_u8(weapon + 8, 6);
        w_u32(weapon, flags | 0x4000);
        return 0;
    case 0x80037B74:
        return 0;
    default:
        V8_DEBUG_FPRINTF(stderr, "Unsupported 800378D0 jump target %08X mode %u\n", target, mode);
        abort();
    }
}

uint32 sub_80037B94(uint32 object, uint32 mode, uint32 value)
{
    uint32 x, y, z, velocity_x, velocity_y, velocity_z;
    uint32 product_y, product_z, flags, contact_object, voice, table, random;
    uint32 rotation, spin;
    FUNCTION_MARKER(0x80037B94, "SLUS_005.10");
    if (mode == 0) {
        x = r_u32(object + 72);
        velocity_x = r_u32(object + 136);
        w_u32(object + 72, x + velocity_x);
        y = r_u32(object + 76);
        velocity_y = r_u32(object + 140);
        z = r_u32(object + 80);
        w_u32(object + 76, y + velocity_y);
        velocity_z = r_u32(object + 144);
        w_u32(object + 80, z + velocity_z);
        velocity_x = r_u32(object + 136);
        w_u32(object + 136, (sint32)(velocity_x * 3968) >> 12);
        velocity_y = r_u32(object + 140);
        product_y = velocity_y * 3968;
        velocity_z = r_u32(object + 144);
        product_z = velocity_z * 3968;
        w_u32(object + 140, (sint32)product_y >> 12);
        w_u32(object + 144, (sint32)product_z >> 12);
        rotation = r_u16(object + 68);
        spin = r_u16(object + 150);
        w_u16(object + 68, rotation + spin);
        if (value != 0) (void)sub_8001D708(object);
        return 0;
    }
    if (mode == 3) {
        flags = r_u32(object);
        if ((flags & 0x10000) != 0) return 0;
        contact_object = r_u32(value);
        if (r_u8(contact_object + 4) != 2) return 0;
        w_u32(object, flags | 0x10000);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 32, object + 72);
        random = sub_80017160();
        if (((random * 5) >> 15) == 0) {
            contact_object = r_u32(value);
            (void)sub_8002C4BC(contact_object);
        }
        return 0;
    }
    if (mode == 5) {
        (void)sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}
