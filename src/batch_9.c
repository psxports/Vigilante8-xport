#include "batch.h"

uint32 sub_80100168(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x00000168, "CASNOCTY.DLL");
    if (mode == 1) {
        if (r_s8(object + 8) != 0) {
            uint32 model = r_u32(object + 48);
            uint32 asset;
            uint32 flags;
            sub_8001BDDC(model, 0x80020000);
            w_u32(object + 48, 0);
            asset = r_u32(0x800737D8);
            sub_8001ADD0(object, asset, 36, 8);
            flags = r_u32(object);
            w_u32(object, flags | 0x34);
        } else {
            w_u32(object + 100, 0x800223DC);
        }
    } else if (mode == 5) {
        uint32 table = r_u32(0x800658FC);
        sub_80044AC8(table, 59, object + 72);
    }
    return 0;
}

uint32 sub_8010020C(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x0000020C, "CASNOCTY.DLL");
    if (mode == 0) {
        uint32 node = r_u32(object + 56);
        uint32 yaw = r_u16(node + 66);
        w_u16(node + 66, yaw + 17);
        if (value != 0) {
            node = r_u32(object + 56);
            sub_8001D708(node);
        }
        return 0;
    }
    if (mode == 1) {
        uint32 flags = r_u32(object);
        uint32 random;
        uint32 node;
        w_u32(object, flags | 0x80);
        random = sub_80017160();
        node = r_u32(object + 56);
        w_u16(node + 66, random);
    }
    return sub_800223DC(object, mode, value);
}

uint32 sub_801002BC(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000002BC, "CASNOCTY.DLL");
    if (mode == 2) {
        w_u16(object + 128, 65535);
        return 0;
    }
    if (mode == 3) {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) == 2)
            sub_800176F8(other, module + 0x7C, object + 72);
        return 0;
    }
    if (mode == 0) {
        uint16 timer = r_u16(object + 128) - 1;
        uint32 node;
        w_u16(object + 128, timer);
        if (timer == 65535) {
            uint32 asset = r_u32(0x800737D8);
            uint32 child = sub_8001AC44(asset, 32, 160, 8);
            if (child != 0) {
                uint32 random = sub_80017160();
                uint32 flags = r_u32(child);
                uint32 angle = 0x800607B4 + ((random & 4095) << 2);
                sint32 sine;
                sint32 cosine;
                uint32 speed;
                sint32 product;
                uint32 vertical;
                w_u32(child, flags | 0x410);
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
                w_u32(child + 72, 0);
                w_u32(child + 140, vertical + (uint32)(product >> 15));
                w_u32(child + 76, 0);
                w_u32(child + 80, 0);
                w_u32(child + 100, 0x8004042C);
                sub_8001D4F0(object, child);
            }
            timer = r_u16(object + 130);
            w_u16(object + 128, timer);
        }
        node = r_u32(object + 56);
        if (node == 0) {
            sub_800205F8(object);
            return 0xFFFFFFFF;
        }
        do {
            uint32 yaw = r_u16(node + 68);
            uint32 x = r_u32(node + 72);
            uint32 vx = r_u32(node + 136);
            uint32 y = r_u32(node + 76);
            uint32 vy = r_u32(node + 140);
            uint32 z = r_u32(node + 80);
            uint32 vz = r_u32(node + 144);
            w_u16(node + 68, yaw + 32);
            w_u32(node + 72, x + vx);
            w_u32(node + 76, y + vy);
            w_u32(node + 80, z + vz);
            if (value != 0)
                sub_8001D708(node);
            node = r_u32(node + 52);
        } while (node != 0);
    }
    return 0;
}

uint32 sub_801004E8(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000004E8, "CASNOCTY.DLL");
    if (mode == 1) {
        w_u32(object, 256);
        w_u8(object + 4, 3);
    } else if (mode == 2) {
        uint32 child = sub_8001D470(156);
        uint32 word0 = r_u32(object + 16);
        uint32 word1 = r_u32(object + 20);
        uint32 word2 = r_u32(object + 24);
        uint32 word3 = r_u32(object + 28);
        uint32 x;
        uint32 z;
        uint32 height;
        uint32 flags;
        uint32 voice;
        uint32 table;
        w_u32(child + 16, word0);
        w_u32(child + 20, word1);
        w_u32(child + 24, word2);
        w_u32(child + 28, word3);
        word0 = r_u32(object + 32);
        word1 = r_u32(object + 36);
        word2 = r_u32(object + 40);
        word3 = r_u32(object + 44);
        w_u32(child + 32, word0);
        w_u32(child + 36, word1);
        w_u32(child + 40, word2);
        w_u32(child + 44, word3);
        x = r_u32(child + 36);
        z = r_u32(child + 44);
        height = sub_80025400(x, z);
        flags = r_u32(child);
        w_u32(child + 40, height);
        w_u32(child + 100, module + 0x2BC);
        w_u32(child + 84, 0x40000);
        w_u8(child + 4, 7);
        w_u32(child + 92, module + 0x94);
        w_u16(child + 130, 4);
        w_u32(child + 132, 512);
        w_u16(child + 12, mode);
        w_u32(child, flags | 0x184);
        w_u32(child + 136, 0xFFFFF800);
        w_u32(child + 140, 0);
        sub_800202F4(child);
        sub_80020890(child, 60);
        sub_8001AC08(object);
        sub_800207C4(object);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 59, object + 72);
    } else if (mode == 3) {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) == 2) {
            uint32 flags = r_u32(object);
            w_u32(object, flags | 0x20);
            sub_80020890(object, 15);
        }
    } else if (mode == 5) {
        uint32 flags;
        sub_8001D708(object);
        flags = r_u32(object);
        w_u32(object, flags & 0xFFFFFFDF);
        sub_800207F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

void sub_80044AC8(uint32 table, uint32 sample, uint32 point)
{
    uint32 volume;
    FUNCTION_MARKER(0x80044AC8, "SLUS_005.10");
    volume = sub_800449BC(point);
    if (volume != 0) {
        uint32 voice = sub_8004410C();
        sub_80044484(voice, table, sample, volume);
    }
}
