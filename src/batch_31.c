#include "batch.h"
#include <stdlib.h>

static sint32 wildwest_divide(sint32 numerator, sint32 denominator)
{
    if (denominator == 0) return numerator < 0 ? 1 : -1;
    if (numerator == (-2147483647 - 1) && denominator == -1) return numerator;
    return numerator / denominator;
}

uint32 sub_80100234(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    uint32 selector = mode - 1;
    FUNCTION_MARKER(0x00000234, "WILDWEST.DLL");
    if (selector >= 17) return 0;
    target = r_u32(module + 0x88 + selector * 4);
    switch (target - module) {
    case 0x270:
        {
            uint32 voice = sub_8004410C();
            uint32 asset = r_u32(0x800737E8);
            sub_800443C8(voice, r_u32(asset + 8), 5, 0, voice);
            return voice;
        }
    case 0x2A4:
        if (r_u8(object + 4) == 8) {
            uint32 parent = sub_8001D5A0(object);
            sint32 identity = r_s16(parent + 6);
            if (identity < 0 && r_s32(parent + 140) >= 3052)
                sub_80012050(~(uint32)identity, 4);
        }
        return 0;
    case 0x2F8:
        sub_80022120(object);
        return 0;
    case 0x30C:
        {
            uint32 source = sub_8001FFD4(0x80065A50, 256);
            uint32 result = sub_8003D080(0x7F000000, source, source);
            w_u32(0x80065A10, result != 0);
        }
        /* fall through to the original shared timer entry */
    case 0x334:
        sub_80023D00();
        sub_80020890(object, 240);
        return 0;
    case 0x348:
        return 0;
    default:
        abort();
    }
}

uint32 sub_8010035C(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x0000035C, "WILDWEST.DLL");
    if (mode == 3) {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) != 7) return 0;
        value = r_u16(other + 12);
    } else if (mode != 8) {
        return 0;
    }
    if (sub_80022320(object, value) != 0) {
        uint32 identity = sub_8001FD9C(r_s16(object + 6));
        if (identity != 0)
            sub_80024718(psx_addr(identity + 12, sizeof(PSX_RECT)), 0x8F80);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_801003EC(uint32 object, uint32 mode, uint32 value)
{
    uint32 changed;
    FUNCTION_MARKER(0x000003EC, "WILDWEST.DLL");
    if (mode == 1) {
        w_u16(r_u32(object + 48) + 40, 20);
        return 0;
    }
    if (mode == 3) changed = sub_8002239C(object, value);
    else if (mode == 8) changed = sub_80022320(object, value);
    else return 0;
    if (changed != 0) {
        uint32 curve = sub_80042CDC(object + 72, 0);
        w_u16(curve + 8, 0xFFFF);
    }
    return 0;
}

uint32 sub_801004CC(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000004CC, "WILDWEST.DLL");
    if (mode == 1) {
        uint32 child = sub_8001AC44(r_u32(0x800737D8), 38, 128, 8);
        uint32 random;
        uint32 asset;
        uint32 sizes;
        sint32 product;
        uint32 descriptor;
        w_u8(child + 4, 3);
        random = sub_80017160();
        asset = r_u32(0x800737D8);
        sizes = r_u32(asset + 4);
        product = random * r_u32(sizes);
        w_u16(child + 70, product >> 15);
        descriptor = sub_8001B038(object, 0x8000);
        sub_8001B2FC(object, descriptor, child);
        w_u32(object, r_u32(object) | 4);
    } else if (mode == 3) {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) == 2) sub_8002C3AC(other);
    }
    return sub_800223DC(object, mode, value);
}

uint32 sub_801005E4(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000005E4, "WILDWEST.DLL");
    if (mode == 2) {
        uint32 kind = r_u16(object + 10);
        uint32 asset = r_u32(object + 88);
        uint32 sample = kind == 1 ? 2 : 1;
        sub_80044AC8(r_u32(asset + 8), sample, object + 72);
    }
    if (mode == 1 || mode == 2) {
        sint32 product = sub_80017160() * 120;
        sub_80020890(object, (product >> 15) + 60);
    }
    return sub_800223DC(object, mode, value);
}

uint32 sub_80100688(uint32 object)
{
    sint32 subcurve[8];
    uint32 curve;
    uint32 parameter;
    uint32 flags;
    FUNCTION_MARKER(0x00000688, "WILDWEST.DLL");
    curve = sub_80042CDC(object + 72, -1);
    w_u32(object + 164, curve);
    w_u32(object + 172, 1);
    parameter = sub_80042724(curve, object + 72, subcurve);
    flags = r_u32(object);
    w_u32(object + 176, parameter << 16);
    w_u32(object + 168, 3814);
    w_u32(object + 120, 0);
    w_u32(object + 116, 0);
    w_u32(object + 144, 0);
    w_u32(object, flags | 0x180);
    w_u32(object + 148, 0);
    w_u32(object + 152, 0);
    w_u16(object + 156, 16);
    w_u16(object + 158, 32);
    w_u16(object + 160, 64);
    return 64;
}

