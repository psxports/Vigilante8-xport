#include "xport.h"
#include "batch.h"

uint32 sub_80039458(uint32 object, uint32 mode, uint32 contact)
{
    uint32 position, velocity, z, x, height, effect, flags, voice, table, target;
    FUNCTION_MARKER(0x80039458, "SLUS_005.10");
    if (mode == 0)
    {
        position = r_u32(object + 36);
        velocity = r_u32(object + 136);
        w_u32(object + 36, position + velocity);
        position = r_u32(object + 40);
        velocity = r_u32(object + 140);
        z = r_u32(object + 44);
        w_u32(object + 40, position + velocity);
        velocity = r_u32(object + 144);
        w_u32(object + 44, z + velocity);
        x = r_u32(object + 36);
        velocity = r_u32(object + 140);
        z = r_u32(object + 44);
        w_u32(object + 140, velocity + 90);
        height = sub_80025400(x, z);
        if ((sint32)height >= r_s32(object + 40))
            return 0;
        effect = sub_8003FDCC(object + 36, 0, 100);
        flags = r_u32(effect);
        w_u32(effect + 100, 0x8003935C);
        w_u32(effect, flags | 0x110);
        voice = sub_8004410C();
        table = r_u32(0x800658FC);
        (void)sub_800447E8(voice, table, 56, object + 36);
        (void)sub_80020620(object, 1);
        return 0xFFFFFFFF;
    }
    if (mode == 3)
    {
        target = r_u32(contact);
        if (r_u8(target + 4) == 2)
            (void)sub_8003FEA8(object + 36, 0x08404040);
        return sub_80031454(object, contact, 26, 56);
    }
    return 0;
}

