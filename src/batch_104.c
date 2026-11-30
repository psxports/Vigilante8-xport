#include "batch.h"

static sint32 projectile_steering_limit(sint32 value)
{
    if (value < -256)
        return -256;
    if (value > 256)
        return 256;
    return value;
}

uint32 sub_800321C0(uint32 object, uint32 mode, uint32 value)
{
    uint32 target, effect, flags, voice, table, timer, phase, ticks;
    uint32 velocity_x, velocity_y, velocity_z, position_x, position_y, position_z;
    uint32 raw_error, first, second, absolute_x, absolute_z;
    sint32 axis_y, axis_z, desired, step_x, step_y, step_z, ground, clearance;
    sint32 relative[3], half_height, angle, pitch, yaw, trail_rotation;
    sint64 product;
    MATRIX *matrix, *effect_matrix;
    FUNCTION_MARKER(0x800321C0, "SLUS_005.10");
    if (mode == 3)
    {
        if ((r_u32(0x80065908) & 1024) == 0)
            return sub_80031454(object, value, 26, 55);
        effect = sub_8003FDCC(object + 72, 46, 40);
        w_u16(effect + 64, 2048);
        w_u16(effect + 66, 0);
        w_u16(effect + 68, 0);
        sub_8001D708(effect);
        matrix = (MATRIX *)psx_addr(object + 16, sizeof(MATRIX));
        effect_matrix = (MATRIX *)psx_addr(effect + 16, sizeof(MATRIX));
        MulMatrix2(matrix, effect_matrix);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 54, object + 72);
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    if (mode == 4)
    {
        if ((r_u32(object) & 0x10000) != 0)
        {
            target = r_u32(object + 132);
            flags = r_u32(target);
            w_u32(target, flags & 0xFF7FFFFF);
        }
        return 0;
    }
    if (mode == 9)
    {
        target = r_u32(object + 132);
        if (target == value)
        {
            target = r_u32(object + 128);
            w_u32(object + 132, target);
        }
        return 0;
    }
    if (mode != 0)
        return 0;
    desired = r_s16(object + 20) * 15258 / 4096;
    velocity_x = r_u32(object + 136);
    raw_error = (uint32)desired - velocity_x;
    step_x = projectile_steering_limit((sint32)raw_error / 16);
    axis_y = r_s16(object + 26);
    velocity_x = r_u32(object + 136);
    desired = axis_y * 15258 / 4096;
    w_u32(object + 136, velocity_x + step_x);
    velocity_y = r_u32(object + 140);
    raw_error = (uint32)desired - velocity_y;
    step_y = (sint32)raw_error / 8;
    axis_z = r_s16(object + 32);
    w_u32(object + 140, velocity_y + step_y);
    desired = axis_z * 15258 / 4096;
    velocity_z = r_u32(object + 144);
    raw_error = (uint32)desired - velocity_z;
    step_z = projectile_steering_limit((sint32)raw_error / 16);
    velocity_z = r_u32(object + 144);
    position_x = r_u32(object + 72);
    velocity_x = r_u32(object + 136);
    w_u32(object + 144, velocity_z + step_z);
    w_u32(object + 72, position_x + velocity_x);
    position_y = r_u32(object + 76);
    velocity_y = r_u32(object + 140);
    position_z = r_u32(object + 80);
    w_u32(object + 76, position_y + velocity_y);
    velocity_z = r_u32(object + 144);
    w_u32(object + 80, position_z + velocity_z);
    position_x = r_u32(object + 72);
    position_z = r_u32(object + 80);
    ground = sub_80025400(position_x, position_z);
    position_y = r_u32(object + 76);
    if (ground < (sint32)position_y)
    {
        if ((r_u32(0x80065908) & 1024) != 0)
        {
            effect = sub_8003FDCC(object + 72, 46, 40);
            sub_8001D840(effect, effect + 72, effect + 16);
            voice = sub_8004410C();
            table = r_u32(0x800658FC);
            sub_8004483C(voice, table, 54, object + 72);
        }
        else
        {
            voice = sub_8004410C();
            table = r_u32(0x800658FC);
            sub_8004483C(voice, table, 55, object + 72);
            sub_8003FD24(object + 72, 12);
        }
        sub_80020620(object, 1);
        return 0xFFFFFFFF;
    }
    position_x = r_u32(object + 72);
    position_y = r_u32(object + 76);
    position_z = r_u32(object + 80);
    w_u32(object + 36, position_x);
    w_u32(object + 40, position_y);
    w_u32(object + 44, position_z);
    target = r_u32(object + 132);
    position_x = r_u32(object + 72);
    first = r_u32(target + 72);
    relative[0] = first - position_x;
    target = r_u32(object + 132);
    position_y = r_u32(object + 76);
    first = r_u32(target + 76);
    second = r_u32(target + 92);
    half_height = (sint32)r_u32(second + 8) / 2;
    relative[1] = first - position_y + half_height;
    target = r_u32(object + 132);
    position_z = r_u32(object + 80);
    first = r_u32(target + 80);
    relative[2] = first - position_z;
    velocity_x = r_u32(object + 136);
    position_x = r_u32(object + 72);
    velocity_z = r_u32(object + 144);
    position_z = r_u32(object + 80);
    ground = sub_80025400(position_x + (velocity_x << 4), position_z + (velocity_z << 4));
    position_y = r_u32(object + 76);
    clearance = (uint32)ground - (position_y + 20480);
    if (clearance < relative[1])
    {
        absolute_z = relative[2];
        if (relative[2] < 0)
            absolute_z = 0 - absolute_z;
        absolute_x = relative[0];
        if (relative[0] < 0)
            absolute_x = 0 - absolute_x;
        product = (sint64)clearance * relative[2];
        if ((sint32)absolute_x >= (sint32)absolute_z)
            product = (sint64)clearance * relative[0];
        relative[1] = (uint32)__divdi3PSX((uint64)product, (uint64)(sint64)relative[2]);
    }
    inverse_rotate_host_vector(object + 16, relative, relative);
    angle = ratan2(0 - (uint32)relative[1], relative[2]);
    pitch = projectile_steering_limit(angle);
    yaw = relative[0] > 0 ? 256 : -256;
    sub_800439B8(object + 16, pitch, yaw, 0);
    phase = r_u8(object + 9);
    ticks = r_u32(0x80065310);
    if (((ticks - phase) & 31) == 0)
    {
        matrix = (MATRIX *)psx_addr(object + 16, sizeof(MATRIX));
        MatrixNormal(matrix, matrix);
    }
    if ((r_u16(object + 148) & 3) == 0)
    {
        effect = sub_8003FD24(object + 72, 9);
        flags = r_u32(effect);
        w_u32(effect, flags | 1024);
        trail_rotation = r_s16(object + 148) * 96;
        w_u16(effect + 68, trail_rotation);
        sub_8001D708(effect);
    }
    timer = r_u16(object + 148) - 1;
    w_u16(object + 148, timer);
    if ((timer & 65535) != 0)
        return 0;
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    sub_8004483C(voice, table, 55, object + 72);
    sub_8003FD24(object + 72, 26);
    sub_800205F8(object);
    return 0xFFFFFFFF;
}

