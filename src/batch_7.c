#include "batch.h"
#include <stdlib.h>

uint32 sub_800207F8(uint32 object)
{
    uint32 flags;
    FUNCTION_MARKER(0x800207F8, "SLUS_005.10");
    flags = r_u32(object);
    if ((flags & 4) == 0)
        return 0;
    w_u32(object, flags & ~4);
    return sub_8001FE8C(0x80065A80, object);
}

uint32 sub_8010007C(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x0000007C, "CANYNLND.DLL");
    if (mode == 1) {
        uint32 source = sub_8001FFD4(0x80065A50, 256);
        uint32 result = sub_8003D080(0x7F000000, source, source);
        w_u32(0x80065A10, result != 0);
        w_u32(module + 0x12A0, module + 0x12A4);
        w_u32(module + 0x12A4, 0);
        w_u32(module + 0x12A8, module + 0x12A0);
        w_u32(module + 0x12AC, 0);
    }
    if (mode == 1 || mode == 2) {
        sub_80023D00();
        sub_80020890(object, 240);
    } else if (mode == 17) {
        if (value != 0 && r_u8(object + 4) == 7 &&
            (r_u32(object) & 0x800000) != 0 && r_s16(r_u32(object + 128) + 6) < 0) {
            sint32 bounds[4];
            uint32 tree;
            uint32 selected;
            bounds[0] = r_u32(object + 36) - 1024000;
            bounds[1] = r_u32(object + 36) + 1024000;
            bounds[2] = r_u32(object + 44) - 1024000;
            bounds[3] = r_u32(object + 44) + 1024000;
            tree = r_u32(0x80065A00);
            selected = sub_80021A30(tree, 49, 49, bounds);
            if (selected != 0) {
                uint32 callback;
                if (r_s32(module + 0x12AC) >= 6) {
                    uint32 head = r_u32(module + 0x12A0);
                    uint32 oldest = r_u32(head + 8);
                    callback = r_u32(oldest + 100);
                    if (callback != 0)
                        v8_native_terrain_call3(callback, oldest, 2, 0);
                }
                callback = r_u32(selected + 100);
                if (callback != 0)
                    v8_native_terrain_call3(callback, selected, 9, 0);
            }
        } else {
            sub_80022120(object);
        }
    }
    return 0;
}

uint32 sub_80100BE8(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000BE8, "CANYNLND.DLL");
    if (mode == 0) {
        uint32 pitch = r_u16(object + 64);
        uint32 yaw = r_u16(object + 66);
        w_u16(object + 64, pitch + 91);
        w_u16(object + 66, yaw + 68);
        if (value != 0)
            sub_8001D708(object);
    } else if (mode == 1) {
        w_u8(object + 4, 3);
        w_u32(object, 132);
    }
    return 0;
}

uint32 sub_80100C50(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x00000C50, "CANYNLND.DLL");
    if (mode == 0) {
        uint32 x;
        uint32 y;
        uint32 z;
        sub_80017324(object);
        if ((r_u32(object) & 2) == 0)
            w_u32(object + 132, r_u32(object + 132) - 5760);
        x = r_u32(object + 36);
        y = r_u32(object + 40);
        z = r_u32(object + 44);
        w_u32(object + 72, x);
        w_u32(object + 76, y);
        w_u32(object + 80, z);
    }
    return 0;
}

