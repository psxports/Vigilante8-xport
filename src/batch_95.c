#include "batch.h"

static uint32 draw_target_marker(uint32 position, uint32 radius, uint32 model, uint32 matrix, uint32 scale, uint32 guest_ordering, uint32 *host_ordering)
{
    uint32 point[3], x, y, z, bound, phase, product;
    sint32 coefficient, cosine, sine;
    MATRIX marker = {0};
    v8_native_43408(matrix, position, point);
    x = (sint32)(point[0] * scale) >> 8;
    y = (sint32)(point[1] * scale) >> 8;
    z = (sint32)(point[2] * scale) >> 8;
    marker.t[0] = x;
    marker.t[1] = y;
    marker.t[2] = z;
    bound = z * 160;
    if ((sint32)((x - radius) << 8) >= (sint32)bound)
        return bound;
    if ((sint32)((0 - z) * 160) >= (sint32)((x + radius) << 8))
        return 0;
    bound = z * 120;
    if ((sint32)((y - radius) << 8) >= (sint32)bound)
        return bound;
    if ((sint32)((0 - z) * 120) >= (sint32)((y + radius) << 8))
        return 0;
    phase = 0x800607B4 + ((scale << 5) & 0x3FE0);
    coefficient = r_s16(phase + 2);
    product = coefficient * radius;
    cosine = (sint32)product / 1048576;
    marker.m[1][1] = cosine;
    marker.m[0][0] = cosine;
    coefficient = r_s16(phase);
    product = coefficient * radius;
    sine = (sint32)product / 1048576;
    marker.m[1][0] = sine;
    marker.m[0][1] = -sine;
    marker.m[2][2] = 4096;
    if (host_ordering != NULL)
        return v8_native_1BE5C_host_ordering(model, &marker, host_ordering);
    return v8_native_1BE5C(model, &marker, guest_ordering);
}

uint32 sub_8002B610(uint32 position, uint32 radius, uint32 model, uint32 matrix, uint32 scale, uint32 ordering)
{
    FUNCTION_MARKER(0x8002B610, "SLUS_005.10");
    return draw_target_marker(position, radius, model, matrix, scale, ordering, NULL);
}

uint32 v8_native_2B610_host(uint32 position, uint32 radius, uint32 model, uint32 matrix, sint32 scale, uint32 *ordering)
{
    FUNCTION_MARKER(0x8002B610, "SLUS_005.10");
    return draw_target_marker(position, radius, model, matrix, scale, 0, ordering);
}
