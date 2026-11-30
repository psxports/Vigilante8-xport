#include "batch.h"

static void casino_copy_four_words(uint32 destination, uint32 source)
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

uint32 sub_801006D4(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x000006D4, "CASNOCTY.DLL");
    if (mode == 2) {
        uint32 flags = r_u32(object);
        w_u32(object, flags | 2);
    } else if (mode == 0) {
        sint32 player = r_s16(object + 6);
        uint32 flags = r_u32(object);
        uint32 vehicle = r_u32(object + 120);
        uint32 controller = 0x80065C28 + ~((uint32)player) * 24;
        uint32 buttons = r_u32(controller + 8);
        sint32 state;
        if ((flags & 1) != 0) {
            sint32 velocity = r_s32(object + 128);
            uint32 position = r_u32(object + 36);
            sint32 next = r_s32(object + 132);
            w_u32(object + 36, position + (uint32)(velocity / 128));
            position = r_u32(object + 40);
            velocity = r_s32(object + 136);
            w_u32(object + 40, position + (uint32)(next / 128));
            position = r_u32(object + 44);
            w_u32(object + 44, position + (uint32)(velocity / 128));
        } else {
            sint32 kind = r_s16(controller);
            if (kind == 2) {
                if ((buttons & 0x800) != 0) {
                    sint32 tilt = r_s16(object + 164) - 16;
                    w_u16(object + 164, tilt > -682 ? tilt : -682);
                } else if ((buttons & 0x1000) != 0) {
                    sint32 tilt = r_s16(object + 164) + 16;
                    w_u16(object + 164, tilt < 682 ? tilt : 682);
                } else {
                    sint32 tilt = r_s16(object + 164);
                    uint32 raw = r_u16(object + 164);
                    w_u16(object + 164, raw - (uint32)(tilt / 16));
                }
            } else if (kind == 3) {
                sint32 axis = r_u8(controller + 16) - 128;
                w_u16(object + 164, axis * 5);
            } else if (kind == 4 || kind == 5) {
                sint32 axis = r_u8(controller + 16) - 128;
                sint32 tilt = r_s16(object + 164);
                sint32 adjusted = tilt + axis / 4;
                sint32 old;
                if (adjusted < -682)
                    adjusted = -682;
                else if (adjusted > 682)
                    adjusted = 682;
                old = r_s16(object + 164);
                w_u16(object + 164, adjusted - old / 16);
            }
            state = r_s8(vehicle + 8);
            if (state < 4) {
                sint32 tilt = r_s16(object + 164);
                sint32 magnitude = tilt < 0 ? -tilt : tilt;
                if (magnitude >= 43)
                    w_u8(vehicle + 8, 255);
            }
            state = r_s8(vehicle + 8);
            if (state < 0) {
                sint32 tilt = r_s16(object + 164);
                uint32 yaw = r_u16(vehicle + 66);
                w_u16(vehicle + 66, yaw + (uint32)(tilt / 32));
            }
            casino_copy_four_words(object + 16, vehicle + 16);
            casino_copy_four_words(object + 32, vehicle + 32);
            {
                uint32 x = r_u32(vehicle + 72);
                uint32 y = r_u32(vehicle + 76);
                uint32 z = r_u32(vehicle + 80);
                w_u32(object + 72, x);
                w_u32(object + 76, y);
                w_u32(object + 80, z);
            }
        }
        state = r_s8(vehicle + 8);
        if (state < 5) {
            flags = r_u32(object);
            if ((flags & 1) != 0 || state == 4)
                return 0;
            if (state != 2 && (buttons & 0x1000000) == 0)
                return 0;
        }
        {
            uint32 voice = sub_8004410C();
            uint32 table = r_u32(0x800658FC);
            uint32 camera;
            sub_8004483C(voice, table, 20, vehicle + 72);
            flags = r_u32(vehicle);
            w_u32(vehicle + 144, 0);
            w_u32(vehicle, flags | 0x20);
            sub_80020890(vehicle, 120);
            sub_80031294(object);
            camera = r_u32(object + 224);
            sub_8003D8C4(camera);
            flags = r_u32(object);
            w_u32(object, (flags & 0xFEFFFFDD) | 8);
        }
        state = r_s8(vehicle + 8);
        if (state == 2 || state < 0)
            w_u8(vehicle + 8, 0);
        else if (state >= 5)
            w_u32(object + 132, 0xFFFFEE1F);
    }
    return 0;
}