uint32 sub_80100CBC(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000CBC, "CANYNLND.DLL");
    if (mode == 1) {
        w_u8(object + 4, 3);
        w_u32(object, 34);
        sub_80020890(object, 1800);
    } else if (mode == 2) {
        sint32 state = r_s8(object + 8);
        if (state == 0) {
            uint32 child = sub_8001AC44(r_u32(object + 88), 703, 128, 8);
            uint32 x;
            uint32 y;
            uint32 z;
            uint32 flags;
            w_u32(child + 100, module + 0xBE8);
            x = r_u32(object + 72);
            w_u32(child + 72, x);
            y = r_u32(object + 76);
            w_u32(child + 76, y - 81920);
            z = r_u32(object + 80);
            w_u32(child + 80, z);
            sub_8002036C(child, 1);
            flags = r_u32(object);
            w_u32(object + 116, child);
            w_u32(object, flags & ~0x20);
            sub_80020890(object, 900);
            w_u8(object + 8, 1);
        } else if (state == 1) {
            uint32 flags;
            sub_800205F8(r_u32(object + 116));
            sub_80020890(object, 1800);
            flags = r_u32(object);
            w_u8(object + 8, 0);
            w_u32(object, flags | 0x20);
        } else if (state == 2) {
            uint32 descriptor = r_u32(object + 88);
            uint32 kind = r_u16(object + 10);
            uint32 mover = r_u32(object + 120);
            uint32 child = sub_8001AC44(descriptor, kind, 128, 8);
            uint32 source;
            uint32 x;
            uint32 y;
            uint32 z;
            uint32 voice;
            uint32 table;
            uint32 flags;
            w_u32(child, 36);
            source = r_u32(object + 116);
            x = r_u32(source + 72);
            y = r_u32(source + 76);
            z = r_u32(source + 80);
            w_u32(child + 72, x);
            w_u32(child + 76, y);
            w_u32(child + 80, z);
            w_u32(child + 100, 0x8003E80C);
            sub_8002036C(child, mover);
            sub_8003FEA8(child + 72, 0x0800FF00);
            voice = sub_8004410C();
            descriptor = r_u32(object + 88);
            table = r_u32(descriptor + 8);
            sub_800447E8(voice, table, 1, child + 72);
            x = r_u32(child + 72);
            w_u32(mover + 36, x);
            y = r_u32(child + 76);
            w_u32(mover + 40, y - 409600);
            z = r_u32(child + 80);
            w_u32(mover + 128, 0);
            w_u32(mover + 44, z);
            w_u32(mover + 132, 0);
            w_u32(mover + 136, 0);
            flags = r_u32(mover);
            w_u32(mover, flags & 0xFCFFFFDD);
            sub_80031294(mover);
            w_u8(object + 8, 0);
            sub_80020890(object, 1800);
        }
    } else if (mode == 3) {
        uint32 mover = r_u32(value);
        if (r_u8(mover + 4) == 2) {
            uint32 child = r_u32(object + 116);
            uint32 follower = r_u32(mover + 224);
            uint32 flags;
            uint32 voice;
            uint32 descriptor;
            uint32 table;
            uint32 result;
            uint32 destination;
            uint32 position;
            sub_800205F8(child);
            w_u32(object, r_u32(object) | 0x20);
            w_u32(object + 120, r_u32(value));
            voice = sub_8004410C();
            descriptor = r_u32(object + 88);
            table = r_u32(descriptor + 8);
            result = sub_800447E8(voice, table, 1, object + 72);
            sub_80044574(r_s8(mover + 5), 0, result);
            flags = r_u32(mover);
            w_u32(mover + 100, module + 0xC50);
            w_u32(mover, (flags | 0x03000000) & ~2);
            destination = r_u32(object + 72);
            position = r_u32(mover + 36);
            w_u32(mover + 128, (sint32)((destination - position) << 7) / 120);
            destination = r_u32(object + 76);
            position = r_u32(mover + 40);
            w_u32(mover + 132, (sint32)((destination - position) << 7) / 120);
            destination = r_u32(object + 80);
            position = r_u32(mover + 44);
            w_u32(mover + 136, (sint32)((destination - position) << 7) / 120);
            w_u32(mover + 144, 0);
            w_u32(mover + 148, 0x8000);
            w_u32(mover + 152, 0);
            if (follower != 0) {
                sint32 x = r_s16(follower + 20);
                flags = r_u32(follower);
                w_u32(follower, flags | 0xC0000);
                w_u16(follower + 132, -x * 1525 / 4096);
                w_u16(follower + 134, -3051);
                w_u16(follower + 136, -r_s16(follower + 32) * 1525 / 4096);
            }
            w_u32(object, r_u32(object) & ~2);
            sub_80020844(object);
            sub_8001AC08(object);
            sub_800207C4(object);
            return 0xFFFFFFFF;
        }
    } else if (mode == 5) {
        uint32 mover = r_u32(object + 120);
        uint32 flags = r_u32(object);
        uint32 follower = r_u32(mover + 224);
        uint32 voice;
        uint32 random;
        sint32 kind;
        uint32 destination;
        uint32 target;
        uint32 position;
        w_u32(object, flags | 2);
        sub_800207F8(object);
        voice = sub_8004410C();
        sub_800447E8(voice, r_u32(0x800658FC), 37, object + 72);
        sub_8003FEA8(object + 72, 0x0800FF00);
        w_u32(mover, r_u32(mover) | 0x22);
        random = sub_80017160();
        kind = ((sint32)(random * 3) >> 15) - 25;
        target = sub_8001FFD4(0x80065A50, kind);
        w_u32(object + 116, target);
        destination = r_u32(target + 72);
        position = r_u32(mover + 36);
        w_u32(mover + 128, (sint32)((destination - position) << 7) / 300);
        target = r_u32(object + 116);
        position = r_u32(mover + 40);
        destination = r_u32(target + 76);
        w_u32(mover + 132, (sint32)((destination - (position + 409600)) << 7) / 300);
        target = r_u32(object + 116);
        position = r_u32(mover + 44);
        destination = r_u32(target + 80);
        w_u32(mover + 136, (sint32)((destination - position) << 7) / 300);
        w_u32(mover + 148, 0);
        if (follower != 0)
            w_u32(follower, r_u32(follower) & ~0x40000);
        w_u8(object + 8, 2);
        sub_80020890(object, 300);
    }
    return 0;
}

uint32 sub_80101274(uint32 image, uint32 object, uint32 mode)
{
    switch (image) {
    case 0:
        FUNCTION_MARKER(0x00001274, "CANYNLND.DLL");
        break;
    case 1:
        FUNCTION_MARKER(0x0000013C, "CASNOCTY.DLL");
        break;
    case 2:
        FUNCTION_MARKER(0x00001B5C, "HOOVRDAM.DLL");
        break;
    case 3:
        FUNCTION_MARKER(0x000004A0, "WILDWEST.DLL");
        break;
    default:
        abort();
    }
    if (mode == 1) {
        uint32 primitive = r_u32(object + 48);
        w_u16(primitive + 40, 20);
        w_u32(object + 100, 0x800223DC);
    }
    return 0;
}
