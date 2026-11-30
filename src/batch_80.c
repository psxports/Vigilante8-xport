#include "batch.h"

static uint32 curve_midpoint(uint32 first, uint32 second)
{
    return (sint32)(first + second) / 2;
}

static uint32 curve_endpoint_gap(const uint32 *control, uint32 axis, uint32 value)
{
    uint32 low = (sint32)control[6 + axis] < (sint32)control[axis] ? 6 : 0;
    uint32 upper_delta = value - control[6 - low + axis];
    uint32 lower_delta = value - control[low + axis];
    uint32 positive = (sint32)upper_delta > 0 ? upper_delta : 0;
    uint32 negative = (sint32)lower_delta < 0 ? lower_delta : 0;
    return positive - negative;
}

uint32 sub_80042724(uint32 curve, uint32 position, sint32 *subcurve)
{
    uint32 control[8];
    uint32 left[8];
    uint32 right[8];
    uint32 point;
    uint32 tangent;
    uint32 lower = 0;
    uint32 upper = 4096;
    uint32 iteration;
    uint32 axis;
    uint32 i;
    FUNCTION_MARKER(0x80042724, "SLUS_005.10");
    point = r_u32(curve);
    control[0] = r_u32(point);
    point = r_u32(curve);
    control[1] = r_u32(point + 8);
    point = r_u32(curve);
    tangent = r_u32(curve + 16);
    control[2] = r_u32(point) + tangent;
    point = r_u32(curve);
    tangent = r_u32(curve + 20);
    control[3] = r_u32(point + 8) + tangent;
    point = r_u32(curve + 4);
    tangent = r_u32(curve + 24);
    control[4] = r_u32(point) + tangent;
    point = r_u32(curve + 4);
    tangent = r_u32(curve + 28);
    control[5] = r_u32(point + 8) + tangent;
    point = r_u32(curve + 4);
    control[6] = r_u32(point);
    point = r_u32(curve + 4);
    control[7] = r_u32(point + 8);
    for (iteration = 0; iteration < 8; ++iteration) {
        uint32 query_x;
        uint32 query_z;
        uint32 left_gap;
        uint32 right_gap;
        uint32 middle_parameter = (lower + upper) / 2;
        for (axis = 0; axis < 2; ++axis) {
            uint32 middle = curve_midpoint(control[2 + axis], control[4 + axis]);
            uint32 center;
            left[axis] = control[axis];
            left[2 + axis] = curve_midpoint(control[axis], control[2 + axis]);
            left[4 + axis] = curve_midpoint(left[2 + axis], middle);
            right[6 + axis] = control[6 + axis];
            right[4 + axis] = curve_midpoint(control[4 + axis], control[6 + axis]);
            right[2 + axis] = curve_midpoint(right[4 + axis], middle);
            center = curve_midpoint(left[4 + axis], right[2 + axis]);
            left[6 + axis] = center;
            right[axis] = center;
        }
        query_x = r_u32(position);
        query_z = r_u32(position + 8);
        left_gap = curve_endpoint_gap(left, 0, query_x) +
            curve_endpoint_gap(left, 1, query_z);
        right_gap = curve_endpoint_gap(right, 0, query_x) +
            curve_endpoint_gap(right, 1, query_z);
        if ((sint32)left_gap < (sint32)right_gap) {
            for (i = 0; i < 8; ++i) control[i] = left[i];
            upper = middle_parameter;
        } else {
            for (i = 0; i < 8; ++i) control[i] = right[i];
            lower = middle_parameter;
        }
    }
    for (i = 0; i < 8; ++i) subcurve[i] = control[i];
    return (lower + upper) / 2;
}

uint32 sub_80042CDC(uint32 position, sint32 type)
{
    uint32 outer_count;
    uint32 outer_index = 0;
    uint32 table;
    uint32 best_gap = 0x7FFFFFFF;
    uint32 best_curve = 0;
    uint32 type_word = type;
    FUNCTION_MARKER(0x80042CDC, "SLUS_005.10");
    outer_count = r_u32(0x80065BC4);
    if ((sint32)outer_count <= 0) return 0;
    table = r_u32(0x80065BD8);
    for (;;) {
        uint32 point = r_u32(table);
        sint32 count = r_s16(point + 18);
        uint32 entry = point;
        uint32 index;
        for (index = 0; (sint32)index < count; ++index, entry += 4) {
            uint32 curve = r_u32(entry + 28);
            uint32 start = r_u32(curve);
            if (start == point && (type == -1 || r_u16(curve + 8) == type_word)) {
                uint32 end = r_u32(curve + 4);
                uint32 start_x = r_u32(point);
                uint32 start_z = r_u32(point + 8);
                uint32 end_x = r_u32(end);
                uint32 end_z = r_u32(end + 8);
                uint32 low_x = (sint32)end_x < (sint32)start_x;
                uint32 low_z = (sint32)end_z < (sint32)start_z;
                uint32 endpoint;
                uint32 query_x;
                uint32 query_z;
                uint32 delta;
                uint32 positive_x;
                uint32 negative_x;
                uint32 positive_z;
                uint32 negative_z;
                uint32 gap;
                endpoint = r_u32(curve + (1 - low_x) * 4);
                query_x = r_u32(position);
                delta = query_x - r_u32(endpoint);
                positive_x = (sint32)delta > 0 ? delta : 0;
                endpoint = r_u32(curve + low_x * 4);
                delta = query_x - r_u32(endpoint);
                negative_x = (sint32)delta < 0 ? delta : 0;
                endpoint = r_u32(curve + (1 - low_z) * 4);
                query_z = r_u32(position + 8);
                delta = query_z - r_u32(endpoint + 8);
                positive_z = (sint32)delta > 0 ? delta : 0;
                endpoint = r_u32(curve + low_z * 4);
                delta = query_z - r_u32(endpoint + 8);
                negative_z = (sint32)delta < 0 ? delta : 0;
                gap = (positive_x - negative_x) + (positive_z - negative_z);
                if ((sint32)gap < (sint32)best_gap) {
                    best_gap = gap;
                    best_curve = curve;
                }
            }
        }
        outer_count = r_u32(0x80065BC4);
        outer_index += 1;
        table += 4;
        if ((sint32)outer_index >= (sint32)outer_count) return best_curve;
    }
}
