#include "batch.h"
#include <stdlib.h>

static void valley_copy_four(uint32 destination, uint32 source)
{
    uint32 a = r_u32(source);
    uint32 b = r_u32(source + 4);
    uint32 c = r_u32(source + 8);
    uint32 d = r_u32(source + 12);
    w_u32(destination, a);
    w_u32(destination + 4, b);
    w_u32(destination + 8, c);
    w_u32(destination + 12, d);
}

static sint32 valley_divide_nonzero(sint32 numerator, sint32 denominator)
{
    if (numerator == (-2147483647 - 1) && denominator == -1)
        return numerator;
    return numerator / denominator;
}

uint32 sub_80021D6C(uint32 kind)
{
    uint32 source;
    FUNCTION_MARKER(0x80021D6C, "SLUS_005.10");
    source = sub_8001FFD4(0x80065A50, kind);
    return source != 0 ? sub_80021C6C(source) : 0;
}

uint32 sub_801002C4(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x000002C4, "VALLYFRM.DLL");
    if (mode == 1)
    {
        sub_80045088(object);
        return 0xFFFFFFFF;
    }
    if (mode == 7)
    {
        uint32 owner = r_u32(0x800659FC);
        w_u32(owner + 88, object);
        return sub_8001D470(128);
    }
    return 0;
}

uint32 sub_8010031C(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x0000031C, "VALLYFRM.DLL");
    if (mode >= 18)
        return 0;
    target = r_u32(module + 0x58 + mode * 4);
    switch (target - module)
    {
        case 0x360:
            if (value != 0)
            {
                uint32 timer = r_u32(object + 128) - value;
                w_u32(object + 128, timer);
                if ((sint32)timer < 0)
                {
                    do
                    {
                        uint32 frame = r_u32(object + 132);
                        uint32 data = r_u32(object + 136);
                        uint32 current = r_u32(object + 128);
                        uint32 source = data + ((frame & 7) << 7);
                        uint32 i;
                        w_u32(object + 128, current + 6);
                        for (i = 0; i < 128; i += 16)
                            valley_copy_four(0x8008F660 + i, source + i);
                        w_u32(object + 132, frame + 1);
                    } while (r_s32(object + 128) < 0);
                }
            }
            w_u32(module + 0x1304, sub_80017160());
            return 0;
        case 0x408:
            if (r_s16(object + 6) == 97)
            {
                uint32 identity = sub_8001FD9C(97);
                if (identity != 0)
                    sub_80024718(psx_addr(identity + 12, sizeof(PSX_RECT)), 0x8F80);
            }
            sub_80022120(object);
            return 0;
        case 0x444:
        {
            uint32 data;
            uint32 source;
            uint32 result;
            w_u32(object, 128);
            data = sub_80100190(50);
            w_u32(object + 136, data);
            source = sub_8001FFD4(0x80065A50, 256);
            result = sub_8003D080(0x7F000000, source, source);
            w_u32(0x80065A10, result != 0);
            w_u32(module + 0x1308, 0);
        }
            /* fall through to the shared timer entry */
        case 0x488:
            sub_80023D00();
            sub_80020890(object, 240);
            return 0;
        case 0x4A4:
            if (r_u8(object + 4) == 8)
            {
                uint32 counter = r_u32(module + 0x1304) + 1;
                w_u32(module + 0x1304, counter);
                if ((counter & 15) == 0)
                {
                    uint32 parent = sub_8001D5A0(object);
                    sint32 speed = r_s32(parent + 140);
                    uint32 owner = r_u32(0x800659FC);
                    uint32 kind = 390;
                    uint32 spawned;
                    uint32 x;
                    uint32 y;
                    uint32 z;
                    if (speed >= 3814)
                        kind = (r_u32(object) & 0x80000) != 0 ? 388 : 389;
                    spawned = sub_8001AC44(r_u32(owner + 88), kind, 128, 8);
                    w_u8(spawned + 4, 1);
                    w_u32(spawned, 36);
                    x = r_u32(value);
                    y = r_u32(value + 4);
                    z = r_u32(value + 8);
                    w_u32(spawned + 72, x);
                    w_u32(spawned + 76, y);
                    w_u32(spawned + 80, z);
                    w_u16(spawned + 66, sub_80016C88(parent + 16));
                    w_u32(spawned + 100, 0x8003E80C);
                    sub_8002036C(spawned, parent);
                }
            }
            return 0;
        case 0x574:
        {
            uint32 voice = sub_8004410C();
            uint32 owner = r_u32(0x800659FC);
            uint32 asset = r_u32(owner + 88);
            uint32 table = r_u32(asset + 8);
            sub_800443C8(voice, table, 4, 0, voice);
            return voice;
        }
        case 0x5B0:
            return sub_8001D470(140);
        case 0x5C0:
            sub_80045088(r_u32(object + 136));
            return 0;
        case 0x5CC:
            return 0;
        default:
            abort();
    }
}

