#include "batch.h"

uint32 sub_80101A90(uint32 image, uint32 object, uint32 mode)
{
    if (image == 0) {
        FUNCTION_MARKER(0x00001A90, "CASNOCTY.DLL");
    } else if (image == 1) {
        FUNCTION_MARKER(0x00000A18, "HOOVRDAM.DLL");
    } else {
        abort();
    }
    if (mode == 2) {
        w_u16(object + 128, 65535);
    } else if (mode == 5) {
        w_u32(object + 96, 0);
    } else if (mode == 0) {
        uint16 timer = r_u16(object + 128) - 1;
        w_u16(object + 128, timer);
        if (timer == 65535) {
            uint32 asset = r_u32(object + 152);
            uint32 kind = r_u16(object + 150);
            uint32 child = sub_8001AC44(asset, kind, 128, 8);
            uint32 random = sub_80017160();
            uint32 size = r_u32(object + 84);
            sint32 product = (random << 1) * size;
            w_u32(child + 40, 0);
            w_u32(child + 36, (uint32)(product >> 15) - size);
            random = sub_80017160();
            size = r_u32(object + 84);
            product = (random << 1) * size;
            w_u32(child + 100, 0x8003E80C);
            w_u32(child + 44, (uint32)(product >> 15) - size);
            sub_8001D4F0(object, child);
            timer = r_u16(object + 130);
            w_u16(object + 128, timer);
        }
        if (r_u32(object + 56) == 0) {
            sub_800205F8(object);
            return 0xFFFFFFFF;
        }
    }
    return 0;
}

uint32 sub_80101BB8(uint32 image, uint32 module, uint32 point, uint32 asset, uint16 kind,
    uint16 child_kind, uint16 interval, uint32 lifetime)
{
    uint32 child;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 flags;
    uint32 voice;
    uint32 table;
    if (image == 0) {
        FUNCTION_MARKER(0x00001BB8, "CASNOCTY.DLL");
    } else if (image == 1) {
        FUNCTION_MARKER(0x00000B40, "HOOVRDAM.DLL");
    } else {
        abort();
    }
    child = sub_8001AC44(asset, kind, 156, 8);
    sub_80016DA8(child + 16);
    x = r_u32(point);
    y = r_u32(point + 4);
    z = r_u32(point + 8);
    w_u32(child + 36, x);
    w_u32(child + 40, y);
    w_u32(child + 44, z);
    flags = r_u32(child);
    w_u32(child + 100, module + (image == 0 ? 0x1A90 : 0xA18));
    w_u32(child + 84, 0x8000);
    w_u32(child + 152, asset);
    w_u16(child + 150, child_kind);
    w_u32(child, flags | 0xA4);
    w_u16(child + 130, interval);
    sub_800202F4(child);
    sub_80020890(child, lifetime);
    voice = sub_8004410C();
    table = r_u32(asset + 8);
    sub_800447E8(voice, table, image == 0 ? 1 : 0, point);
    return child;
}

uint32 sub_80101CA8(uint32 image, uint32 object, uint32 mode)
{
    if (image == 0) {
        FUNCTION_MARKER(0x00001CA8, "CASNOCTY.DLL");
    } else if (image == 1) {
        FUNCTION_MARKER(0x0000036C, "HOOVRDAM.DLL");
    } else {
        abort();
    }
    if (mode == 1) {
        sub_80045088(object);
        return 0xFFFFFFFF;
    }
    if (mode == 7) {
        uint32 owner = r_u32(0x800659FC);
        w_u32(owner + 88, object);
        return sub_8001D470(128);
    }
    return 0;
}

uint32 sub_80022C78(uint32 node)
{
    uint32 previous;
    uint32 next;
    uint32 tail;
    FUNCTION_MARKER(0x80022C78, "SLUS_005.10");
    previous = r_u32(node + 4);
    next = r_u32(node);
    w_u32(next + 4, previous);
    w_u32(previous, next);
    tail = r_u32(0x80065A78);
    w_u32(0x80065A78, node);
    w_u32(tail, node);
    w_u32(node + 4, tail);
    w_u32(node, 0x80065A74);
    w_u32(node + 8, 0);
    return 0x80065A74;
}

