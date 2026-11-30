#include "batch.h"

uint32 sub_80030C08(uint32 object)
{
    uint32 ground, speed, first, second, third, mass, product, index, weapon, count;
    uint32 result, target_x, target_y, target_z, current_x, current_y, current_z;
    sint32 height_error, absolute_error, divisor, angle, side, tilt, slope, thrust, increment;
    FUNCTION_MARKER(0x80030C08, "SLUS_005.10");
    ground = sub_8001D748(object, psx_addr(object + 36, 12), NULL, NULL);
    height_error = (sint32)(ground - r_u32(object + 40)) / 256;
    speed = sub_80016A20(object + 128);
    angle = r_s16(object + 164);
    side = r_s16(object + 26);
    w_u32(object + 140, (sint32)speed / 128);
    w_u32(object + 148, (uint32)angle << 6);
    first = r_u32(object + 144);
    tilt = r_s16(object + 22);
    w_u32(object + 144, first + (side > 0 ? 512 : -512));
    first = r_u32(object + 152);
    slope = r_s16(object + 20);
    w_u32(object + 152, first + (tilt >= 0 ? -512 : 512));
    thrust = r_s16(object + 166);
    increment = slope * thrust / 16;
    first = r_u32(object + 128);
    second = r_u32(object + 132);
    absolute_error = height_error < 0 ? -height_error : height_error;
    mass = r_u32(object + 216);
    w_u32(object + 128, first + increment);
    product = (uint32)height_error * absolute_error;
    divisor = (sint32)product > 2048 ? (sint32)product : 2048;
    increment = (sint32)(mass * 7168) / divisor;
    slope = r_s16(object + 32);
    w_u32(object + 132, second + 7168 - increment);
    thrust = r_s16(object + 166);
    first = r_u32(object + 136);
    w_u32(object + 136, first + slope * thrust / 16);
    sub_80017324(object);
    product = r_u32(object + 144) * 3968;
    w_u32(object + 144, (sint32)product >> 12);
    second = r_u32(object + 148) * 3968;
    third = r_u32(object + 152) * 3968;
    w_u32(object + 148, (sint32)second >> 12);
    w_u32(object + 152, (sint32)third >> 12);
    first = r_u32(object + 128);
    second = r_u32(object + 132);
    w_u32(object + 128, first - (sint32)first / 64);
    third = r_u32(object + 136);
    w_u32(object + 132, second - (sint32)second / 64);
    w_u32(object + 136, third - (sint32)third / 64);
    for (index = 0; index < 3; ++index)
    {
        weapon = r_u32(object + 272 + index * 4);
        if (weapon != 0)
        {
            tilt = r_s16(weapon + 6);
            count = r_u16(weapon + 6);
            if (tilt != 0)
                w_u16(weapon + 6, count - 1);
        }
    }
    for (index = 0; index < 3; ++index)
    {
        count = r_u16(object + 284 + index * 2);
        if (count != 0)
            w_u16(object + 284 + index * 2, count - 1);
    }
    result = r_u32(object) & 0x800000;
    if (result != 0)
        return result;
    count = r_u16(object + 288);
    if (count == 0)
    {
        first = r_u32(object + 36);
        second = r_u32(object + 40);
        third = r_u32(object + 44);
        w_u32(object + 72, first);
        w_u32(object + 76, second);
        w_u32(object + 80, third);
        return 0;
    }
    target_x = r_u32(object + 36);
    current_x = r_u32(object + 72);
    increment = (sint32)(target_x - current_x) / 32;
    target_y = r_u32(object + 40);
    current_y = r_u32(object + 76);
    w_u32(object + 72, current_x + increment);
    increment = (sint32)(target_y - current_y) / 32;
    target_z = r_u32(object + 44);
    current_z = r_u32(object + 80);
    w_u32(object + 76, current_y + increment);
    result = current_z + (sint32)(target_z - current_z) / 32;
    w_u32(object + 80, result);
    return result;
}

uint32 sub_80040540(uint32 object, uint32 mode, uint32 update_matrix)
{
    uint32 parent, matrix, count, asset, kind, child, rotation, step, random;
    uint32 vertical, velocity, pitch, pitch_step, phase, phase_step, table, radius, product;
    sint32 last_angle, sine, cosine;
    MATRIX *source, *destination;
    FUNCTION_MARKER(0x80040540, "SLUS_005.10");
    if (mode != 0)
    {
        if (mode == 2)
            w_u16(object + 128, 0xFFFF);
        return 0;
    }
    if ((r_u32(object) & 0x20000) != 0)
    {
        parent = sub_8001D5A0(object);
        matrix = sub_8001D624(parent);
        source = psx_addr(matrix, 18);
        destination = psx_addr(object + 16, 18);
        TransposeMatrix(source, destination);
    }
    count = r_u16(object + 128) - 1;
    w_u16(object + 128, count);
    if ((count & 0xFFFF) == 0xFFFF)
    {
        asset = r_u32(object + 152);
        kind = r_u16(object + 150);
        child = sub_8001AC44(asset, kind, 160, 8);
        w_u32(child, r_u32(child) | 0x410);
        rotation = r_u32(object + 144);
        last_angle = r_s16(object + 148);
        w_u32(child + 128, rotation);
        w_u16(child + 132, last_angle);
        step = r_u32(object + 132);
        w_u32(child + 156, step);
        random = sub_80017160();
        velocity = r_u32(object + 136);
        product = random * velocity;
        w_u32(child + 140, velocity + ((sint32)product >> 15));
        sub_80044EFC(child + 72, 0, 12);
        w_u32(child + 100, 0x8004042C);
        if ((r_u32(object) & 0x10000) != 0)
        {
            random = sub_80017160();
            w_u16(child + 134, random);
        }
        sub_8001D4F0(object, child);
        count = r_u16(object + 130);
        w_u16(object + 128, count);
    }
    child = r_u32(object + 56);
    if (child == 0)
    {
        if (r_u32(object + 60) != 0)
            sub_800204DC(sub_8001D564(object));
        else
            sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    do
    {
        vertical = r_u32(child + 76);
        velocity = r_u32(child + 140);
        pitch = r_u16(child + 68);
        pitch_step = r_u16(child + 132);
        phase = r_u16(child + 134);
        phase_step = r_u16(child + 130);
        phase += phase_step;
        w_u16(child + 134, phase);
        table = 0x800607B4 + (phase & 0xFFF) * 4;
        w_u32(child + 76, vertical + velocity);
        w_u16(child + 68, pitch + pitch_step);
        sine = r_s16(table);
        radius = r_u32(child + 152);
        product = radius * sine;
        phase = r_u16(child + 134);
        w_u32(child + 72, (sint32)product / 4096);
        table = 0x800607B4 + (phase & 0xFFF) * 4;
        cosine = r_s16(table + 2);
        radius = r_u32(child + 152);
        product = radius * cosine;
        step = r_u32(child + 156);
        w_u32(child + 80, (sint32)product / 4096);
        w_u32(child + 152, radius + step);
        if (update_matrix != 0)
            sub_8001D708(child);
        child = r_u32(child + 52);
    } while (child != 0);
    return 0;
}
