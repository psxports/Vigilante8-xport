#include "batch.h"

static void advance_debris_position(uint32 object)
{
    uint32 x, y, z, velocity_x, velocity_y, velocity_z;
    x = r_u32(object + 36);
    velocity_x = r_u32(object + 136);
    w_u32(object + 36, x + velocity_x);
    y = r_u32(object + 40);
    velocity_y = r_u32(object + 140);
    z = r_u32(object + 44);
    w_u32(object + 40, y + velocity_y);
    velocity_z = r_u32(object + 144);
    w_u32(object + 44, z + velocity_z);
}

static sint32 debris_contact_projection(uint32 object, uint32 contact, uint32 *first_velocity, sint32 *first_normal)
{
    sint32 normal_x, normal_y, normal_z;
    uint32 velocity_x, velocity_y, velocity_z, product;
    normal_x = r_s16(contact + 32);
    velocity_x = r_u32(object + 136);
    normal_y = r_s16(contact + 34);
    velocity_y = r_u32(object + 140);
    normal_z = r_s16(contact + 36);
    velocity_z = r_u32(object + 144);
    product = velocity_x * normal_x + velocity_y * normal_y + velocity_z * normal_z;
    *first_velocity = velocity_x;
    if (first_normal != NULL)
        *first_normal = normal_x;
    return (sint32)product / 2048;
}

static uint32 bounce_debris_from_ground(uint32 object, uint32 height)
{
    uint32 velocity, count, negative_velocity;
    sint32 rebound;
    velocity = r_u32(object + 140);
    count = r_u8(object + 135);
    w_u32(object + 40, height);
    negative_velocity = 0 - velocity;
    rebound = (sint32)negative_velocity / 2;
    count -= 1;
    w_u8(object + 135, count);
    w_u32(object + 140, rebound);
    if ((count & 0xFF) != 0)
        return 0;
    sub_800205F8(object);
    return 0xFFFFFFFF;
}

static void reset_debris_bounce_count(uint32 object)
{
    sint32 extent = r_s32(object + 84);
    w_u8(object + 135, extent < 0x2800 ? 3 : extent < 0x7800 ? 2 : 1);
}

void sub_8003E76C(uint32 object, uint32 incoming_s1)
{
    uint32 model, flags;
    FUNCTION_MARKER(0x8003E76C, "SLUS_005.10");
    model = sub_8001BDA0(r_u32(0x800737D4), 14, incoming_s1);
    flags = r_u16(model);
    w_u16(model, flags | 8);
    sub_8003E598(object, model);
}

uint32 sub_8003E7B4(uint32 object, uint32 mode, uint32 value)
{
    uint32 parent, callback;
    FUNCTION_MARKER(0x8003E7B4, "SLUS_005.10");
    parent = sub_8001D5A0(object);
    callback = r_u32(parent + 100);
    return callback != 0 ? v8_native_object_callback3(callback, parent, mode, value) : 0;
}

uint32 sub_8003E868(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x8003E868, "SLUS_005.10");
    if (mode != 5)
        return 0;
    sub_800207F8(r_u32(object + 60));
    return 0xFFFFFFFF;
}

uint32 sub_8003E8A0(uint32 object, uint32 mode, uint32 contact)
{
    uint32 x, z, velocity, height, velocity_x, product;
    sint32 projection, normal_x, normal_y, normal_z, correction;
    FUNCTION_MARKER(0x8003E8A0, "SLUS_005.10");
    if (mode == 0)
    {
        advance_debris_position(object);
        x = r_u32(object + 36);
        velocity = r_u32(object + 140);
        z = r_u32(object + 44);
        w_u32(object + 140, velocity + 90);
        height = sub_80025400(x, z);
        if ((sint32)height < r_s32(object + 40))
            return bounce_debris_from_ground(object, height);
        return 0;
    }
    if (mode == 1)
    {
        reset_debris_bounce_count(object);
        return 0;
    }
    if (mode != 3)
        return 0;
    sub_8001F5A0(object, contact);
    projection = debris_contact_projection(object, contact, &velocity_x, &normal_x);
    if (projection < 0)
    {
        product = (uint32)projection * normal_x;
        correction = (sint32)product / 4096;
        w_u32(object + 136, velocity_x - correction);
        normal_y = r_s16(contact + 34);
        product = (uint32)projection * normal_y;
        correction = (sint32)product / 4096;
        velocity = r_u32(object + 140);
        w_u32(object + 140, velocity - correction);
        normal_z = r_s16(contact + 36);
        product = (uint32)projection * normal_z;
        correction = (sint32)product / 4096;
        velocity = r_u32(object + 144);
        w_u32(object + 144, velocity - correction);
    }
    reset_debris_bounce_count(object);
    return 0;
}

uint32 sub_8003EAB0(uint32 object, uint32 mode, uint32 contact)
{
    sint32 impulse[3], angle_x, angle_y, angle_z, projection, kind, normal, correction;
    uint32 velocity, velocity_x, height, other, product;
    FUNCTION_MARKER(0x8003EAB0, "SLUS_005.10");
    if (mode == 0)
    {
        advance_debris_position(object);
        angle_x = r_s16(object + 128);
        angle_y = r_s16(object + 130);
        angle_z = r_s16(object + 132);
        sub_800439B8(object + 16, angle_x, angle_y, angle_z);
        velocity = r_u32(object + 140) + 90;
        w_u32(object + 140, velocity);
        if ((sint32)velocity <= 0)
            return 0;
        height = sub_8001D748(object, psx_addr(object + 36, 12), NULL, NULL);
        if ((sint32)height < r_s32(object + 40))
            return bounce_debris_from_ground(object, height);
        return 0;
    }
    if (mode != 3)
        return 0;
    other = r_u32(contact);
    if (r_u8(other + 4) != 2)
        return 0;
    sub_8001F5A0(object, contact);
    projection = debris_contact_projection(object, contact, &velocity_x, NULL);
    if (projection >= 0)
        return 0;
    impulse[0] = velocity_x << 7;
    impulse[1] = r_u32(object + 140) << 7;
    impulse[2] = r_u32(object + 144) << 7;
    v8_native_176F8(other, impulse, object + 36);
    kind = r_s16(other + 6);
    if (kind < 0)
        sub_80012068(~(uint32)kind, 255, 2, 128);
    normal = r_s16(contact + 32);
    product = (uint32)projection * normal;
    correction = (sint32)product / 4096;
    velocity = r_u32(object + 136);
    w_u32(object + 136, velocity - correction);
    normal = r_s16(contact + 34);
    product = (uint32)projection * normal;
    correction = (sint32)product / 4096;
    velocity = r_u32(object + 140);
    w_u32(object + 140, velocity - correction);
    normal = r_s16(contact + 36);
    product = (uint32)projection * normal;
    correction = (sint32)product / 4096;
    velocity = r_u32(object + 144);
    w_u32(object + 144, velocity - correction);
    return 0;
}
