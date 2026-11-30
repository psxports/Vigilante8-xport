#include "batch.h"
#include <stdlib.h>

uint32 sub_8001AC08(uint32 object)
{
    uint32 descriptor;
    uint32 kind;
    uint32 result;
    uint32 tick;
    FUNCTION_MARKER(0x8001AC08, "SLUS_005.10");
    descriptor = r_u32(object + 88);
    kind = r_u16(object + 10);
    result = sub_8001AB98(descriptor, kind);
    tick = r_u16(0x800659D0);
    w_u32(object + 96, result);
    w_u16(object + 70, tick);
    return result;
}

uint32 sub_8001FD08(uint32 x, uint32 z)
{
    uint32 node;
    uint32 next;
    FUNCTION_MARKER(0x8001FD08, "SLUS_005.10");
    node = r_u32(0x80065AA0);
    next = r_u32(node);
    x >>= 16;
    z >>= 16;
    while (next != 0) {
        uint32 left = r_s16(node + 12);
        if (x >= left) {
            uint32 top = r_s16(node + 14);
            if (z >= top) {
                uint32 width = r_s16(node + 16);
                if (x <= left + width) {
                    uint32 height = r_s16(node + 18);
                    if (z <= top + height)
                        return node;
                }
            }
        }
        node = next;
        next = r_u32(node);
    }
    return 0;
}

uint32 sub_80020844(uint32 object)
{
    uint32 flags;
    FUNCTION_MARKER(0x80020844, "SLUS_005.10");
    flags = r_u32(object);
    if ((flags & 1) == 0)
        return 0;
    w_u32(object, flags & ~1);
    return sub_8001FE8C(0x80065AC0, object);
}

uint32 sub_80100228(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x00000228, "AIRGRAVE.DLL");
    if (mode == 0) {
        uint32 child = r_u32(object + 56);
        uint32 part = r_u32(child + 56);
        uint32 position = r_u32(part + 40);
        uint32 velocity = r_u32(part + 72);
        sint32 state = r_s8(part + 8);
        position += velocity;
        w_u32(part + 40, position);
        if (state == 0) {
            sint32 current = r_s32(part + 40);
            sint32 limit = r_s32(part + 80);
            w_u32(part + 72, velocity + 270);
            if (limit < current) {
                sint32 child_state;
                uint32 full;
                sint32 root_state;
                uint32 health;
                sint32 numerator;
                sint32 denominator;
                sint32 quotient;
                uint32 matrix;
                uint32 voice;
                uint32 descriptor;
                uint32 sound;
                w_u32(part + 40, limit);
                child_state = r_s8(child + 8);
                full = r_u16(object + 14);
                root_state = r_s8(object + 8);
                health = r_u16(object + 12);
                health += full * (uint32)(child_state - 1);
                numerator = (sint32)(0 - health * 6103);
                denominator = (sint32)(full * (uint32)(root_state - 1));
                if (denominator == 0)
                    quotient = numerator < 0 ? 1 : -1;
                else if (numerator == (sint32)0x80000000 && denominator == -1)
                    quotient = numerator;
                else
                    quotient = numerator / denominator;
                w_u8(part + 8, 1);
                w_u32(part + 72, quotient);
                matrix = sub_8001D624(part);
                voice = sub_8004410C();
                descriptor = r_u32(object + 88);
                sound = r_u32(descriptor + 8);
                sub_8004483C(voice, sound, 0, matrix + 20);
                sub_8003FD24(matrix + 20, 23);
            }
        } else {
            sint32 limit = r_s32(part + 76);
            if ((sint32)position < limit) {
                w_u32(part + 40, limit);
                w_u32(part + 72, 0);
                w_u8(part + 8, 0);
            }
        }
        if (r_u16(object + 12) != 0 && (r_u32(object) & 0x4000) != 0) {
            uint32 target = r_u32(0x80065AD4);
            uint32 x = r_u32(object + 72);
            uint32 z = r_u32(object + 80);
            uint32 target_x = r_u32(target + 72);
            uint32 target_z = r_u32(target + 80);
            uint32 angle = ratan2((sint32)(target_x - x), (sint32)(target_z - z));
            uint32 root_yaw = r_u16(object + 66);
            uint32 child_yaw = r_u16(child + 66);
            sint32 turn = (sint32)((angle - root_yaw - (child_yaw - 2048)) << 20) >> 24;
            w_u16(child + 66, child_yaw + turn);
            sub_8001D708(child);
        }
    } else if (mode == 1) {
        uint32 child = r_u32(object + 56);
        uint32 part = r_u32(child + 56);
        uint32 matrix = sub_8001D624(part);
        uint32 x = r_u32(matrix + 20);
        uint32 z = r_u32(matrix + 28);
        uint32 ground = sub_80025400(x, z);
        uint32 matrix_y = r_u32(matrix + 24);
        uint32 bottom = r_u32(part + 76);
        uint32 count;
        uint32 flags;
        w_u32(part + 80, ground - matrix_y + bottom);
        count = sub_8003FC94(child);
        w_u8(child + 8, count);
        flags = r_u32(object);
        w_u8(object + 8, count + 1);
        w_u32(object, (flags & ~4) | 0x80);
    } else if (mode == 3 || mode == 8) {
        uint32 damage = value;
        if (mode == 3) {
            uint32 other = r_u32(value);
            uint32 kind = r_u8(other + 4);
            if (kind == 2) {
                uint32 child = r_u32(object + 56);
                uint32 hit = r_u32(value + 12);
                uint32 part = r_u32(child + 56);
                if (hit == part) {
                    uint32 matrix = sub_8001D624(hit);
                    sub_800176F8(other, module + 0x44, matrix + 20);
                    sub_8002C958(other, -12, module + 0x50, 1);
                }
                return 0;
            }
            if (kind != 7)
                return 0;
            damage = r_u16(other + 12);
        }
        {
            uint32 health = r_u16(object + 12);
            if ((sint32)health >= (sint32)damage) {
                w_u16(object + 12, health - damage);
            } else {
                uint32 child = r_u32(object + 56);
                sint32 state = r_s8(child + 8);
                uint32 part = r_u32(child + 56);
                if (state != 0) {
                    sint32 part_state = r_s8(part + 8);
                    uint32 position = r_u32(part + 40);
                    uint32 velocity = r_u32(part + 72);
                    uint32 limit = r_u32(part + 80);
                    sub_8003FC50(child);
                    part = r_u32(child + 56);
                    if (part != 0) {
                        uint32 count = r_u8(child + 8) - 1;
                        w_u8(child + 8, count);
                        if ((count & 255) != 0) {
                            w_u8(part + 8, part_state);
                            w_u32(part + 40, position);
                            w_u32(part + 72, velocity);
                            w_u32(part + 80, limit);
                            w_u16(object + 12, r_u16(object + 14));
                            return 0;
                        }
                    }
                    sub_80020778(object);
                    w_u16(object + 12, 0);
                }
            }
        }
    }
    return 0;
}

