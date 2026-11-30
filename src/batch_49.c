#include "batch.h"

static sint32 normalized_component(sint32 component, uint32 length)
{
    sint32 numerator = component * 4096;
    if (length == 0)
        return numerator < 0 ? 1 : -1;
    return numerator / (sint32)length;
}

uint32 sub_80016860(uint32 first, uint32 second)
{
    uint32 first_x, second_x, first_y, second_y, first_z, second_z;
    FUNCTION_MARKER(0x80016860, "SLUS_005.10");
    first_x = r_u32(first);
    second_x = r_u32(second);
    first_y = r_u32(first + 4);
    second_y = r_u32(second + 4);
    first_z = r_u32(first + 8);
    second_z = r_u32(second + 8);
    return first_x * second_x + first_y * second_y + first_z * second_z;
}

uint32 sub_800168B0(uint32 source, uint32 output)
{
    sint32 x, y;
    uint32 square, length;
    FUNCTION_MARKER(0x800168B0, "SLUS_005.10");
    x = r_s16(source);
    y = r_s16(source + 2);
    square = (uint32)(x * x) + y * y;
    length = SquareRoot0PSX(square, 0x80060494);
    x = r_s16(source);
    w_u16(output, normalized_component(x, length));
    y = r_s16(source + 2);
    w_u16(output + 2, normalized_component(y, length));
    return length;
}

uint32 sub_80016940(uint32 vector)
{
    FUNCTION_MARKER(0x80016940, "SLUS_005.10");
    return sub_80016860(vector, vector);
}

uint32 sub_80016960(uint32 vector)
{
    uint32 square;
    FUNCTION_MARKER(0x80016960, "SLUS_005.10");
    square = sub_80016940(vector);
    return SquareRoot0PSX(square, 0x80060494);
}

uint32 sub_800169C8(uint32 vector)
{
    uint32 x, y, z, square;
    FUNCTION_MARKER(0x800169C8, "SLUS_005.10");
    x = r_u16(vector);
    y = r_u16(vector + 2);
    z = r_u16(vector + 4);
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0xA00428);
    square = xport_gte_read_data(25);
    square += xport_gte_read_data(26);
    square += xport_gte_read_data(27);
    return SquareRoot0PSX(square, 0x80060494);
}
