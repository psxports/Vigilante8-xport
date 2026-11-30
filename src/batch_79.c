#include "batch.h"

static uint32 curve_truncate(uint32 value, sint32 divisor)
{
    return (sint32)value / divisor;
}

uint32 sub_80042390(uint32 curve, sint32 parameter, uint32 position, VECTOR *direction)
{
    uint32 start;
    uint32 end;
    uint32 start_tangent_x;
    uint32 end_tangent_x;
    uint32 start_x;
    uint32 end_x;
    uint32 start_z;
    uint32 end_z;
    uint32 start_tangent_z;
    uint32 end_tangent_z;
    uint32 parameter_word = parameter;
    uint32 cubic_x;
    uint32 cubic_z;
    uint32 quadratic_x;
    uint32 quadratic_z;
    uint32 linear_x;
    uint32 linear_z;
    uint32 result_x;
    uint32 result_z;
    uint32 result_y;
    uint32 flags;
    uint32 derivative_x;
    uint32 derivative_z;
    FUNCTION_MARKER(0x80042390, "SLUS_005.10");
    start = r_u32(curve);
    end = r_u32(curve + 4);
    start_tangent_x = r_u32(curve + 16);
    end_tangent_x = r_u32(curve + 24);
    start_x = r_u32(start);
    end_x = r_u32(end);
    cubic_x = curve_truncate((start_x - end_x) * 2 +
        (start_tangent_x - end_tangent_x) * 3, 16);
    cubic_x = curve_truncate(cubic_x * parameter_word, 4096);
    start_z = r_u32(start + 8);
    end_z = r_u32(end + 8);
    start_tangent_z = r_u32(curve + 20);
    end_tangent_z = r_u32(curve + 28);
    cubic_z = curve_truncate((start_z - end_z) * 2 +
        (start_tangent_z - end_tangent_z) * 3, 16);
    cubic_z = curve_truncate(cubic_z * parameter_word, 4096);
    quadratic_x = curve_truncate((end_x - start_x) * 3 -
        start_tangent_x * 6 + end_tangent_x * 3, 16);
    quadratic_z = curve_truncate((end_z - start_z) * 3 -
        start_tangent_z * 6 + end_tangent_z * 3, 16);
    linear_x = curve_truncate(start_tangent_x * 3, 16);
    linear_z = curve_truncate(start_tangent_z * 3, 16);
    result_x = curve_truncate((curve_truncate((cubic_x + quadratic_x) *
        parameter_word, 4096) + linear_x) * parameter_word, 256);
    start = r_u32(curve);
    start_x = r_u32(start);
    w_u32(position, result_x + start_x);
    result_z = curve_truncate((curve_truncate((cubic_z + quadratic_z) *
        parameter_word, 4096) + linear_z) * parameter_word, 256);
    start = r_u32(curve);
    start_z = r_u32(start + 8);
    result_z += start_z;
    w_u32(position + 8, result_z);
    flags = r_u16(curve + 12);
    if ((flags & 8) != 0) {
        start = r_u32(curve);
        result_y = r_u32(start + 4);
    } else if ((flags & 1) != 0) {
        uint32 end_y;
        uint32 start_y;
        end = r_u32(curve + 4);
        start = r_u32(curve);
        end_y = r_u32(end + 4);
        start_y = r_u32(start + 4);
        result_y = start_y + curve_truncate(parameter_word * (end_y - start_y), 4096);
    } else {
        result_y = sub_80025400(r_u32(position), result_z);
    }
    w_u32(position + 4, result_y);
    derivative_x = curve_truncate(curve_truncate((cubic_x * 3 +
        quadratic_x * 2) * parameter_word, 4096) + linear_x, 256);
    direction->vx = derivative_x;
    derivative_z = curve_truncate(curve_truncate((cubic_z * 3 +
        quadratic_z * 2) * parameter_word, 4096) + linear_z, 256);
    direction->vz = derivative_z;
    return derivative_z;
}

uint32 sub_80042698(uint32 curve, uint32 direction)
{
    uint32 index;
    uint32 selected;
    uint32 entry;
    uint32 iteration = 0;
    sint32 count;
    FUNCTION_MARKER(0x80042698, "SLUS_005.10");
    index = r_u32(direction);
    selected = r_u32(curve + (index << 2));
    count = r_s16(selected + 18);
    if (count <= 0) return 0;
    entry = selected;
    for (;;) {
        uint32 candidate = r_u32(entry + 28);
        if (candidate != curve) {
            uint32 candidate_type = r_u16(candidate + 8);
            uint32 curve_type = r_u16(curve + 8);
            if (candidate_type == curve_type) {
                uint32 reversed = r_u32(candidate) == selected;
                w_u32(direction, reversed);
                return r_u32(entry + 28);
            }
        }
        count = r_s16(selected + 18);
        iteration += 1;
        entry += 4;
        if ((sint32)iteration >= count) return 0;
    }
}