uint32 sub_80101D00(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00001D00, "CASNOCTY.DLL");
    if (mode == 1) {
        w_u8(object + 4, 3);
        w_u32(object + 128, object + 132);
        w_u32(object + 132, 0);
        w_u32(object + 136, object + 128);
    } else if (mode == 6) {
        return 140;
    } else if (mode == 3) {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) == 2) {
            uint32 flags = r_u32(other);
            if ((flags & 0x4000) != 0) {
                uint32 node = sub_8001FE50(object + 128, other);
                uint32 frame = r_u32(0x80065310);
                uint32 owner;
                uint32 asset;
                w_u32(node + 12, (frame + 300) | 1);
                flags = r_u32(object);
                if ((flags & 1) == 0)
                    sub_80020890(object, 60);
                owner = r_u32(0x800659FC);
                asset = r_u32(owner + 88);
                sub_80101BB8(0, module, other + 36, asset, 0x58B, 0x58A, 4, 60);
                flags = r_u32(other);
                w_u32(other, flags & 0xFFFFBFFF);
                sub_8002002C(0x80065A18, 9, other, 0xFFFFBFFF);
            } else {
                uint32 node = sub_8001FF0C(object + 128, other);
                uint32 deadline = r_u32(node + 12);
                w_u32(node + 12, deadline | 1);
            }
        }
    } else if (mode == 2) {
        uint32 node = r_u32(object + 128);
        uint32 next = r_u32(node);
        uint32 active = 0;
        uint32 carrier = 0;
        sint32 voice;
        if (next != 0) {
            do {
                uint32 deadline = r_u32(node + 12);
                if ((deadline & 1) != 0) {
                    uint32 other = r_u32(node + 8);
                    uint32 health = r_u16(other + 12);
                    if (health != 0) {
                        uint32 frame = r_u32(0x80065310);
                        uint32 cleared = deadline & 0xFFFFFFFE;
                        w_u32(node + 12, cleared);
                        carrier = cleared < frame;
                        if (carrier != 0) {
                            other = r_u32(node + 8);
                            sub_8002C6FC(other, -20, module + 0x110, 1);
                            voice = r_s8(object + 5);
                            carrier = voice;
                            active = 1;
                            if (voice == 0) {
                                uint32 allocated = sub_8004410C();
                                uint32 asset = r_u32(object + 88);
                                uint32 table;
                                w_u8(object + 5, allocated);
                                table = r_u32(asset + 8);
                                carrier = sub_800443C8((sint8)allocated, table, 2, 0, allocated << 24);
                            }
                        }
                        other = r_u32(node + 8);
                        carrier = sub_8002002C(0x80065A18, 9, other, carrier);
                        node = next;
                        next = r_u32(next);
                        continue;
                    }
                }
                {
                    uint32 other = r_u32(node + 8);
                    uint32 flags = r_u32(other);
                    w_u32(other, flags | 0x4000);
                    carrier = sub_80022C78(node);
                }
                node = next;
                next = r_u32(next);
            } while (next != 0);
        }
        if (active == 0) {
            voice = r_s8(object + 5);
            if (voice == 0)
                goto timer;
            sub_800441C8(voice, carrier);
            w_u8(object + 5, 0);
        }
        voice = r_s8(object + 5);
        if (voice != 0) {
            uint32 volume = sub_800446DC(object + 72);
            voice = r_s8(object + 5);
            sub_80044574(voice, volume, volume);
        }
timer:
        {
            uint32 tail = r_u32(object + 136);
            if (tail != object + 128)
                sub_80020890(object, 60);
        }
    }
    return 0;
}

uint32 sub_80101FE0(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00001FE0, "CASNOCTY.DLL");
    if (mode == 1) {
        uint32 phase = r_u8(object + 9);
        sub_80020890(object, phase + 120);
    } else if (mode == 0) {
        uint32 volume = sub_800449BC(object + 72);
        sint32 voice;
        if (volume != 0) {
            voice = r_s8(object + 5);
            sub_80044574(voice, volume, volume);
        } else {
            uint32 carrier;
            sub_80020778(object);
            carrier = sub_80020890(object, 120);
            voice = r_s8(object + 5);
            sub_800441C8(voice, carrier);
            w_u8(object + 5, 0);
        }
    } else if (mode == 2) {
        uint32 volume = sub_800449BC(object + 72);
        if (volume != 0) {
            uint32 voice;
            uint32 asset;
            uint32 table;
            if (r_s8(object + 5) != 0)
                sub_80015368(module + 0x11C);
            voice = sub_8004410C();
            asset = r_u32(object + 88);
            w_u8(object + 5, voice);
            table = r_u32(asset + 8);
            sub_800443C8((sint8)voice, table, 3, volume, voice << 24);
            sub_80020744(object);
        } else {
            sub_80020890(object, 120);
        }
    } else {
        return sub_800223DC(object, mode, value);
    }
    return 0;
}