uint32 sub_8010072C(uint32 object)
{
    VECTOR direction = {0};
    SVECTOR normal;
    uint32 curve;
    uint32 forward;
    uint32 phase;
    uint32 numerator;
    uint32 length;
    uint32 squared;
    FUNCTION_MARKER(0x0000072C, "WILDWEST.DLL");
    curve = r_u32(object + 164);
    if (curve == 0) {
        sub_8001787C(object, r_u32(object + 92) + 4);
        return 0;
    }
    if ((r_u32(object) & 0x10000) != 0) {
        sint32 speed = r_u32(object + 168) - 14;
        w_u32(object + 168, speed > 0 ? speed : 0);
    }
    {
        sint32 parameter = r_s32(object + 176) / 65536;
        curve = r_u32(object + 164);
        sub_80042390(curve, parameter, object + 36, &direction);
    }
    direction.vy = 0;
    if (r_u32(object + 172) == 0) {
        direction.vx = 0 - (uint32)direction.vx;
        direction.vz = 0 - (uint32)direction.vz;
    }
    VectorNormalS(&direction, &normal);
    w_u16(object + 32, normal.vz);
    w_u16(object + 16, normal.vz);
    w_u16(object + 20, normal.vx);
    w_u16(object + 28, 0 - (uint32)(uint16)normal.vx);
    squared = (uint32)direction.vx * direction.vx + (uint32)direction.vz * direction.vz;
    length = SquareRoot0PSX(squared, 0x80060494);
    forward = r_u32(object + 172);
    phase = r_u32(object + 176);
    numerator = r_u32(object + 168);
    if (forward == 0) numerator = 0 - numerator;
    numerator <<= 16;
    phase += wildwest_divide(numerator, length);
    w_u32(object + 176, phase);
    if (phase > 0x10000000) {
        uint32 next = sub_80042698(r_u32(object + 164), object + 172);
        w_u32(object + 164, next);
        if (next != 0) {
            w_u32(object + 176, r_u32(object + 172) == 0 ? 0x10000000 : 0);
        } else {
            sint32 direction_x = r_s16(object + 20);
            uint32 speed = r_u32(object + 168);
            sint32 product = (uint32)direction_x * speed;
            uint32 flags = r_u32(object);
            w_u32(object, flags & 0xFFFFFEFF);
            w_u32(object + 128, product / 32);
            w_u32(object + 132, 0);
            direction_x = r_s16(object + 32);
            speed = r_u32(object + 168);
            product = (uint32)direction_x * speed;
            w_u32(object + 136, product / 32);
            sub_80020890(object, 120);
        }
        return 1;
    }
    return 0;
}

uint32 sub_80100950(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x00000950, "WILDWEST.DLL");
    if (mode == 0) w_u32(object + 40, r_u32(object + 40) - 1525);
    else if (mode == 5) {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_80100FA4(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    uint32 changed;
    FUNCTION_MARKER(0x00000FA4, "WILDWEST.DLL");
    if (mode >= 10) return 0;
    target = r_u32(module + 0x170 + mode * 4);
    switch (target - module) {
    case 0xFDC:
        if (r_u32(object + 48) == 0) {
            sub_800205F8(object);
            return 0xFFFFFFFF;
        }
        sub_8010072C(object);
        return 0;
    case 0x100C:
        changed = sub_8002239C(object, value);
        break;
    case 0x1020:
        changed = sub_80022320(object, value);
        break;
    case 0x104C:
        sub_8003FC50(object);
        return 0;
    case 0x105C:
        if (r_s16(value + 6) == r_s16(object + 6))
            w_u32(object, r_u32(object) | 0x10000);
        return 0;
    case 0x1084:
        return 180;
    case 0x108C:
        sub_80100688(object);
        return 0;
    case 0x1094:
        return 0;
    default:
        abort();
    }
    if (changed != 0)
        sub_8002002C(0x80065A18, 9, object, changed);
    return 0;
}

uint32 sub_801010A8(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x000010A8, "WILDWEST.DLL");
    if (mode >= 10) return 0;
    target = r_u32(module + 0x1B0 + mode * 4);
    switch (target - module) {
    case 0x10E8:
        if (r_u32(object + 48) == 0) {
            sub_800205F8(object);
            return 0xFFFFFFFF;
        }
        sub_8010072C(object);
        return 0;
    case 0x1118:
        {
            uint32 other = r_u32(value);
            if (r_u8(other + 4) == 7) {
                uint32 child = r_u32(object + 56);
                if (child != 0) {
                    uint32 health = r_u16(object + 12);
                    uint32 damage = r_u16(other + 12);
                    if ((health & 127) < damage) {
                        uint32 part = sub_8003FF28(child);
                        uint32 voice;
                        w_u16(part + 12, 0);
                        w_u32(part + 136, 0);
                        w_u32(part + 140, -3051);
                        w_u32(part + 144, 0);
                        voice = sub_8004410C();
                        sub_8004483C(voice, r_u32(0x800658FC), 41, part + 36);
                        w_u32(part + 100, 0x8003CB64);
                    }
                }
                other = r_u32(value);
                sub_80022320(object, r_u16(other + 12));
            } else if ((r_u32(object) & 1) == 0 && r_u32(value + 12) != object) {
                uint32 part = sub_8003FF28(r_u32(object + 56));
                w_u32(part + 100, 0x8003CB64);
                w_u16(part + 12, 0);
                sub_80020890(object, 300);
            }
        }
        return 0;
    case 0x1214:
        sub_80022320(object, value);
        return 0;
    case 0x1228:
        if (r_u32(object + 164) == 0) sub_8003FC50(object);
        return 0;
    case 0x1248:
        if (r_s16(value + 6) == r_s16(object + 6))
            w_u32(object, r_u32(object) | 0x10000);
        return 0;
    case 0x1270:
        return 180;
    case 0x1278:
        sub_80100688(object);
        return 0;
    case 0x1280:
        return 0;
    default:
        abort();
    }
}