uint32 sub_80100A9C(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x00000A9C, "CASNOCTY.DLL");
    if (mode == 0) {
        uint16 timer = r_u16(object + 128) - 1;
        w_u16(object + 128, timer);
        if (timer == 65535) {
            uint32 asset = r_u32(object + 152);
            uint32 kind = r_u16(object + 150);
            uint32 child = sub_8001AC44(asset, kind, 160, 8);
            uint32 random = sub_80017160();
            uint32 flags = r_u32(child);
            uint32 angle = 0x800607B4 + ((random & 4095) << 2);
            sint32 sine;
            sint32 cosine;
            uint32 speed;
            sint32 product;
            uint32 vertical;
            uint32 matrix;
            uint32 x;
            uint32 y;
            uint32 z;
            w_u32(child, flags | 0x4B4);
            sine = r_s16(angle);
            speed = r_u32(object + 132);
            product = speed * (uint32)sine;
            w_u32(child + 136, product / 4096);
            cosine = r_s16(angle + 2);
            speed = r_u32(object + 132);
            product = speed * (uint32)cosine;
            w_u32(child + 144, product / 4096);
            random = sub_80017160();
            vertical = r_u32(object + 136);
            product = random * vertical;
            w_u32(child + 140, vertical + (uint32)(product >> 15));
            matrix = sub_8001D624(object);
            x = r_u32(matrix + 20);
            y = r_u32(matrix + 24);
            z = r_u32(matrix + 28);
            w_u32(child + 36, x);
            w_u32(child + 40, y);
            w_u32(child + 44, z);
            w_u32(child + 100, 0x800404C4);
            sub_800202F4(child);
            timer = r_u16(object + 130);
            w_u16(object + 128, timer);
        }
    }
    return 0;
}

uint32 sub_80100BD0(uint32 module, uint32 parent, uint16 kind)
{
    uint32 child;
    uint32 flags;
    uint32 asset;
    uint32 descriptor;
    FUNCTION_MARKER(0x00000BD0, "CASNOCTY.DLL");
    child = sub_8001D470(156);
    flags = r_u32(child);
    w_u32(child + 100, module + 0xA9C);
    w_u32(child, flags | 0xA4);
    asset = r_u32(0x800737D8);
    w_u16(child + 150, 18);
    w_u16(child + 130, 4);
    w_u16(child + 12, 2);
    w_u32(child + 132, 512);
    w_u32(child + 152, asset);
    w_u32(child + 136, 0xFFFFFA00);
    w_u32(child + 140, 0);
    descriptor = sub_8001B038(parent, kind);
    sub_8001B2FC(parent, descriptor, child);
    return sub_80020744(child);
}

uint32 sub_8003D898(uint32 camera)
{
    uint32 mode;
    uint32 result;
    FUNCTION_MARKER(0x8003D898, "SLUS_005.10");
    mode = r_u32(0x80065314);
    w_u16(camera + 140, mode == 1 ? -160 : -256);
    result = mode == 1 ? 80 : 160;
    w_u16(camera + 144, result);
    return result;
}

uint32 sub_8003D8C4(uint32 camera)
{
    uint32 object;
    uint32 size;
    FUNCTION_MARKER(0x8003D8C4, "SLUS_005.10");
    sub_8003D898(camera);
    object = r_u32(camera + 128);
    w_u16(camera + 142, 0);
    size = r_u32(object + 84);
    w_u16(camera + 146, 11444);
    w_u32(camera + 152, 204800);
    w_u32(camera + 148, size + 122880);
    return 11444;
}
