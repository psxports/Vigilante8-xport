#include "batch.h"

uint32 sub_8002BC18(uint32 object)
{
    MATRIX matrix = {0};
    uint32 index, resource, descriptor, child, post_a3, lifetime, flags, carrier;
    uint32 count, camera, target, result;
    sint32 voice;
    FUNCTION_MARKER(0x8002BC18, "SLUS_005.10");
    index = sub_8003FBC8(object);
    lifetime = 0;
    if (index != 0)
    {
        resource = r_u32(object + 88);
        descriptor = r_u32(resource) + 28 * index + 28;
        v8_native_1D68C_carrier(&matrix, object, descriptor, &post_a3);
        resource = r_u32(object + 88);
        child = r_u16(descriptor + 26);
        v8_native_3F4A0_host(resource, child, &matrix, post_a3);
        lifetime = r_u16(descriptor + 22);
        if (lifetime == 0xAAAA)
            lifetime = 0;
    }
    sub_80020890(object, lifetime);
    voice = r_s8(object + 5);
    flags = r_u32(object);
    w_u32(object + 100, 0x8002B98C);
    w_u16(object + 12, 0);
    w_u16(object + 166, 0);
    w_u16(object + 190, 0);
    w_u32(object, (flags | 0x8000) & 0xFFFFBFFF);
    carrier = sub_800441C8((uint32)voice, 0xFFFFBFFF);
    sub_800441C8(r_u8(object + 211), carrier);
    sub_80042F5C(object + 192);
    if (r_s16(object + 6) > 0)
    {
        count = r_u8(0x80065980);
        camera = r_u32(0x80065AD4);
        w_u16(object + 6, 0);
        target = r_u32(camera + 228);
        result = count + 1;
        w_u8(0x80065980, result);
        if (target == object)
            result = sub_8002EA94(camera, 1);
        camera = r_u32(0x80065AD8);
        if (camera != 0)
        {
            result = r_u32(camera + 228);
            if (result == object)
                result = sub_8002EA94(camera, 1);
        }
        return result;
    }
    target = r_u32(object + 224);
    flags = r_u32(target);
    w_u32(0x80065928, 1);
    w_u32(target, flags | 0x20000);
    w_u32(object + 228, 0);
    return 0x20000;
}

uint32 sub_8003F45C(uint32 object, uint32 mode)
{
    uint32 resource, index;
    FUNCTION_MARKER(0x8003F45C, "SLUS_005.10");
    if (mode == 2)
    {
        resource = r_u32(object + 88);
        index = r_u16(object + 10);
        sub_8003F0B4(resource, index, object + 16);
        sub_80045088(object);
    }
    return 0;
}
