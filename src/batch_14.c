#include "batch.h"
#include <string.h>

uint32 sub_80021888(sint32 kind)
{
    uint32 result;
    FUNCTION_MARKER(0x80021888, "SLUS_005.10");
    result = sub_80020000(0x80065A18, kind, 0);
    if (result == 0) {
        uint32 tree = r_u32(0x80065A00);
        return sub_8002111C(tree, kind, 0);
    }
    return result;
}

uint32 sub_80031294(uint32 object)
{
    uint32 flags;
    uint32 health;
    uint32 callback;
    FUNCTION_MARKER(0x80031294, "SLUS_005.10");
    flags = r_u32(object);
    health = r_u16(object + 12);
    w_u32(object, flags & 0xFDFFFFFF);
    if (health == 0)
        return sub_8002BC18(object);
    callback = r_u8(object + 208) == 12 ? 0x80030F34 : 0x8002E2BC;
    w_u32(object + 100, callback);
    return callback;
}

uint32 sub_801006CC(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000006CC, "HOOVRDAM.DLL");
    if (mode == 0) {
        sint32 vx = r_s32(object + 128);
        uint32 x = r_u32(object + 36);
        sint32 vy = r_s32(object + 132);
        uint32 y;
        sint32 vz;
        uint32 z;
        w_u32(object + 36, x + (uint32)(vx / 128));
        y = r_u32(object + 40);
        vz = r_s32(object + 136);
        w_u32(object + 40, y + (uint32)(vy / 128));
        z = r_u32(object + 44);
        w_u32(object + 44, z + (uint32)(vz / 128));
        if (value != 0) {
            uint32 volume = sub_800446DC(object + 36);
            uint32 voice = r_u8(object + 211);
            sub_80044574(voice, volume, volume);
        }
    } else if (mode == 2) {
        uint32 old = r_u8(object + 8);
        sint32 state = (sint8)old;
        w_u8(object + 8, old + 1);
        if (state == 0 || state == 8) {
            uint32 kind = r_u8(object + 210);
            uint32 target = sub_80021888(kind);
            uint32 shift = r_s8(object + 8) == 1 ? 8 : 7;
            uint32 descriptor;
            MATRIX matrix = {0};
            uint32 words[4];
            uint32 flags;
            uint32 node;
            uint32 model;
            uint32 coordinate;
            uint32 delta;
            w_u8(object + 8, 1);
            descriptor = sub_8001B038(target, 0x8000);
            v8_native_1D68C(&matrix, target, descriptor);
            memcpy(words, matrix.m, 16);
            w_u32(object + 16, words[0]);
            w_u32(object + 20, words[1]);
            w_u32(object + 24, words[2]);
            w_u32(object + 28, words[3]);
            w_u16(object + 32, matrix.m[2][2]);
            flags = r_u32(object);
            node = r_u32(object + 56);
            w_u32(object, flags | 2);
            while (node != 0) {
                model = r_u32(node + 48);
                w_u16(model + 40, 0);
                node = r_u32(node + 52);
            }
            model = r_u32(object + 104);
            if (model != 0)
                w_u16(model + 40, 0);
            coordinate = r_u32(object + 36);
            delta = (uint32)matrix.t[0] - coordinate;
            w_u32(object + 128, (sint32)(delta << 7) >> shift);
            coordinate = r_u32(object + 40);
            delta = (uint32)matrix.t[1] - coordinate;
            w_u32(object + 132, (sint32)(delta << 7) >> shift);
            coordinate = r_u32(object + 44);
            delta = (uint32)matrix.t[2] - coordinate;
            w_u32(object + 136, (sint32)(delta << 7) >> shift);
            w_u32(object + 144, 0);
            w_u32(object + 148, 0);
            w_u32(object + 152, 0);
            sub_80020890(object, 1u << shift);
        } else if (state == 1) {
            uint32 asset = r_u32(0x800737E8);
            uint32 voice = r_u8(object + 211);
            uint32 table = r_u32(asset + 8);
            sint32 x;
            sint32 y;
            sint32 z;
            uint32 flags;
            sub_800447E8(voice, table, 5, object + 36);
            x = r_s16(object + 20);
            w_u8(object + 211, 0);
            flags = r_u32(object);
            w_u32(object, flags & 0xFEFFFFFD);
            y = r_s16(object + 26);
            w_u32(object + 128, x * 9155 / 32);
            w_u32(object + 132, y * 9155 / 32);
            z = r_s16(object + 32);
            w_u32(object + 136, z * 9155 / 32);
            sub_80020890(object, 30);
        } else if (state == 2) {
            uint32 flags = r_u32(object);
            w_u8(object + 8, 0);
            w_u32(object, flags & 0xFFFFFFDF);
            sub_80031294(object);
        }
    }
    return 0;
}
