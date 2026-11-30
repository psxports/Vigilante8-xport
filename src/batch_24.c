#include "batch.h"
#include <stdlib.h>

static void secret_copy_four_words(uint32 destination, uint32 source)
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

uint32 sub_80012050(uint32 index, uint8 frames)
{
    FUNCTION_MARKER(0x80012050, "SLUS_005.10");
    w_u8(0x80065944 + (index << 3), frames);
    return 0x80065940;
}

static uint32 visit_tree(uint32 tree, uint32 callback, uint32 value, uint32 *host_counts)
{
    uint32 kind;
    uint32 result;
    kind = r_u32(tree);
    if (kind == 0)
        return host_counts != NULL ? v8_native_200B8_count(tree + 4, host_counts, 0) : sub_800200B8(tree + 4, callback, value, 0);
    if (kind >= 3)
        return 0;
    result = visit_tree(r_u32(tree + 8), callback, value, host_counts);
    if (result != 0)
        return result;
    return visit_tree(r_u32(tree + 12), callback, value, host_counts);
}

uint32 sub_8002123C(uint32 tree, uint32 callback, uint32 value)
{
    FUNCTION_MARKER(0x8002123C, "SLUS_005.10");
    return visit_tree(tree, callback, value, NULL);
}

uint32 v8_native_2123C_count(uint32 tree, uint32 *counts)
{
    return visit_tree(tree, 0x80022044, 0, counts);
}

uint32 sub_801001AC(uint32 node, uint32 value)
{
    uint32 object;
    uint32 callback;
    FUNCTION_MARKER(0x000001AC, "SCRTBASE.DLL");
    object = r_u32(node + 8);
    if (r_s16(object + 6) != 118)
        return 0;
    callback = r_u32(object + 100);
    return callback != 0 ? v8_native_terrain_call3(callback, object, 9, value) : 0;
}

uint32 sub_80100200(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000200, "SCRTBASE.DLL");
    if (mode == 1) {
        uint32 source;
        uint32 active;
        w_u32(module + 0x2BCC, 0);
        source = sub_8001FFD4(0x80065A50, 256);
        active = sub_8003D080(0x7F000000, source, source);
        w_u32(0x80065A10, active != 0);
        w_u8(object + 8, 30);
    }
    if (mode == 1 || mode == 2) {
        uint32 tick = r_u16(object + 12);
        sint8 phase;
        w_u16(object + 12, tick + 1);
        if ((tick & 3) == 0)
            sub_80023D00();
        phase = r_u8(object + 8) - 1;
        w_u8(object + 8, phase);
        if (phase == 0) {
            uint32 tree = r_u32(0x80065A00);
            sub_8002123C(tree, module + 0x1AC, 1);
        } else if (phase < 0) {
            uint32 node = r_u32(0x80065A18);
            uint32 next = r_u32(node);
            while (next != 0) {
                uint32 other = r_u32(node + 8);
                if (r_u8(other + 4) == 2 && r_u16(other + 12) != 0 &&
                    r_s32(other + 80) <= 0x04B31FFF)
                    sub_8002002C(0x80065A18, 9, other, 0);
                node = next;
                next = r_u32(next);
            }
            if (r_s8(object + 8) == -4) {
                uint32 random = sub_80017160();
                uint32 tree;
                w_u8(object + 8, (random * 30 >> 15) + 30);
                tree = r_u32(0x80065A00);
                sub_8002123C(tree, module + 0x1AC, 0);
            }
        }
        sub_80020890(object, 60);
    } else if (mode == 17) {
        sub_80022120(object);
    }
    return 0;
}

uint32 sub_801003F4(uint32 object, uint32 sample)
{
    uint32 volume;
    sint32 channel;
    FUNCTION_MARKER(0x000003F4, "SCRTBASE.DLL");
    volume = sub_800449BC(object + 72);
    if (volume != 0) {
        channel = r_s8(object + 5);
        if (channel != 0)
            return sub_80044574(channel, volume, volume);
        {
            uint32 allocated = sub_8004410C();
            uint32 asset = r_u32(object + 88);
            uint32 table;
            w_u8(object + 5, allocated);
            table = r_u32(asset + 8);
            return sub_800443C8((sint8)allocated, table, sample, volume, allocated << 24);
        }
    }
    channel = r_s8(object + 5);
    if (channel != 0) {
        uint32 result = sub_800441C8(channel, 0);
        w_u8(object + 5, 0);
        return result;
    }
    return 0;
}

