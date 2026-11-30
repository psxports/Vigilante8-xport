#include "batch.h"
#include <stdlib.h>

uint32 sub_80101118(uint32 object, uint32 mode, uint32 value)
{
    uint32 damage = value;
    FUNCTION_MARKER(0x00001118, "HOOVRDAM.DLL");
    if (mode == 3) {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) != 7)
            return 0;
        damage = r_u16(other + 12);
    } else if (mode != 8) {
        return 0;
    }
    if (sub_80022320(object, damage) != 0) {
        uint32 voice = sub_8004410C();
        uint32 asset = r_u32(object + 88);
        uint32 table = r_u32(asset + 8);
        sub_8004483C(voice, table, 6, object + 36);
    }
    return 0;
}

uint32 sub_801011B0(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000011B0, "HOOVRDAM.DLL");
    if (mode == 0 && value != 0) {
        uint32 phase = r_u8(object + 9);
        uint32 frame = r_u32(0x80065310);
        sint32 sine = r_s16(0x800607B4 + (((frame + phase) << 7) & 0x3F80));
        uint32 y = r_u32(object + 76);
        uint32 flags = r_u32(object);
        uint32 volume;
        w_u32(object + 40, y + sine * 10);
        if ((flags & 0x20000) == 0)
            w_u32(object, flags & 0xFFFEFFFF);
        flags = r_u32(object);
        w_u32(object, flags & 0xFFFDFFFF);
        volume = sub_800449BC(object + 36);
        sub_80044574(r_s8(object + 5), volume, volume);
    } else if (mode == 3) {
        uint32 flags = r_u32(object);
        if ((flags & 0x10000) == 0) {
            uint32 other = r_u32(value);
            uint32 voice;
            uint32 table;
            sub_80040234(other + 36);
            voice = sub_8004410C();
            other = r_u32(value);
            table = r_u32(0x800658FC);
            sub_8004483C(voice, table, 65, other + 36);
        }
        flags = r_u32(object);
        w_u32(object, flags | 0x30000);
    } else if (mode == 1) {
        uint32 flags = r_u32(object);
        uint32 y = r_u32(object + 76);
        uint32 voice;
        uint32 asset;
        uint32 table;
        w_u8(object + 4, 7);
        w_u16(object + 12, 10);
        w_u32(object, flags | 0x80);
        w_u32(object + 76, y - 40960);
        voice = sub_8004410C();
        asset = r_u32(object + 88);
        w_u8(object + 5, voice);
        table = r_u32(asset + 8);
        sub_800443C8((sint8)voice, table, 2, 0, voice << 24);
    } else if (mode == 4) {
        sub_800441C8(r_s8(object + 5), 4);
    }
    return 0;
}

uint32 sub_8010135C(uint32 object, uint32 mode, uint32 value)
{
    uint32 result;
    FUNCTION_MARKER(0x0000135C, "HOOVRDAM.DLL");
    if (mode == 3)
        result = sub_8002239C(object, value);
    else if (mode == 8)
        result = sub_80022320(object, value);
    else
        return 0;
    if (result != 0) {
        sint32 kind = r_s16(object + 6);
        uint32 target = sub_80021888(kind + 1000);
        if (target != 0)
            return v8_native_205F8(target);
    }
    return 0;
}