uint32 sub_801005E8(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000005E8, "VALLYFRM.DLL");
    if (mode == 0)
    {
        uint32 roll = r_u16(object + 68);
        uint32 flags = r_u32(object);
        w_u16(object + 68, roll + 136);
        if ((flags & 1) == 0)
        {
            uint32 x = r_u32(object + 72);
            uint32 vx = r_u32(object + 136);
            uint32 y;
            uint32 vy;
            uint32 z;
            uint32 vz;
            uint32 other;
            w_u32(object + 72, x + vx);
            y = r_u32(object + 76);
            vy = r_u32(object + 140);
            z = r_u32(object + 80);
            w_u32(object + 76, y + vy);
            vz = r_u32(object + 144);
            w_u32(object + 80, z + vz);
            vy = r_u32(object + 140);
            other = r_u32(object + 132);
            w_u32(object + 140, vy + 56);
            if (other != 0)
            {
                sint32 dx = r_u32(other + 72) - r_u32(object + 72);
                sint32 dy = r_u32(other + 76) - r_u32(object + 76);
                sint32 dz = r_u32(other + 80) - r_u32(object + 80);
                uint64 squared = (uint64)((sint64)dx * dx) + (uint64)((sint64)dz * dz);
                sint32 vertical;
                sint32 adjustment;
                sint32 divisor;
                uint32 root;
                sub_800170C8(squared, squared >> 32);
                vertical = r_s32(object + 140);
                adjustment = (uint32)dy * 112;
                squared = (uint64)((sint64)vertical * vertical) + (uint64)(sint64)adjustment;
                root = sub_800170C8(squared, squared >> 32);
                divisor = root - r_u32(object + 140);
                if (divisor != 0)
                {
                    sint32 desired = valley_divide_nonzero((uint32)dx * 56, divisor);
                    uint32 current = r_u32(object + 136);
                    sint32 delta = (uint32)desired - current;
                    w_u32(object + 136, current + delta / 16);
                    desired = valley_divide_nonzero((uint32)dz * 56, divisor);
                    current = r_u32(object + 144);
                    delta = (uint32)desired - current;
                    w_u32(object + 144, current + delta / 16);
                }
            }
        }
        sub_8001D708(object);
        {
            sint32 ground = sub_80025400(r_u32(object + 36), r_u32(object + 44));
            if (r_s32(object + 40) < ground)
                return 0;
        }
    }
    else if (mode == 3)
    {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) == 1)
            return 0;
        sub_800441C8(r_s8(object + 5), 0);
        other = r_u32(value);
        if (r_u8(other + 4) == 2)
        {
            uint32 numerator = r_u16(object + 12) << 11;
            uint32 denominator = r_u16(other + 162);
            uint32 ratio = denominator != 0 ? numerator / denominator : 0xFFFFFFFF;
            sint32 velocity[3];
            uint32 i;
            for (i = 0; i < 3; ++i)
                velocity[i] = r_u32(object + 136 + i * 4) * ratio;
            v8_native_176F8(other, velocity, object + 36);
        }
        {
            uint32 voice = sub_8004410C();
            uint32 asset = r_u32(object + 88);
            sub_8004483C(voice, r_u32(asset + 8), 0, object + 36);
        }
        sub_8003FEA8(object + 36, 0x08000040);
        w_u32(object, r_u32(object) | 0x20);
        sub_80020890(object, 30);
        return 0;
    }
    else if (mode != 2)
    {
        return 0;
    }
    sub_8003FD24(object + 36, 17);
    sub_8004483C(r_s8(object + 5), r_u32(0x800658FC), 12, object + 36);
    sub_800205F8(object);
    return 0xFFFFFFFF;
}