uint32 sub_8003959C(uint32 object, uint32 mode, uint32 value)
{
    uint32 timer, parent, weapon, owner, child, matrix, words[4], group, i;
    uint32 position, velocity, z, target, first, second, difference, desired;
    uint32 phase, phase_count, random, active_count, owner_kind, horizontal_x, horizontal_z;
    sint32 delay, tick, direction, next_direction, pitch, yaw, correction, relative[3];
    sint32 maximum;
    MATRIX *normal_matrix;
    FUNCTION_MARKER(0x8003959C, "SLUS_005.10");
    if (mode == 9)
    {
        if (r_u32(object + 132) == value)
        {
            parent = r_u32(object + 128);
            w_u32(object + 132, parent);
        }
        return 0;
    }
    if (mode != 0)
        return 0;
    delay = r_s16(object + 150);
    timer = r_u16(object + 150);
    if (delay != 0)
    {
        timer -= 1;
        w_u16(object + 150, timer);
        if ((timer & 0xFFFF) != 0)
            return 0;
        parent = sub_8001D5A0(object);
        weapon = sub_8001D5A0(parent);
        owner = sub_8001D5A0(weapon);
        child = sub_8001AC44(r_u32(object + 88), 58, 128, 8);
        matrix = sub_8001D624(object);
        for (group = 0; group < 2; ++group)
        {
            for (i = 0; i < 4; ++i)
                words[i] = r_u32(matrix + group * 16 + i * 4);
            for (i = 0; i < 4; ++i)
                w_u32(object + 16 + group * 16 + i * 4, words[i]);
        }
        for (i = 0; i < 3; ++i)
            words[i] = r_u32(object + 36 + i * 4);
        for (i = 0; i < 3; ++i)
            w_u32(object + 72 + i * 4, words[i]);
        owner_kind = r_u16(owner + 6);
        w_u16(object + 6, owner_kind);
        w_u32(object + 136, r_s32(owner + 128) / 128);
        w_u32(object + 140, r_s32(owner + 132) / 128);
        w_u32(object + 144, r_s32(owner + 136) / 128);
        target = r_u32(owner + 228);
        w_u32(object + 132, target);
        (void)sub_8001D564(object);
        (void)sub_80016DA8(child + 16);
        (void)sub_8001D544(object, child);
        (void)sub_800207C4(object);
        (void)sub_8001FE50(0x80065A18, object);
        if (r_u16(weapon + 12) == 0)
            (void)sub_8002CB7C(weapon);
        return 0;
    }
    position = r_u32(object + 72);
    velocity = r_u32(object + 136);
    w_u32(object + 72, position + velocity);
    position = r_u32(object + 76);
    velocity = r_u32(object + 140);
    z = r_u32(object + 80);
    w_u32(object + 76, position + velocity);
    velocity = r_u32(object + 144);
    w_u32(object + 80, z + velocity);
    for (i = 0; i < 3; ++i)
        words[i] = r_u32(object + 72 + i * 4);
    for (i = 0; i < 3; ++i)
        w_u32(object + 36 + i * 4, words[i]);
    timer = r_u16(object + 148) + 1;
    w_u16(object + 148, timer);
    if ((timer & 3) == 0)
    {
        child = sub_8001AC44(r_u32(0x800737D8), 19, 152, 8);
        w_u8(child + 4, 4);
        w_u32(child, 0x4B4);
        for (i = 0; i < 3; ++i)
            words[i] = r_u32(object + 72 + i * 4);
        for (i = 0; i < 3; ++i)
            w_u32(child + 72 + i * 4, words[i]);
        w_u32(child + 100, 0x80039274);
        tick = r_s16(object + 148);
        w_u16(child + 68, tick * 96);
        direction = r_s16(object + 20);
        w_u32(child + 136, -direction);
        direction = r_s16(object + 26);
        w_u32(child + 140, -direction);
        direction = r_s16(object + 32);
        w_u32(child + 144, -direction);
        (void)sub_8002036C(child, object);
    }
    if (r_s16(object + 148) >= 9)
    {
        velocity = r_u32(object + 140) + 56;
        w_u32(object + 140, (sint32)velocity < 0 ? velocity : 0);
    }
    if (r_s16(object + 148) < 30)
    {
        direction = r_s16(object + 20);
        next_direction = r_s16(object + 26);
        velocity = r_u32(object + 136);
        w_u32(object + 136, velocity + (224 * direction) / 4096);
        direction = r_s16(object + 32);
        velocity = r_u32(object + 140);
        w_u32(object + 140, velocity + (224 * next_direction) / 4096);
        velocity = r_u32(object + 144);
        w_u32(object + 144, velocity + (224 * direction) / 4096);
        return 0;
    }
    target = r_u32(object + 132);
    direction = r_s16(target + 20);
    first = r_u32(target + 72);
    second = r_u32(object + 36);
    relative[0] = first + ((uint32)direction << 5) - second;
    second = r_u32(object + 40);
    first = r_u32(target + 76);
    relative[1] = first - (second + 0x32000);
    direction = r_s16(target + 32);
    first = r_u32(target + 80);
    second = r_u32(object + 44);
    relative[2] = first + ((uint32)direction << 5) - second;
    inverse_rotate_host_vector(object + 16, relative, relative);
    pitch = relative[1] < 0 ? 256 : -256;
    yaw = relative[0] > 0 ? 256 : -256;
    sub_800439B8(object + 16, pitch, yaw, 0);
    phase = r_u8(object + 9);
    phase_count = r_u32(0x80065310);
    if (((phase_count - phase) & 31) == 0)
    {
        normal_matrix = (MATRIX *)psx_addr(object + 16, sizeof(MATRIX));
        (void)MatrixNormal(normal_matrix, normal_matrix);
    }
    direction = r_s16(object + 20);
    desired = (11444 * direction) / 4096;
    velocity = r_u32(object + 136);
    difference = desired - velocity;
    correction = (sint32)difference / 16;
    if (correction < -256)
        correction = -256;
    else if (correction > 256)
        correction = 256;
    next_direction = r_s16(object + 26);
    velocity = r_u32(object + 136);
    w_u32(object + 136, velocity + correction);
    desired = (11444 * next_direction) / 4096;
    velocity = r_u32(object + 140);
    difference = desired - velocity;
    correction = (sint32)difference / 16;
    if (correction < -256)
        correction = -256;
    else if (correction > 256)
        correction = 256;
    direction = r_s16(object + 32);
    velocity = r_u32(object + 140);
    w_u32(object + 140, velocity + correction);
    desired = (11444 * direction) / 4096;
    velocity = r_u32(object + 144);
    difference = desired - velocity;
    correction = (sint32)difference / 16;
    if (correction < -256)
        correction = -256;
    else if (correction > 256)
        correction = 256;
    velocity = r_u32(object + 144);
    tick = r_s16(object + 148);
    w_u32(object + 144, velocity + correction);
    if (tick < 601)
    {
        if (tick < 61)
            return 0;
        horizontal_z = relative[2];
        horizontal_x = relative[0];
        if ((sint32)horizontal_z < 0)
            horizontal_z = 0 - horizontal_z;
        if ((sint32)horizontal_x < 0)
            horizontal_x = 0 - horizontal_x;
        maximum = (sint32)horizontal_z;
        if (maximum < (sint32)horizontal_x)
            maximum = (sint32)horizontal_x;
        if (maximum > 0xFFFF)
            return 0;
    }
    for (i = 0; i < 5; ++i)
    {
        child = sub_8001AC44(r_u32(object + 88), 57, 152, 0);
        w_u8(child + 4, 7);
        w_u32(child, 0x01800080);
        for (group = 0; group < 3; ++group)
            words[group] = r_u32(object + 72 + group * 4);
        for (group = 0; group < 3; ++group)
            w_u32(child + 72 + group * 4, words[group]);
        w_u32(child + 100, 0x80039458);
        timer = r_u16(object + 12);
        w_u16(child + 12, timer);
        random = sub_80017160();
        w_u32(child + 136, ((random * 2441) >> 15) - 1220);
        random = sub_80017160();
        w_u32(child + 140, ((random * 3051) >> 15) + 3051);
        random = sub_80017160();
        w_u32(child + 144, ((random * 2441) >> 15) - 1220);
        parent = r_u32(object + 128);
        w_u32(child + 128, parent);
        (void)sub_8002036C(child, object);
    }
    (void)sub_8003FD24(object + 72, 12);
    (void)sub_800205F8(object);
    active_count = r_u32(0x80065A5C);
    w_u32(0x80065A5C, active_count - 1);
    return 0xFFFFFFFF;
}