uint32 sub_8010068C(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x0000068C, "AIRGRAVE.DLL");
    if (mode == 0) {
        if (r_s8(object + 8) != 0) {
            uint32 target = r_u32(object + 164);
            uint32 x = r_u32(object + 72);
            uint32 z = r_u32(object + 80);
            uint32 target_x = r_u32(target + 72);
            uint32 target_z = r_u32(target + 80);
            sint32 dx = (sint32)(target_x - x);
            sint32 dz = (sint32)(target_z - z);
            uint32 angle = ratan2(dx, dz);
            uint32 yaw = r_u16(object + 66);
            sint32 delta = (sint32)((angle - yaw) << 20) >> 16;
            sint32 desired = delta < -512 ? -512 : delta > 512 ? 512 : delta;
            sint32 old_roll = r_s16(object + 68);
            sint32 turn = (desired - old_roll) >> 4;
            uint32 roll;
            sint32 abs_dx;
            sint32 abs_dz;
            if (turn < -16)
                turn = -16;
            else if (turn > 16)
                turn = 16;
            roll = r_u16(object + 68);
            yaw = r_u16(object + 66);
            roll += turn;
            w_u16(object + 68, roll);
            w_u16(object + 66, yaw + ((sint32)(roll << 16) >> 22));
            abs_dx = dx < 0 ? (sint32)(0 - (uint32)dx) : dx;
            abs_dz = dz < 0 ? (sint32)(0 - (uint32)dz) : dz;
            if (abs_dx <= 0x1F3FFF && abs_dz <= 0x1F3FFF) {
                if ((r_u32(0x80065310) & 31) == 0) {
                    uint32 child = sub_8001AC44(r_u32(object + 88), 219, 152, 0);
                    uint32 flags = r_u32(child);
                    uint32 kind;
                    uint32 y;
                    uint32 child_x;
                    uint32 child_z;
                    w_u8(child + 4, 7);
                    w_u32(child, flags | 0x80);
                    kind = r_u16(object + 6);
                    w_u32(child + 100, module + 0x59C);
                    w_u16(child + 12, 100);
                    w_u16(child + 6, kind);
                    child_x = r_u32(object + 72);
                    y = r_u32(object + 76);
                    child_z = r_u32(object + 80);
                    w_u32(child + 72, child_x);
                    w_u32(child + 76, y);
                    w_u32(child + 80, child_z);
                    w_u16(child + 66, r_u16(object + 66));
                    w_u32(child + 136, r_s16(object + 20) * 7629 / 4096);
                    w_u32(child + 144, r_s16(object + 32) * 7629 / 4096);
                    w_u32(child + 140, 0);
                    sub_8002036C(child, object);
                }
                {
                    uint32 target_y = r_u32(target + 76);
                    uint32 y = r_u32(object + 76);
                    if ((sint32)y < (sint32)(target_y - 143360))
                        w_u32(object + 76, y + 1525);
                }
            } else {
                uint32 target_y = r_u32(target + 76);
                uint32 y = r_u32(object + 76);
                if ((sint32)(target_y - 409600) < (sint32)y)
                    w_u32(object + 76, y - 3051);
            }
            if (r_u16(target + 12) == 0 || (delta < 0 ? -delta : delta) > 16384) {
                w_u8(object + 8, 0);
                sub_80020890(object, 600);
            }
        } else {
            sint32 old_roll = r_s16(object + 68);
            sint32 turn = -old_roll >> 4;
            uint32 roll;
            uint32 yaw;
            uint32 y;
            if (turn < -16)
                turn = -16;
            else if (turn > 16)
                turn = 16;
            roll = r_u16(object + 68);
            yaw = r_u16(object + 66);
            y = r_u32(object + 76);
            roll += turn;
            w_u16(object + 68, roll);
            w_u16(object + 66, yaw + ((sint32)(roll << 16) >> 22));
            w_u32(object + 76, y - 3051);
        }
        {
            sint32 x_speed = r_s16(object + 20) * 7629 / 4096;
            sint32 z_speed = r_s16(object + 32) * 7629 / 4096;
            uint32 x = r_u32(object + 72);
            w_u32(object + 72, x + x_speed);
            w_u32(object + 80, r_u32(object + 80) + z_speed);
        }
        sub_8001D708(object);
        if (value != 0) {
            uint32 child = r_u32(object + 56);
            uint32 step = value << 8;
            while (child != 0) {
                if (r_s16(child + 6) == 0) {
                    w_u16(child + 68, r_u16(child + 68) + step);
                    sub_8001D708(child);
                }
                child = r_u32(child + 52);
            }
            {
                uint32 volume = sub_800449BC(object + 72);
                sub_80044574(r_s8(object + 5), volume << 1, volume);
            }
        }
    } else if (mode == 2) {
        uint32 target;
        uint32 node;
        uint32 x;
        uint32 z;
        if ((r_u32(object) & 0x80) != 0) {
            uint32 result = sub_80020778(object);
            uint32 flags;
            uint32 yaw;
            sub_800441C8(r_s8(object + 5), result);
            x = r_u32(object + 72);
            z = r_u32(object + 80);
            flags = r_u32(object);
            yaw = r_u16(object + 66);
            w_u8(object + 5, 0);
            w_u32(object, flags | 0x22);
            w_u16(object + 66, yaw ^ 0x800);
            w_u32(object + 76, sub_80025400(x, z) - 409600);
        }
        target = r_u32(0x80065AD4);
        x = r_u32(target + 36);
        z = r_u32(target + 44);
        node = sub_8001FD08(x, z);
        if (node == 0 || r_s16(node + 10) != 0) {
            target = r_u32(0x80065AD8);
            if (target == 0) {
                w_u8(object + 8, 0);
                sub_80020890(object, 60);
                return 0;
            }
            x = r_u32(target + 36);
            z = r_u32(target + 44);
            node = sub_8001FD08(x, z);
            if (node == 0 || r_s16(node + 10) != 0) {
                w_u8(object + 8, 0);
                sub_80020890(object, 60);
                return 0;
            }
        }
        {
            uint32 count = r_u8(object + 8) + 1;
            w_u8(object + 8, count);
            if ((count & 255) == 1) {
                sub_80020890(object, 120);
            } else {
                uint32 flags = r_u32(object);
                uint32 voice;
                uint32 descriptor;
                uint32 table;
                w_u32(object + 164, target);
                w_u32(object, flags & ~0x22);
                voice = sub_8004410C();
                descriptor = r_u32(object + 88);
                w_u8(object + 5, voice);
                table = r_u32(descriptor + 8);
                sub_800443C8((sint8)voice, table, 1, 0, voice << 24);
                sub_80020744(object);
            }
        }
    }
    return 0;
}