uint32 sub_80100964(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 matrix;
    uint32 node;
    uint32 next;
    uint32 preferred = 0;
    uint32 fallback = 0;
    uint32 preferred_distance = 0xFFFFFFFF;
    uint32 fallback_distance = 0xFFFFFFFF;
    uint32 projectile;
    uint32 i;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 voice;
    FUNCTION_MARKER(0x00000964, "VALLYFRM.DLL");
    if (mode == 1)
    {
        uint32 random = sub_80017160();
        w_u16(r_u32(object + 56) + 68, random);
        return 0;
    }
    if (mode == 0)
    {
        uint32 child = r_u32(object + 56);
        w_u16(child + 68, r_u16(child + 68) + 68);
        if (value != 0)
            sub_8001D708(r_u32(object + 56));
        return 0;
    }
    if (mode == 3)
    {
        if (sub_8002239C(object, value) == 0)
            return 0;
    }
    else if (mode != 8 || sub_80022320(object, value) == 0)
    {
        return 0;
    }
    matrix = sub_8001D624(r_u32(object + 56));
    node = r_u32(0x80065A18);
    next = r_u32(node);
    while (next != 0)
    {
        uint32 other = r_u32(node + 8);
        if (r_u8(other + 4) == 2 && r_u16(other + 12) != 0)
        {
            uint32 distance = sub_80016AAC(object + 72, other + 72);
            if (r_s16(other + 6) > 0 && distance < preferred_distance)
            {
                preferred = other;
                preferred_distance = distance;
            }
            else if (distance < fallback_distance)
            {
                fallback = other;
                fallback_distance = distance;
            }
        }
        node = next;
        next = r_u32(next);
    }
    if (preferred == 0)
        preferred = fallback;
    projectile = sub_80045134(sub_8001D564(r_u32(object + 56)), 152);
    w_u32(projectile + 132, preferred);
    w_u16(projectile + 6, r_u16(object + 6));
    for (i = 0; i < 32; i += 16)
        valley_copy_four(projectile + 16 + i, matrix + i);
    x = r_u32(matrix + 20);
    y = r_u32(matrix + 24);
    z = r_u32(matrix + 28);
    w_u32(projectile + 72, x);
    w_u32(projectile + 76, y);
    w_u32(projectile + 80, z);
    w_u8(projectile + 4, 7);
    w_u32(projectile, 128);
    w_u16(projectile + 12, 100);
    w_u32(projectile + 100, module + 0x5E8);
    sub_800202F4(projectile);
    x = r_s16(projectile + 20);
    y = r_s16(projectile + 26);
    w_u32(projectile + 136, x << 1);
    w_u32(projectile + 140, y << 1);
    z = r_s16(projectile + 32);
    w_u32(projectile + 144, z << 1);
    voice = sub_8004410C();
    w_u8(projectile + 5, voice);
    sub_8004483C((sint8)voice, r_u32(r_u32(object + 88) + 8), 1, projectile + 36);
    return 0;
}

static void valley_damage_descriptor(uint32 object, uint32 damage)
{
    uint32 flags = r_u32(object);
    uint32 descriptor = r_u32(object + 120);
    uint32 original = r_u16(descriptor);
    if ((flags & 4) != 0)
        w_u16(descriptor, 0);
    sub_80022320(object, damage);
    w_u16(descriptor, original);
}