uint32 sub_8003277C(uint32 object, uint32 mode, uint32 contact)
{
    uint32 target, effect, flags, velocity_x, velocity_z, position_x, position_y, position_z;
    uint32 raw_error, phase, ticks, timer, voice, table;
    sint32 desired, axis_z, step, ground, trail_rotation;
    MATRIX *matrix;
    FUNCTION_MARKER(0x8003277C, "SLUS_005.10");
    if (mode == 3)
    {
        target = r_u32(contact);
        if (r_u8(target + 4) == 7)
            return 0;
        return sub_80031454(object, contact, 26, 55);
    }
    if (mode == 4)
    {
        target = r_u32(object + 132);
        flags = r_u32(target);
        w_u32(target, flags & 0xFF7FFFFF);
        return 0;
    }
    if (mode != 0)
        return 0;
    desired = r_s16(object + 20) * 15258 / 4096;
    velocity_x = r_u32(object + 136);
    raw_error = (uint32)desired - velocity_x;
    step = projectile_steering_limit((sint32)raw_error / 16);
    axis_z = r_s16(object + 32);
    velocity_x += step;
    w_u32(object + 136, velocity_x);
    position_x = r_u32(object + 72);
    w_u32(object + 72, position_x + velocity_x);
    desired = axis_z * 15258 / 4096;
    velocity_z = r_u32(object + 144);
    raw_error = (uint32)desired - velocity_z;
    step = projectile_steering_limit((sint32)raw_error / 16);
    position_x = r_u32(object + 72);
    position_z = r_u32(object + 80);
    velocity_z += step;
    w_u32(object + 144, velocity_z);
    position_z += velocity_z;
    w_u32(object + 80, position_z);
    ground = sub_80025400(position_x, position_z);
    position_y = r_u32(object + 76);
    if (ground < (sint32)position_y)
    {
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        sub_8004483C(voice, table, 55, object + 72);
        sub_8003FD24(object + 72, 12);
        sub_80020620(object, 1);
        return 0xFFFFFFFF;
    }
    position_x = r_u32(object + 72);
    position_y = r_u32(object + 76);
    position_z = r_u32(object + 80);
    w_u32(object + 36, position_x);
    w_u32(object + 40, position_y);
    w_u32(object + 44, position_z);
    sub_800439B8(object + 16, 0, 256, 0);
    phase = r_u8(object + 9);
    ticks = r_u32(0x80065310);
    if (((ticks - phase) & 31) == 0)
    {
        matrix = (MATRIX *)psx_addr(object + 16, sizeof(MATRIX));
        MatrixNormal(matrix, matrix);
    }
    if ((r_u16(object + 148) & 3) == 0)
    {
        effect = sub_8003FD24(object + 72, 18);
        flags = r_u32(effect);
        w_u32(effect, flags | 1024);
        trail_rotation = r_s16(object + 148) * 96;
        w_u16(effect + 68, trail_rotation);
        sub_8001D708(effect);
    }
    target = r_u32(object + 132);
    position_x = r_u32(object + 72);
    position_y = r_u32(object + 76);
    position_z = r_u32(object + 80);
    w_u32(target + 72, position_x);
    w_u32(target + 76, position_y);
    w_u32(target + 80, position_z);
    timer = r_u16(object + 148) - 1;
    w_u16(object + 148, timer);
    if ((timer & 65535) != 0)
        return 0;
    voice = sub_8004410C();
    table = r_u32(0x800658FC);
    sub_8004483C(voice, table, 55, object + 72);
    sub_8003FD24(object + 72, 26);
    sub_800205F8(object);
    return 0xFFFFFFFF;
}