uint32 sub_80100C18(uint32 object, uint32 mode)
{
    FUNCTION_MARKER(0x00000C18, "AIRGRAVE.DLL");
    if (mode == 0)
        w_u32(object + 40, r_u32(object + 40) - 1525);
    else if (mode == 5) {
        sub_800205F8(object);
        return 0xFFFFFFFF;
    }
    return 0;
}

uint32 sub_801014D0(uint32 module, uint32 object, uint32 mode, uint32 value)
{
    uint32 target;
    uint32 result;
    FUNCTION_MARKER(0x000014D0, "AIRGRAVE.DLL");
    if (mode >= 9)
        return 0;
    target = r_u32(module + 0xC8 + 4 * mode);
    switch (target - module) {
    case 0x1518:
        {
            uint32 child = r_u32(object + 56);
            w_u16(child + 66, r_u16(child + 66) + 34);
            if (value != 0)
                sub_8001D708(r_u32(object + 56));
        }
        return 0;
    case 0x176C:
        {
            uint32 child = r_u32(object + 56);
            uint32 sibling = r_u32(child + 52);
            w_u8(sibling + 4, 3);
            sub_80020890(object, 1800);
            sub_8001AC08(object);
            sub_8001F9CC(object, r_s16(0x800659D0));
        }
        return 0;
    case 0x16BC:
        if ((r_u32(object) & 0x80) != 0) {
            uint32 child = r_u32(object + 56);
            uint32 sibling = r_u32(child + 52);
            w_u32(sibling, r_u32(sibling) | 0x20);
            w_u8(object + 8, 0);
            sub_80020778(object);
            sub_8001AC08(object);
            sub_8001F9CC(object, r_s16(0x800659D0));
        } else {
            uint32 child = r_u32(object + 56);
            uint32 sibling = r_u32(child + 52);
            w_u32(sibling, r_u32(sibling) & ~0x20);
            sub_80020744(object);
        }
        {
            uint32 child = r_u32(object + 56);
            uint32 flags = r_u32(child + 48);
            w_u16(flags, r_u16(flags) ^ 5);
            sub_80020890(object, 1800);
        }
        return 0;
    case 0x1548:
        {
            uint32 hit = r_u32(value + 12);
            if (r_u8(hit + 4) == 3) {
                uint32 other = r_u32(value);
                if (r_u8(other + 4) == 2 && (r_u32(object) & 0x80) != 0) {
                    uint32 clock;
                    uint32 phase;
                    uint32 tick;
                    uint32 voice;
                    uint32 descriptor;
                    uint32 table;
                    uint32 aircraft;
                    w_u32(hit, r_u32(hit) | 0x20);
                    clock = r_u32(object + 96);
                    phase = r_u16(object + 70);
                    tick = r_u16(clock);
                    sub_8001F9CC(object, phase + tick);
                    voice = sub_8004410C();
                    descriptor = r_u32(object + 88);
                    table = r_u32(descriptor + 8);
                    sub_800447E8(voice, table, 2, object + 72);
                    aircraft = sub_8001FFD4(0x80065A18, 113);
                    if (aircraft != 0) {
                        uint32 source = r_u32(value);
                        uint32 owner;
                        uint32 flags;
                        w_u8(aircraft + 8, 2);
                        owner = r_u32(source + 228);
                        if (owner == 0)
                            owner = source;
                        flags = r_u32(aircraft);
                        w_u32(aircraft + 164, owner);
                        w_u32(aircraft, flags & ~0x22);
                        sub_80020844(aircraft);
                        if ((r_u32(aircraft) & 0x80) == 0) {
                            voice = sub_8004410C();
                            descriptor = r_u32(aircraft + 88);
                            w_u8(aircraft + 5, voice);
                            table = r_u32(descriptor + 8);
                            sub_800443C8((sint8)voice, table, 1, 0, voice << 24);
                            sub_80020744(aircraft);
                        }
                    }
                    w_u8(object + 8, 1);
                    return 0;
                }
            }
            result = sub_8002239C(object, value);
        }
        break;
    case 0x1690:
        result = sub_80022320(object, value);
        break;
    case 0x17A4:
        return 0;
    default:
        abort();
    }
    if (result != 0) {
        sub_80020778(object);
        sub_80020844(object);
    }
    return 0;
}
