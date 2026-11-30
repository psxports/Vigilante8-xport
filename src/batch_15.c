#include "batch.h"
#include <stdlib.h>

uint32 sub_8001D5E0(uint32 object)
{
    FUNCTION_MARKER(0x8001D5E0, "SLUS_005.10");
    while (r_u32(object + 60) != 0)
        object = sub_8001D5A0(object);
    return object;
}

uint32 sub_80100C30(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x00000C30, "HOOVRDAM.DLL");
    if (mode >= 18)
        return 0;
    target = r_u32(module + 0xA8 + mode * 4);
    switch (target - module) {
    case 0xC74:
        if (value != 0) {
            uint32 timer = r_u32(object + 128) - value;
            w_u32(object + 128, timer);
            if ((sint32)timer < 0) {
                do {
                    uint32 frame = r_u32(object + 132);
                    uint32 data = r_u32(object + 136);
                    uint32 current = r_u32(object + 128);
                    uint32 source = data + ((frame & 7) << 7);
                    uint32 i;
                    w_u32(object + 128, current + 6);
                    for (i = 0; i < 128; i += 16) {
                        uint32 a = r_u32(source + i);
                        uint32 b = r_u32(source + i + 4);
                        uint32 c = r_u32(source + i + 8);
                        uint32 d = r_u32(source + i + 12);
                        w_u32(0x8008F660 + i, a);
                        w_u32(0x8008F664 + i, b);
                        w_u32(0x8008F668 + i, c);
                        w_u32(0x8008F66C + i, d);
                    }
                    w_u32(object + 132, frame + 1);
                } while (r_s32(object + 128) < 0);
            }
        }
        {
            uint32 random = sub_80017160();
            w_u32(module + 0x1B88, random);
        }
        return 0;
    case 0xD1C:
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
        }
        /* fall through to the timer */
    case 0xD58:
        sub_80023D00();
        sub_80020890(object, 240);
        return 0;
    case 0xD74:
        {
            uint32 voice = sub_8004410C();
            uint32 owner = r_u32(0x800659FC);
            uint32 asset = r_u32(owner + 88);
            uint32 table = r_u32(asset + 8);
            sub_800443C8(voice, table, 1, 0, voice);
            return voice;
        }
    case 0xDB0:
        sub_80022120(object);
        return 0;
    case 0xDC4:
        {
            uint32 z = r_u32(value + 8);
            if (z - 82575360 > 0x540000) {
                uint32 root = sub_8001D5E0(object);
                uint32 flags = r_u32(root);
                uint32 owner;
                uint32 asset;
                uint32 node;
                uint32 model;
                uint32 voice;
                uint32 table;
                uint32 carrier;
                uint32 random;
                uint32 camera;
                if ((flags & 0x2000000) != 0)
                    return 0;
                sub_8002C958(root, -150, module + 0x98, 0);
                owner = r_u32(0x800659FC);
                asset = r_u32(owner + 88);
                sub_80101BB8(1, module, root + 36, asset, 0x24D, 0x24C, 4, 60);
                node = r_u32(root + 56);
                while (node != 0) {
                    model = r_u32(node + 48);
                    w_u16(model + 40, 64);
                    node = r_u32(node + 52);
                }
                model = r_u32(root + 104);
                if (model != 0)
                    w_u16(model + 40, 64);
                voice = r_u8(root + 211);
                if (voice == 0) {
                    voice = sub_8004410C();
                    w_u8(root + 211, voice);
                    voice &= 255;
                }
                asset = r_u32(0x800737E8);
                table = r_u32(asset + 8);
                carrier = sub_800443C8(voice, table, 3, 0, asset);
                sub_80044574(r_s8(root + 5), 0, carrier);
                flags = r_u32(root);
                w_u32(root + 100, module + 0x6CC);
                w_u8(root + 8, 0);
                w_u32(root, (flags | 0x3000020) & 0xFFFFFFFD);
                random = sub_80017160();
                w_u8(root + 210, ((random << 2) >> 15) + 60);
                w_u32(root + 128, 0);
                w_u32(root + 132, 117120);
                w_u32(root + 136, 0);
                sub_80020890(root, 60);
                camera = r_u32(root + 224);
                if (camera != 0) {
                    uint32 points = sub_800116F4(64);
                    uint32 kind = r_u8(root + 210);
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
                    w_u32(points + 24, 0x05470000);
                    w_u32(points + 20, 0x0020F800);
                    w_u32(points + 28, 360);
                    coordinate = r_u32(destination + 72);
                    w_u32(points + 32, coordinate);
                    coordinate = r_u32(destination + 76);
                    w_u32(points + 36, coordinate - 73728);
                    coordinate = r_u32(destination + 80);
                    w_u32(points + 40, coordinate + 327680);
                    w_u32(points + 44, 0);
                    sub_8003DBB0(camera, points);
                }
            } else if (r_u8(object + 4) == 8) {
                uint32 counter = r_u32(module + 0x1B88) + 1;
                w_u32(module + 0x1B88, counter);
                if ((counter & 15) == 0) {
                    uint32 parent = sub_8001D5A0(object);
                    sint32 velocity = r_s32(parent + 140);
                    uint32 owner;
                    uint32 asset;
                    uint32 child;
                    uint32 x;
                    uint32 y;
                    uint32 z;
                    if (velocity < 3814) {
                        owner = r_u32(0x800659FC);
                        asset = r_u32(owner + 88);
                        child = sub_8001AC44(asset, 0x24B, 128, 8);
                    } else {
                        uint32 flags = r_u32(object);
                        uint32 kind;
                        owner = r_u32(0x800659FC);
                        kind = (flags & 0x80000) != 0 ? 0x249 : 0x24A;
                        asset = r_u32(owner + 88);
                        child = sub_8001AC44(asset, kind, 128, 8);
                        w_u16(child + 66, sub_80016C88(parent + 16));
                    }
                    w_u8(child + 4, 1);
                    w_u32(child, 36);
                    x = r_u32(value);
                    y = r_u32(value + 4);
                    z = r_u32(value + 8);
                    w_u32(child + 72, x);
                    w_u32(child + 76, y);
                    w_u32(child + 80, z);
                    w_u32(child + 100, 0x8003E80C);
                    sub_8002036C(child, parent);
                }
            }
        }
        return 0;
    case 0x10E0:
        return sub_8001D470(140);
    case 0x10F0:
        sub_80045088(r_u32(object + 136));
        return 0;
    case 0x10FC:
        return 0;
    default:
        abort();
    }
}