uint32 sub_80100C1C(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    uint32 selector = mode - 1;
    FUNCTION_MARKER(0x00000C1C, "VALLYFRM.DLL");
    if (selector >= 8)
        return 0;
    target = r_u32(module + 0xB8 + selector * 4);
    switch (target - module)
    {
        case 0xC64:
        {
            uint32 component = r_u32(value + 12);
            uint32 child = r_u32(object + 56);
            if (component == child)
            {
                if (sub_8002239C(component, value) != 0)
                {
                    w_u8(object + 8, 30);
                    w_u16(object + 70, r_u16(0x800659D0));
                    sub_800207C4(object);
                    sub_80020890(object, 120);
                }
            }
            else
            {
                uint32 other = r_u32(value);
                if (r_u8(other + 4) == 7)
                    valley_damage_descriptor(object, r_u16(other + 12));
            }
        }
            return 0;
        case 0xCD0:
            valley_damage_descriptor(object, value);
            return 0;
        case 0xCFC:
        {
            uint32 node = r_u32(0x80065A18);
            uint32 next = r_u32(node);
            while (next != 0)
            {
                uint32 other = r_u32(node + 8);
                if (r_u8(other + 4) == 2 && r_u16(other + 12) != 0 && (sint32)sub_80016AAC(other + 36, object + 72) <= 0x4AFFF)
                    break;
                node = next;
                next = r_u32(next);
            }
            if (next == 0)
            {
                sub_80020890(object, 15);
                return 0;
            }
            w_u8(object + 8, 1);
        }
            /* fall through to the original byte countdown */
        case 0xD90:
        {
            uint8 remaining = r_u8(object + 8) - 1;
            w_u8(object + 8, remaining);
            if (remaining == 0)
            {
                uint32 descriptor = r_u32(object + 120);
                uint32 original = r_u16(descriptor);
                w_u16(descriptor, 0);
                sub_8003FC50(object);
                w_u16(descriptor, original);
                return 0xFFFFFFFF;
            }
            {
                uint32 voice = sub_8004410C();
                uint32 asset = r_u32(object + 88);
                sub_8004483C(voice, r_u32(asset + 8), 2, object + 36);
            }
        }
            return 0;
        case 0xDF8:
            sub_800207F8(object);
            sub_800207C4(r_u32(object + 56));
            {
                uint32 child = r_u32(object + 56);
                uint32 kind;
                uint32 asset;
                uint32 x;
                uint32 base;
                uint32 z;
                w_u16(child + 12, 14);
                kind = sub_8003FBC8(object);
                asset = r_u32(object + 88);
                x = r_u32(object + 72);
                base = r_u32(asset);
                z = r_u32(object + 80);
                w_u32(object + 120, base + kind * 28 + 28);
                w_u32(object + 76, sub_80025400(x, z));
            }
            return 0;
        case 0xE50:
            return 0;
        default:
            abort();
    }
}

