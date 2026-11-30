#include "batch.h"

uint32 sub_8001FD9C(sint32 kind)
{
    uint32 node;
    uint32 next;
    FUNCTION_MARKER(0x8001FD9C, "SLUS_005.10");
    node = r_u32(0x80065AA0);
    next = r_u32(node);
    while (next != 0) {
        if (r_s16(node + 10) == kind)
            return node;
        node = next;
        next = r_u32(node);
    }
    return 0;
}

uint32 sub_80020000(uint32 list, sint32 kind, uint32 excluded)
{
    uint32 node;
    FUNCTION_MARKER(0x80020000, "SLUS_005.10");
    node = sub_8001FF58(list, kind, excluded);
    return node != 0 ? r_u32(node + 8) : 0;
}

uint32 sub_8002111C(uint32 tree, sint32 kind, uint32 excluded)
{
    FUNCTION_MARKER(0x8002111C, "SLUS_005.10");
    for (;;) {
        uint32 type = r_u32(tree);
        uint32 result;
        if (type == 0)
            return sub_80020000(tree + 4, kind, excluded);
        if (type >= 3)
            return 0;
        result = sub_8002111C(r_u32(tree + 8), kind, excluded);
        if (result != 0)
            return result;
        tree = r_u32(tree + 12);
    }
}

uint32 sub_80021830(sint32 kind, uint32 excluded)
{
    uint32 tree;
    FUNCTION_MARKER(0x80021830, "SLUS_005.10");
    tree = r_u32(0x80065A00);
    return sub_8002111C(tree, kind, excluded);
}

uint32 sub_8003FBC8(uint32 object)
{
    uint32 descriptor;
    uint32 type;
    uint32 table;
    uint32 index;
    FUNCTION_MARKER(0x8003FBC8, "SLUS_005.10");
    descriptor = r_u32(object + 88);
    type = r_u16(object + 10);
    table = r_u32(descriptor);
    index = r_u16(table + 28 * type + 54);
    while (index != 0xFFFF) {
        uint32 code = r_u16(table + 28 * index + 28);
        if ((code >> 8) == 255 && code != 0xFFFF)
            return index;
        index = r_u16(table + 28 * index + 52);
    }
    return 0;
}

uint32 sub_8003FC50(uint32 object)
{
    uint32 part;
    FUNCTION_MARKER(0x8003FC50, "SLUS_005.10");
    part = sub_8003FBC8(object);
    if (part == 0)
        return 0;
    sub_8003FAC4(object, r_u32(object + 88), part);
    return 1;
}

uint32 sub_801000EC(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000000EC, "AIRGRAVE.DLL");
    if (mode == 1) {
        uint32 source = sub_8001FFD4(0x80065A50, 0x100);
        uint32 result = sub_8003D080(0x7F000000, source, source);
        w_u32(0x80065A10, result != 0);
    }
    if (mode == 1 || mode == 2) {
        sub_80023D00();
        sub_80020890(object, 240);
    } else if (mode == 17) {
        uint32 kind = r_u16(object + 6);
        if (kind - 104 < 3 && (r_u32(object) & 0x4000) != 0) {
            object = sub_80021830(kind, object);
            if (object != 0) {
                uint32 record = sub_8001FD9C(r_s16(object + 6));
                uint32 callback = r_u32(object + 100);
                if (callback != 0)
                    v8_native_terrain_call3(callback, object, 8, 0xFFFFFFFF);
                if (record != 0)
                    sub_80024718((const PSX_RECT *)psx_addr(record + 12, 8), 0x8F80);
            }
        }
        sub_80022120(object);
    }
    return 0;
}

uint32 sub_8010059C(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x0000059C, "AIRGRAVE.DLL");
    if (mode == 0) {
        uint32 x = r_u32(object + 72);
        uint32 dx = r_u32(object + 136);
        uint32 y;
        uint32 dy;
        uint32 z;
        uint32 dz;
        uint32 angle;
        sint32 ground;
        sint32 height;
        w_u32(object + 72, x + dx);
        y = r_u32(object + 76);
        dy = r_u32(object + 140);
        z = r_u32(object + 80);
        w_u32(object + 76, y + dy);
        dz = r_u32(object + 144);
        w_u32(object + 80, z + dz);
        angle = ratan2(r_s32(object + 140), 7629);
        x = r_u32(object + 72);
        z = r_u32(object + 80);
        dy = r_u32(object + 140);
        w_u16(object + 64, 0 - angle);
        w_u32(object + 140, dy + 56);
        ground = (sint32)sub_80025400(x, z);
        height = r_s32(object + 76);
        if (ground >= height) {
            sub_8001D708(object);
            return 0;
        }
    } else if (mode == 3) {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) == 7)
            return 0;
    } else {
        return 0;
    }
    sub_8003FC50(object);
    sub_800205F8(object);
    return 0xFFFFFFFF;
}
