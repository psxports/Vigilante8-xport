#include "batch.h"

static uint32 checked_matrix_add(uint32 first, uint32 second, uint32 pc)
{
    uint32 result = first + second;
    if ((~(first ^ second) & (first ^ result) & 0x80000000) != 0)
        xport_mips_overflow_exception(pc);
    return result;
}

static uint32 absolute_packed_rotation(uint32 value, uint32 pc)
{
    if ((sint32)value < 0) {
        if (value == 0x80000000) xport_mips_overflow_exception(pc);
        value = 0 - value;
    }
    if ((value & 0x8000) != 0) value ^= 0xFFFF;
    return value;
}

uint32 sub_800430A0(uint32 object, uint32 state, uint32 step)
{
    uint32 target_x;
    uint32 object_x;
    uint32 target_z;
    uint32 object_z;
    uint32 delta_x;
    uint32 delta_z;
    uint32 absolute_x;
    uint32 absolute_z;
    uint32 angle;
    FUNCTION_MARKER(0x800430A0, "SLUS_005.10");
    target_x = r_u32(state + 8);
    object_x = r_u32(object + 36);
    target_z = r_u32(state + 12);
    object_z = r_u32(object + 44);
    delta_x = target_x - object_x;
    delta_z = target_z - object_z;
    absolute_x = (sint32)delta_x < 0 ? 0 - delta_x : delta_x;
    absolute_z = (sint32)delta_z < 0 ? 0 - delta_z : delta_z;
    if ((sint32)absolute_x < (sint32)step && (sint32)absolute_z < (sint32)step) {
        if (r_s16(state) > 0) {
            uint32 index = r_u16(state + 2);
            uint32 table = r_u32(state + 4);
            sint32 offset;
            uint32 packed;
            index += 1;
            w_u16(state + 2, index);
            offset = (sint32)(index << 16) >> 14;
            packed = r_u32(table + offset);
            if (packed != 0) {
                w_u32(state + 8, packed << 16);
                w_u32(state + 12, packed & 0xFFFF0000);
            } else {
                w_u16(state, 0xFFFF);
            }
        } else {
            w_u16(state, 0xFFFF);
        }
    }
    angle = ratan2((sint32)delta_x, (sint32)delta_z);
    return (sint32)(angle << 20) >> 20;
}

uint32 sub_8004319C(uint32 matrix, uint32 vector, uint32 destination)
{
    uint32 rotation[5];
    uint32 translation[3];
    uint32 transformed[3];
    uint32 result[3];
    uint32 i;
    FUNCTION_MARKER(0x8004319C, "SLUS_005.10");
    for (i = 0; i < 5; ++i) rotation[i] = r_u32(matrix + i * 4);
    for (i = 0; i < 5; ++i) xport_gte_write_control(i, rotation[i]);
    for (i = 0; i < 3; ++i) translation[i] = r_u32(matrix + 20 + i * 4);
    for (i = 0; i < 3; ++i) xport_gte_write_control(5 + i, translation[i]);
    xport_gte_write_data(0, r_u32(vector));
    xport_gte_write_data(1, r_u32(vector + 4));
    xport_gte_execute(0x00486012);
    for (i = 0; i < 3; ++i) translation[i] = r_u32(matrix + 20 + i * 4);
    for (i = 0; i < 3; ++i) transformed[i] = xport_gte_read_data(25 + i);
    for (i = 0; i < 3; ++i)
        result[i] = checked_matrix_add(translation[i], transformed[i], 0x80043204 + i * 4);
    for (i = 0; i < 3; ++i) w_u32(destination + i * 4, result[i]);
    return destination;
}

uint32 sub_800436C8(uint32 matrix)
{
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 fourth;
    sint32 last;
    FUNCTION_MARKER(0x800436C8, "SLUS_005.10");
    first = r_u32(matrix);
    second = r_u32(matrix + 4);
    third = r_u32(matrix + 8);
    first = absolute_packed_rotation(first, 0x800436D8);
    xport_gte_write_control(0, first);
    second = absolute_packed_rotation(second, 0x800436F4);
    fourth = r_u32(matrix + 12);
    xport_gte_write_control(1, second);
    third = absolute_packed_rotation(third, 0x80043710);
    last = r_s16(matrix + 16);
    xport_gte_write_control(2, third);
    fourth = absolute_packed_rotation(fourth, 0x8004372C);
    xport_gte_write_control(3, fourth);
    if (last < 0) last = -last;
    xport_gte_write_control(4, last);
    return fourth;
}

uint32 sub_80043864(uint32 matrix, uint32 scale, uint32 destination)
{
    static const uint8 columns[9] = {0, 1, 2, 0, 1, 2, 0, 1, 2};
    sint32 scales[3];
    uint32 packed;
    uint32 next;
    uint32 i;
    sint32 low;
    sint32 high;
    FUNCTION_MARKER(0x80043864, "SLUS_005.10");
    packed = r_u32(matrix);
    scales[0] = r_s16(scale);
    scales[1] = r_s16(scale + 2);
    scales[2] = r_s16(scale + 4);
    for (i = 0; i < 4; ++i) {
        next = r_u32(matrix + (i + 1) * 4);
        low = (sint16)packed * scales[columns[i * 2]];
        high = ((sint32)packed >> 16) * scales[columns[i * 2 + 1]];
        w_u32(destination + i * 4, ((uint32)(low >> 12) & 0xFFFF) |
            ((uint32)(high >> 12) << 16));
        packed = next;
    }
    low = (sint16)packed * scales[2];
    w_u32(destination + 16, low >> 12);
    return matrix;
}