uint32 sub_80100E70(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x00000E70, "VALLYFRM.DLL");
    if (mode == 5)
    {
        uint32 detached = sub_8001D564(object);
        sub_8001AF48(object, detached);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_80100EB4(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000EB4, "VALLYFRM.DLL");
    if (mode == 1)
    {
        uint32 voice;
        uint32 asset;
        w_u32(object, 132);
        voice = sub_8004410C();
        asset = r_u32(object + 88);
        w_u8(object + 5, voice);
        sub_800443C8((sint8)voice, r_u32(asset + 8), 3, 0, voice << 24);
        return 0;
    }
    if (mode == 4)
    {
        sub_800441C8(r_s8(object + 5), 0);
        return 0;
    }
    if (mode == 3)
    {
        uint32 other = r_u32(value);
        sint8 state;
        uint32 voice;
        if (r_u8(other + 4) != 2)
            return 0;
        state = r_s8(object + 8);
        if (state == 0)
            w_u32(other + 136, r_u32(other + 136) - 78080);
        else if (state == 1)
            w_u32(other + 128, r_u32(other + 128) - 78080);
        else if (state == 2)
            w_u32(other + 128, r_u32(other + 128) + 78080);
        if ((sub_80017160() & 31) == 0)
            sub_8002C4BC(other);
        voice = sub_8004410C();
        sub_8004483C(voice, r_u32(r_u32(object + 88) + 8), 5, object + 36);
        return 0;
    }
    if (mode == 0)
    {
        sint8 state = r_s8(object + 8);
        if (state == 0)
        {
            uint32 previous = r_u32(object + 44);
            uint32 current = previous - 7629;
            w_u32(object + 44, current);
            if (((sint32)current <= 0x4D3FFFF && (sint32)previous > 0x4D40000) || ((sint32)current <= 0x4B4FFFF && (sint32)previous > 0x4B50000))
            {
                uint32 x = r_u32(object + 36);
                uint32 y = r_u32(object + 40);
                uint32 z = r_u32(object + 44);
                uint32 copy;
                w_u32(object + 72, x);
                w_u32(object + 76, y);
                w_u32(object + 80, z);
                copy = sub_80021C6C(object);
                w_u8(copy + 8, 1);
                w_u16(copy + 66, 1024);
                sub_8002036C(copy, object);
                copy = sub_80021C6C(object);
                w_u8(copy + 8, 2);
                w_u16(copy + 66, -1024);
                sub_8002036C(copy, object);
            }
            else if (r_s32(object + 44) <= 0x4A8FFFF)
            {
                w_u32(module + 0x1308, r_u32(module + 0x1308) - 1);
                sub_800205F8(object);
                return 0xFFFFFFFF;
            }
        }
        else if (state == 1)
        {
            uint32 x = r_u32(object + 36) - 7629;
            w_u32(object + 36, x);
            if ((sint32)x <= 0x33DFFFF)
            {
                sub_800205F8(object);
                return 0xFFFFFFFF;
            }
        }
        else if (state == 2)
        {
            uint32 x = r_u32(object + 36) + 7629;
            w_u32(object + 36, x);
            if ((sint32)x > 0x3920000)
            {
                sub_800205F8(object);
                return 0xFFFFFFFF;
            }
        }
        {
            uint32 phase = r_u8(object + 9);
            uint32 tick = r_u32(0x80065310);
            if (((tick - phase) & 3) == 0)
            {
                uint32 child = sub_8001AC44(r_u32(0x800737D8), 31, 128, 8);
                uint32 random;
                w_u32(child, 16);
                random = sub_80017160();
                w_u32(child + 36, ((random & 255) - 128) << 10);
                w_u32(child + 40, 0);
                w_u32(child + 44, -81920);
                w_u32(child + 100, module + 0xE70);
                sub_8001D4F0(object, child);
            }
        }
        if (value != 0)
        {
            uint32 volume = sub_800446DC(object + 36);
            sub_80044574(r_s8(object + 5), volume, volume);
        }
    }
    return 0;
}

uint32 sub_80101220(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint8 remaining;
    sint32 count;
    FUNCTION_MARKER(0x00001220, "VALLYFRM.DLL");
    if (mode == 1)
    {
        w_u8(object + 8, sub_8003FC94(object));
        return 0;
    }
    if (mode == 3)
    {
        if (sub_8002239C(object, value) == 0)
            return 0;
    }
    else if (mode != 8 || sub_80022320(object, value) == 0)
    {
        return 0;
    }
    remaining = r_u8(object + 8) - 1;
    w_u8(object + 8, remaining);
    count = r_s32(module + 0x1308);
    if (remaining == 0 && count < 2)
    {
        uint32 spawned;
        w_u32(module + 0x1308, (uint32)count + 1);
        spawned = sub_80021D6C(1000);
        sub_8002036C(spawned, object);
    }
    return 0;
}