uint32 sub_801013E0(uint32 object, uint32 mode, uint32 value)
{
    uint32 result;
    FUNCTION_MARKER(0x000013E0, "HOOVRDAM.DLL");
    if (mode == 3)
        result = sub_8002239C(object, value);
    else if (mode == 8)
        result = sub_80022320(object, value);
    else
        return 0;
    if (result != 0) {
        sint32 kind = r_s16(object + 6);
        uint32 area = sub_8001FD9C(kind + 1000);
        if (area != 0)
            sub_80024718((const PSX_RECT *)psx_addr(area + 12, sizeof(PSX_RECT)), 0);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_80101464(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x00001464, "HOOVRDAM.DLL");
    if (mode >= 5)
        return 0;
    target = r_u32(module + 0x148 + mode * 4);
    switch (target - module) {
    case 0x149C:
        {
            uint32 z = r_u32(object + 44);
            w_u32(object + 44, z - 15258);
            if (value != 0) {
                uint32 volume = sub_800449BC(object + 36);
                sub_80044574(r_s8(object + 5), volume, volume);
            }
        }
        break;
    case 0x14CC:
        {
            uint32 other = r_u32(value);
            if (r_u8(other + 4) == 2) {
                uint32 point = other + 36;
                uint32 voice;
                uint32 table;
                w_u32(other + 132, 0xFFF70F80);
                sub_80040234(point);
                voice = sub_8004410C();
                table = r_u32(0x800658FC);
                sub_8004483C(voice, table, 65, point);
            }
        }
        break;
    case 0x1520:
        sub_800205F8(object);
        break;
    case 0x1530:
        {
            uint32 voice = sub_8004410C();
            uint32 asset = r_u32(object + 88);
            uint32 table;
            w_u8(object + 5, voice);
            table = r_u32(asset + 8);
            sub_800443C8((sint8)voice, table, 2, 0, voice << 24);
        }
        break;
    case 0x1560:
        sub_800441C8(r_s8(object + 5), target);
        break;
    case 0x156C:
        break;
    default:
        abort();
    }
    return 0;
}

uint32 sub_80101580(uint32 module, uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x00001580, "HOOVRDAM.DLL");
    if (mode == 0) {
        sint32 state = r_s8(object + 8);
        uint32 raw = r_u16(object + 68);
        sint16 angle = state != 0 ? raw + 16 : raw - 16;
        w_u16(object + 68, angle);
        if ((state != 0 && angle >= 513) || (state == 0 && angle < -512)) {
            uint32 asset = r_u32(object + 88);
            uint32 child = sub_8001AC44(asset, 607, 128, 8);
            uint32 flags = r_u32(child);
            uint32 coordinate;
            uint32 voice;
            uint32 table;
            w_u8(child + 4, 7);
            w_u16(child + 12, 25);
            w_u32(child, flags | 0x184);
            coordinate = r_u32(object + 72);
            w_u32(child + 72, coordinate);
            coordinate = r_u32(object + 76);
            w_u32(child + 76, coordinate + 86016);
            coordinate = r_u32(object + 80);
            w_u32(child + 100, module + 0x1464);
            w_u32(child + 80, coordinate);
            sub_80020778(object);
            sub_8002036C(child, object);
            sub_80020890(child, 512);
            voice = sub_8004410C();
            table = r_u32(0x800658FC);
            sub_8004483C(voice, table, 65, child + 72);
        }
        sub_8001D708(object);
    } else if (mode == 3) {
        uint32 state = r_u8(object + 8);
        uint32 flags = r_u32(object);
        w_u8(object + 8, state ^ 1);
        w_u32(object, flags | 0x20);
        sub_80020890(object, 240);
        sub_80020744(object);
    } else if (mode == 1) {
        w_u8(object + 4, 3);
    } else if (mode == 2) {
        uint32 flags = r_u32(object);
        w_u32(object, flags & 0xFFFFFFDF);
    }
    return 0;
}

static sint32 hoover_wrapped_abs(uint32 value)
{
    return (sint32)value < 0 ? (sint32)(0 - value) : (sint32)value;
}

