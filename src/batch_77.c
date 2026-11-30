#include "batch.h"

uint32 sub_8003ED38(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x8003ED38, "SLUS_005.10");
    if (mode == 0) {
        uint32 descriptor = r_u32(object + 92);
        sint32 point[3];
        uint32 transformed[3];
        sint32 angular_step;
        uint32 angle;
        sint32 ground;
        if (descriptor != 0 && r_u16(descriptor) == 1) {
            uint32 first = r_u32(descriptor + 4);
            uint32 second = r_u32(descriptor + 16);
            point[0] = (sint32)(first + second) / 2;
            point[1] = r_s32(descriptor + 8);
            point[2] = r_s32(descriptor + 24);
        } else {
            point[0] = 0;
            point[2] = 0;
            point[1] = 0 - r_u32(object + 84);
        }
        sub_800439B8(object + 16, r_s16(object + 64), 0, 0);
        angular_step = r_s16(object + 66);
        angle = r_u16(object + 64);
        w_u16(object + 64, angle + angular_step / 8);
        v8_native_transform_long(object + 16, 0, point, transformed);
        ground = sub_80025400(transformed[0], transformed[2]);
        if ((sint32)transformed[1] < ground) return 0;
    } else if (mode != 3) {
        return 0;
    }
    sub_80020778(object);
    sub_8003FC50(object);
    if (r_u32(object + 48) != 0) return 0;
    sub_800205F8(object);
    return 0xFFFFFFFF;
}

uint32 sub_8003EFC8(uint32 object, uint32 mode, uint32 contact)
{
    uint32 other;
    sint16 normal[3];
    sint32 impulse[3];
    sint32 kind;
    FUNCTION_MARKER(0x8003EFC8, "SLUS_005.10");
    if (mode == 5) {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    if (mode != 3) return 0;
    other = r_u32(contact);
    if (r_u8(other + 4) != 2) return 0;
    sub_80016BD8(normal, object + 36, other + 36);
    impulse[0] = normal[0] * 24;
    impulse[1] = normal[1] * 12;
    impulse[2] = normal[2] * 24;
    v8_native_176F8(other, impulse, object + 36);
    kind = r_s16(other + 6);
    if (kind < 0) sub_80012068(~(uint32)kind, 255, 2, 128);
    return 0;
}