uint32 sub_801004A8(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    FUNCTION_MARKER(0x000004A8, "SCRTBASE.DLL");
    if (mode >= 10)
        return 0;
    target = r_u32(module + 0x78 + mode * 4);
    switch (target - module) {
    case 0x4E8:
        {
            uint32 child = r_u32(object + 56);
            uint32 heading = r_u16(child + 66);
            w_u16(child + 66, heading + 17);
            if (value != 0) {
                child = r_u32(object + 56);
                sub_8001D708(child);
                if ((r_u32(object) & 0x80) != 0)
                    sub_801003F4(object, 1);
            }
            return 0;
        }
    case 0x534:
        if (value == 0) {
            uint32 carrier = sub_80020778(object);
            sint32 channel = r_s8(object + 5);
            sub_800441C8(channel, carrier);
            w_u8(object + 5, 0);
        } else if (value == 1) {
            if ((r_u32(object) & 0x80) != 0)
                sub_80015368(module + 0x74);
            if (r_u32(object + 56) != 0) {
                uint32 child;
                uint32 resource;
                uint32 flags;
                sub_80020744(object);
                child = r_u32(object + 56);
                resource = r_u32(child + 48);
                flags = r_u16(resource);
                w_u16(resource, (flags & 0xFFFB) | 1);
            }
        }
        return 0;
    case 0x5C8:
        {
            uint32 other = r_u32(value);
            if (r_u8(other + 4) != 7)
                return 0;
            value = r_u16(other + 12);
        }
    case 0x5E4:
        if (sub_80022320(object, value) != 0)
            sub_80020778(object);
        return 0;
    case 0x604:
        sub_800441C8(r_s8(object + 5), target);
        return 0;
    case 0x610:
        return 0;
    default:
        abort();
    }
}

uint32 sub_80100624(uint32 object, uint32 flags)
{
    PSX_RECT rectangle;
    uint32 bounds;
    uint32 position;
    uint32 bound;
    sint32 left;
    sint32 top;
    sint32 end;
    FUNCTION_MARKER(0x00000624, "SCRTBASE.DLL");
    bounds = r_u32(object + 92);
    position = r_u32(object + 72);
    bound = r_u32(bounds + 4);
    left = (sint32)(position + bound) / 65536;
    rectangle.x = left;
    position = r_u32(object + 80);
    bound = r_u32(bounds + 12);
    top = (sint32)(position + bound) / 65536;
    rectangle.y = top;
    position = r_u32(object + 72);
    bound = r_u32(bounds + 16);
    end = (sint32)(position + bound + 0xFFFF) / 65536;
    rectangle.w = end - left;
    position = r_u32(object + 80);
    bound = r_u32(bounds + 24);
    end = (sint32)(position + bound + 0xFFFF) / 65536;
    rectangle.h = end - top;
    return sub_80024718(&rectangle, flags);
}

uint32 sub_801006F4(uint32 object, uint32 mode, uint32 value)
{
    uint32 changed;
    FUNCTION_MARKER(0x000006F4, "SCRTBASE.DLL");
    if (mode == 3)
        changed = sub_8002239C(object, value);
    else if (mode == 8)
        changed = sub_80022320(object, value);
    else
        return 0;
    if (changed == 0)
        return 0;
    sub_80100624(object, 0x8F80);
    return 0xFFFFFFFF;
}

uint32 sub_8010076C(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x0000076C, "SCRTBASE.DLL");
    if (mode == 0) {
        uint16 timer = r_u16(object + 150) - 1;
        w_u16(object + 150, timer);
        if (timer == 0 && r_s16(object + 148) != 0) {
            uint32 child = sub_8001AC44(r_u32(object + 88), 481, 152, 8);
            uint32 descriptor = sub_8001B038(object, 0x8000);
            uint32 identity = r_u16(object + 6);
            uint32 health;
            uint32 depth;
            uint32 a;
            uint32 b;
            uint32 c;
            w_u8(child + 4, 7);
            w_u32(child, 132);
            w_u16(child + 6, identity);
            health = r_u16(object + 12);
            w_u32(child + 100, module + 0x76C);
            w_u16(child + 12, health);
            sub_8002036C(child, descriptor);
            depth = r_u16(object + 148);
            w_u16(child + 150, 4);
            w_u16(child + 148, depth - 1);
            a = r_u32(object + 136);
            b = r_u32(object + 140);
            c = r_u32(object + 144);
            w_u32(child + 136, a);
            w_u32(child + 140, b);
            w_u32(child + 144, c);
            secret_copy_four_words(child + 16, object + 16);
            secret_copy_four_words(child + 32, object + 32);
            sub_80043408(object + 16, descriptor + 4, child + 36);
        }
    } else if (mode == 3) {
        uint32 flags;
        uint32 voice;
        uint32 table;
        uint32 other;
        sub_80040234(object + 72);
        flags = r_u32(object);
        w_u32(object, flags | 0x20);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 65, object + 36);
        sub_8003FEA8(object + 36, 0x08C0C000);
        other = r_u32(value);
        if (r_u8(other + 4) == 2) {
            sint32 identity = r_s16(other + 6);
            if (identity < 0)
                sub_80012050(~(uint32)identity, 20);
        }
    } else if (mode == 5) {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}
