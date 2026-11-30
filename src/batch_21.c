#include "batch.h"

uint32 sub_800402B8(uint32 pool, uint32 descriptor, uint16 kind, uint32 bytes,
    sint32 count, uint32 incoming_v1)
{
    uint32 head = 0, result = incoming_v1;
    sint32 index;
    FUNCTION_MARKER(0x800402B8, "SLUS_005.10");
    for (index = 0; index < count; ++index) {
        result = sub_8001AC44(descriptor, kind, bytes, 8);
        w_u32(result + 52, head);
        head = result;
        w_u32(result + 120, pool);
    }
    w_u32(pool, result);
    return result;
}

uint32 sub_80040378(uint32 pool)
{
    uint32 object;
    FUNCTION_MARKER(0x80040378, "SLUS_005.10");
    object = r_u32(pool);
    if (object != 0) {
        uint32 next = r_u32(object + 52);
        w_u32(pool, next);
        w_u32(object + 52, 0);
        sub_8001AC08(object);
    }
    return object;
}

uint32 sub_801000E4(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000000E4, "OILFIELD.DLL");
    if (mode == 1) {
        uint32 source = sub_8001FFD4(0x80065A50, 0x100);
        uint32 active = sub_8003D080(0x7F000000, source, source);
        uint32 descriptor = r_u32(0x800737D8);
        w_u32(0x80065A10, active != 0);
        sub_800402B8(module + 0x1148, descriptor, 0x12, 0xA0, 0x80, 0x80060000);
    }
    if (mode == 1 || mode == 2) {
        sub_80023D00();
        sub_80020890(object, 0xF0);
    } else if (mode == 17) {
        sub_80022120(object);
    } else if (mode == 4) {
        uint32 head = r_u32(module + 0x1148);
        sub_8001AF48(head, (module + 0x1148 + 0x8000) & 0xFFFF0000);
    }
    return 0;
}

uint32 sub_801001CC(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000001CC, "OILFIELD.DLL");
    if (mode == 1) {
        uint32 resource = sub_8001AC44(r_u32(0x800737D8), 0x24, 0x80, 8);
        uint32 random, descriptor, scale;
        w_u32(resource + 92, 0);
        random = sub_80017160();
        descriptor = r_u32(0x800737D8);
        descriptor = r_u32(descriptor + 4);
        scale = r_u32(descriptor);
        w_u16(resource + 70, (sint32)(random * scale) >> 15);
        descriptor = sub_8001B038(object, 0x8000);
        sub_8001B2FC(object, descriptor, resource);
        scale = r_u32(object);
        w_u32(object + 100, 0x800223DC);
        w_u32(object, scale | 4);
    }
    return sub_800223DC(object, mode, value);
}

uint32 sub_801002B0(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000002B0, "OILFIELD.DLL");
    if (mode == 0) {
        uint16 timer = r_u16(object + 128) - 1;
        uint32 child;
        w_u16(object + 128, timer);
        if (timer == 0xFFFF) {
            child = sub_80040378(r_u32(object + 152));
            if (child != 0) {
                uint32 flags = r_u32(child);
                uint32 random, base;
                w_u32(child + 136, 0);
                w_u32(child + 140, 0);
                w_u32(child, flags | 0x410);
                random = sub_80017160();
                base = r_u32(object + 140);
                w_u32(child + 44, 0);
                w_u32(child + 40, 0);
                w_u32(child + 36, 0);
                w_u32(child + 100, 0x80040470);
                w_u32(child + 144, base + ((sint32)(random * base) >> 15));
                sub_8001D4F0(object, child);
            }
            w_u16(object + 128, r_u16(object + 130));
        }
        child = r_u32(object + 56);
        if (child == 0) {
            sub_800205F8(object);
            return 0xFFFFFFFF;
        }
        do {
            uint32 x = r_u32(child + 36);
            uint32 vx = r_u32(child + 136);
            uint32 y = r_u32(child + 40);
            uint32 vy = r_u32(child + 140);
            uint32 vz = r_u32(child + 144);
            uint32 z = r_u32(child + 44);
            w_u32(child + 36, x + vx);
            w_u32(child + 40, y + vy);
            w_u32(child + 44, z + vz);
            w_u32(child + 140, vy - 0x40);
            w_u32(child + 144, vz - 0x20);
            child = r_u32(child + 52);
        } while (child != 0);
    } else if (mode == 3) {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) == 2) {
            sint32 force[3];
            v8_native_43358_guest(object + 16, module + 0x54, force);
            v8_native_176F8(other, force, object + 72);
            sub_8002C3AC(other);
        }
    } else if (mode == 2) {
        w_u16(object + 128, 0xFFFF);
    }
    return 0;
}

uint32 sub_8010047C(uint32 module, uint32 parent)
{
    MATRIX transform = {0};
    MATRIX *local;
    uint32 child, flags;
    FUNCTION_MARKER(0x0000047C, "OILFIELD.DLL");
    child = sub_8001D470(0x9C);
    local = sub_8001B07C(&transform, r_u32(parent + 112));
    CompMatrixLV(psx_addr(parent + 16, sizeof(MATRIX)), local,
        psx_addr(child + 16, sizeof(MATRIX)));
    flags = r_u32(child);
    w_u32(child + 100, module + 0x2B0);
    w_u32(child + 84, 0x40000);
    w_u8(child + 4, 7);
    w_u16(child + 12, 5);
    w_u32(child + 92, module + 0x64);
    w_u32(child + 152, module + 0x1148);
    w_u16(child + 130, 3);
    w_u32(child + 132, 0);
    w_u32(child, flags | 0x184);
    w_u32(child + 136, 0xFFFFFE00);
    w_u32(child + 140, 0xC00);
    sub_800202F4(child);
    return child;
}