uint32 sub_80101734(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00001734, "HOOVRDAM.DLL");
    if (mode == 3) {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) == 2 && (r_u32(object) & 0x10000) != 0) {
            uint32 flags = r_u32(other);
            uint32 voice;
            uint32 asset;
            uint32 table;
            uint32 carrier;
            uint32 camera;
            sint32 destination_kind;
            sint32 source_kind;
            if ((flags & 0x2000000) != 0)
                return 0;
            voice = r_u8(other + 211);
            if (voice == 0) {
                voice = sub_8004410C();
                w_u8(other + 211, voice);
                voice &= 255;
            }
            asset = r_u32(object + 88);
            table = r_u32(asset + 8);
            sub_800443C8(voice, table, 3, 0, asset);
            voice = sub_8004410C();
            asset = r_u32(object + 88);
            table = r_u32(asset + 8);
            carrier = sub_800447E8(voice, table, 4, other + 36);
            sub_80044574(r_s8(other + 5), 0, carrier);
            flags = r_u32(other);
            w_u32(other + 100, module + 0x6CC);
            w_u8(other + 8, 8);
            w_u32(other, (flags | 0x3000020) & 0xFFFFFFFD);
            do {
                uint32 random = sub_80017160();
                uint32 kind = ((random << 2) >> 15) + 60;
                w_u8(other + 210, kind);
                destination_kind = kind & 255;
                source_kind = r_s16(object + 6);
            } while (destination_kind == source_kind);
            sub_80020890(other, 60);
            camera = r_u32(other + 224);
            if (camera != 0) {
                uint32 points = sub_800116F4(64);
                uint32 kind = r_u8(other + 210);
                uint32 destination = sub_80021888(kind);
                uint32 x = r_u32(camera + 72);
                uint32 y = r_u32(camera + 76);
                uint32 z = r_u32(camera + 80);
                uint32 coordinate;
                w_u32(points, x);
                w_u32(points + 4, y);
                w_u32(points + 8, z);
                w_u32(points + 12, 120);
                w_u32(points + 16, 0x039F0000);
                w_u32(points + 24, 0x05210000);
                w_u32(points + 20, 0x0025F800);
                w_u32(points + 28, 240);
                coordinate = r_u32(destination + 72);
                w_u32(points + 32, coordinate);
                coordinate = r_u32(destination + 76);
                w_u32(points + 36, coordinate - 73728);
                coordinate = r_u32(destination + 80);
                w_u32(points + 40, coordinate + ((sint32)coordinate > 0x0520FFFF ? -327680 : 327680));
                w_u32(points + 44, 0);
                sub_8003DBB0(camera, points);
            }
        } else {
            sub_8002239C(object, value);
        }
    } else if (mode == 8) {
        uint32 attacker = r_u32(0x1F80000C);
        if (r_u8(attacker + 4) == 2) {
            sint32 yaw = r_s16(object + 66);
            uint32 velocity = r_u32(attacker + 128);
            sint32 speed = yaw != 0 ? (sint32)(0 - velocity) : (sint32)velocity;
            if (speed > 390528) {
                uint32 y = r_u32(attacker + 40);
                uint32 own_y = r_u32(object + 76);
                if (hoover_wrapped_abs(y + 73728 - own_y) <= 65535) {
                    uint32 z = r_u32(attacker + 44);
                    uint32 own_z = r_u32(object + 80);
                    if (hoover_wrapped_abs(z - own_z) <= 40959) {
                        uint32 flags = r_u32(object);
                        w_u32(object, flags | 0x10000);
                        sub_80020890(object, 0);
                        return 1;
                    }
                }
            }
        }
        {
            uint32 flags = r_u32(object);
            w_u32(object, flags & 0xFFFEFFFF);
            sub_80022320(object, value);
        }
    } else if (mode == 2) {
        uint32 flags = r_u32(object);
        w_u32(object, flags & 0xFFFEFFFF);
    }
    return 0;
}

uint32 sub_80101A98(uint32 object, uint32 mode, uint32 value)
{
    uint32 result;
    FUNCTION_MARKER(0x00001A98, "HOOVRDAM.DLL");
    if (mode == 3)
        result = sub_8002239C(object, value);
    else if (mode == 8)
        result = sub_80022320(object, value);
    else
        return 0;
    if (result != 0) {
        PSX_RECT rectangle;
        sint32 x = r_s32(object + 72);
        rectangle.x = x / 65536;
        x = r_s32(object + 80);
        rectangle.y = x / 65536;
        rectangle.w = 1;
        rectangle.h = 1;
        sub_80024718(&rectangle, 0x8F80);
    }
    return 0;
}
