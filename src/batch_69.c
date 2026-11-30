#include "batch.h"

uint32 sub_8003F89C(uint32 object, uint32 resource, uint32 index, uint32 effects)
{
    uint32 base, descriptor, flags, model, extra, x, y, z, animation, stamped;
    uint32 effect, stamp;
    sint32 animation_index;
    FUNCTION_MARKER(0x8003F89C, "SLUS_005.10");
    base = r_u32(resource);
    flags = r_u32(object);
    descriptor = base + 28 * (index & 0xFFFF) + 28;
    stamped = 0;
    if ((flags & 4) != 0)
        sub_800207F8(object);
    /* null model release returns a carrier that this caller never consumes */
    sub_8001BDDC(r_u32(object + 48), 0);
    sub_800204DC(r_u32(object + 56));
    extra = r_u32(object + 104);
    if (extra != 0)
    {
        sub_8001BDDC(extra, 0);
        w_u32(object + 104, 0);
        w_u32(object + 108, 0);
    }
    sub_80043408(object + 16, descriptor + 4, object + 72);
    x = r_u32(object + 72);
    y = r_u32(object + 76);
    z = r_u32(object + 80);
    w_u32(object + 36, x);
    w_u32(object + 40, y);
    w_u32(object + 44, z);
    model = r_u16(descriptor);
    if (model <= 0xFFFD)
        model = sub_8001B49C(resource, model & 0xFF, object);
    else
        model = 0;
    w_u32(object + 48, model);
    w_u32(object + 96, 0);
    w_u16(object + 10, index);
    w_u32(object + 56, effects);
    if (effects != 0)
        w_u32(effects + 60, object);
    animation_index = r_s16(descriptor + 2);
    animation = 0;
    if (animation_index >= 0)
    {
        base = r_u32(resource);
        base = r_u32(base + 12);
        animation = r_u32(base + 4 * (uint32)animation_index);
    }
    w_u32(object + 92, animation);
    if (sub_8001EC48(object) == 0)
        w_u32(object, r_u32(object) | 0x20);
    effect = effects;
    if (effect != 0)
    {
        stamp = r_u16(0x800659D0);
        do
        {
            if (r_u32(effect + 96) != 0)
            {
                w_u16(effect + 70, stamp);
                stamped = 1;
            }
            effect = r_u32(effect + 52);
        } while (effect != 0);
    }
    if (stamped != 0)
        sub_800207C4(object);
    w_u32(object, r_u32(object) & 0xFFFF7FFF);
    return sub_8001DC1C(object);
}

uint32 sub_8003FA78(uint32 object, uint32 mode)
{
    uint32 owner, resource, index, effects;
    FUNCTION_MARKER(0x8003FA78, "SLUS_005.10");
    if (mode == 2)
    {
        owner = r_u32(object + 116);
        resource = r_u32(object + 88);
        index = r_u16(object + 10);
        effects = r_u32(object + 56);
        sub_8003F89C(owner, resource, index, effects);
        sub_80045088(object);
    }
    return 0;
}

uint32 sub_8003FAC4(uint32 object, uint32 resource, uint32 index)
{
    MATRIX matrix = {0};
    uint32 descriptor, effects, lifetime, timer;
    FUNCTION_MARKER(0x8003FAC4, "SLUS_005.10");
    descriptor = r_u32(resource) + 28 * (index & 0xFFFF) + 28;
    v8_native_1D68C(&matrix, object, descriptor);
    effects = v8_native_3F4A0_host(resource, r_u16(descriptor + 26), &matrix, 1);
    lifetime = r_u16(descriptor + 22);
    if (lifetime == 0xAAAA || lifetime == 0)
        return sub_8003F89C(object, resource, index & 0xFFFF, effects);
    timer = sub_8001D470(128);
    w_u32(timer + 88, resource);
    w_u16(timer + 10, index);
    w_u32(timer + 100, 0x8003FA78);
    w_u32(timer + 116, object);
    w_u32(timer + 56, effects);
    w_u32(object, r_u32(object) | 0x8000);
    lifetime = r_u16(descriptor + 22);
    return sub_80020890(timer, lifetime);
}
