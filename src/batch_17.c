#include "batch.h"

static sint32 short_dot(sint32 lx, sint32 rx, sint32 ly, sint32 ry,
    sint32 lz, sint32 rz)
{
    uint32 sum = (uint32)(lx * rx) + (uint32)(ly * ry);
    return (sint32)(sum + (uint32)(lz * rz));
}

sint32 sub_80016810(uint32 left, uint32 right)
{
    sint32 lx, rx, ly, ry, lz, rz;
    FUNCTION_MARKER(0x80016810, "SLUS_005.10");
    lx = r_s16(left);
    rx = r_s16(right);
    ly = r_s16(left + 2);
    ry = r_s16(right + 2);
    lz = r_s16(left + 4);
    rz = r_s16(right + 4);
    return short_dot(lx, rx, ly, ry, lz, rz);
}

sint32 v8_native_16810(const sint16 *left, const sint16 *right)
{
    sint32 lx, rx, ly, ry, lz, rz;
    FUNCTION_MARKER(0x80016810, "SLUS_005.10");
    lx = left[0];
    rx = right[0];
    ly = left[1];
    ry = right[1];
    lz = left[2];
    rz = right[2];
    return short_dot(lx, rx, ly, ry, lz, rz);
}

static void transform_point_result(uint32 guest_destination, sint32 *host_destination)
{
    uint32 i;
    xport_gte_execute(0x480012);
    for (i = 0; i < 3; ++i) {
        uint32 value = xport_gte_read_data(25 + i);
        if (host_destination != 0)
            host_destination[i] = (sint32)value;
        else
            w_u32(guest_destination + i * 4, value);
    }
}

uint32 sub_80043224(uint32 source, uint32 destination)
{
    FUNCTION_MARKER(0x80043224, "SLUS_005.10");
    xport_gte_write_data(0, r_u32(source));
    xport_gte_write_data(1, r_u32(source + 4));
    transform_point_result(destination, 0);
    return destination;
}

sint32 *v8_native_43224(uint32 source, sint32 *destination)
{
    FUNCTION_MARKER(0x80043224, "SLUS_005.10");
    xport_gte_write_data(0, r_u32(source));
    xport_gte_write_data(1, r_u32(source + 4));
    transform_point_result(0, destination);
    return destination;
}

uint32 v8_native_16A20(const sint32 *vector)
{
    FUNCTION_MARKER(0x80016A20, "SLUS_005.10");
    return v8_native_vector_length_host(vector);
}

static sint32 light_divide(sint32 numerator, sint32 denominator)
{
    if (denominator == 0)
        return numerator < 0 ? 1 : -1;
    if (numerator == (sint32)0x80000000 && denominator == -1)
        return numerator;
    return numerator / denominator;
}

uint32 sub_80100FA8(uint32 light, const sint32 *point, const sint16 *normal)
{
    sint16 direction[3], normalized[3];
    sint32 delta[3], facing, alignment, magnitude, angular;
    uint32 outer_angle, inner_angle, outer_cosine, inner_cosine;
    uint32 point_x, light_x, distance, maximum, minimum, denominator, radial;
    uint32 product, power;
    FUNCTION_MARKER(0x00000FA8, "LOAD.DLL");
    direction[0] = (sint16)r_u16(light + 18);
    direction[1] = (sint16)r_u16(light + 24);
    direction[2] = (sint16)r_u16(light + 30);
    facing = v8_native_16810(normal, direction);
    if (facing >= 0)
        return 0;
    outer_angle = r_u16(light + 142);
    point_x = point[0];
    outer_cosine = r_u16(0x800607B4 + (outer_angle & 0xFFF) * 4 + 2);
    inner_angle = r_u16(light + 140);
    light_x = r_u32(light + 72);
    inner_cosine = r_u16(0x800607B4 + (inner_angle & 0xFFF) * 4 + 2);
    delta[0] = (sint32)(point_x - light_x);
    delta[1] = (sint32)((uint32)point[1] - r_u32(light + 76));
    delta[2] = (sint32)((uint32)point[2] - r_u32(light + 80));
    distance = v8_native_16A20(delta);
    sub_80016B08(delta, normalized);
    alignment = v8_native_16810(normalized, direction) / 4096;
    maximum = r_u32(light + 136);
    if (distance >= maximum || (sint32)outer_cosine >= alignment)
        return 0;
    magnitude = (sint32)(0 - (uint32)facing) / 4096;
    minimum = r_u32(light + 132);
    denominator = (maximum - minimum) >> 12;
    radial = denominator == 0 ? 0xFFFFFFFF : (maximum - distance) / denominator;
    if ((sint32)radial > 4096)
        radial = 4096;
    product = (uint32)magnitude * radial;
    magnitude = (sint32)product / 4096;
    angular = light_divide((sint32)((outer_cosine - (uint32)alignment) << 12),
        (sint32)outer_cosine - (sint32)inner_cosine);
    if (angular > 4096)
        angular = 4096;
    product = (uint32)magnitude * (uint32)angular;
    magnitude = (sint32)product / 4096;
    power = r_u16(light + 144);
    product = (uint32)magnitude * power;
    return ((sint32)product / 4096) & 0xFFFF;
}

uint32 sub_801011A0(uint32 module, uint32 output, uint32 color,
    uint32 point, uint32 normal)
{
    sint32 position[3];
    SVECTOR direction;
    sint16 components[3];
    uint32 packed, red, green, blue, cursor, next, blue_below_limit;
    FUNCTION_MARKER(0x000011A0, "LOAD.DLL");
    v8_native_43224(point, position);
    v8_native_4316C(normal, &direction);
    packed = gte_normal_color_col(&direction, r_u32(color));
    components[0] = direction.vx;
    components[1] = direction.vy;
    components[2] = direction.vz;
    red = packed & 0xFF;
    cursor = r_u32(module + 0x7D90);
    green = (packed >> 8) & 0xFF;
    next = r_u32(cursor);
    blue = (packed >> 16) & 0xFF;
    while (next != 0) {
        uint32 light = r_u32(cursor + 8);
        uint32 weight = sub_80100FA8(light, position, components) & 0xFFFF;
        if (weight != 0) {
            red += weight * r_u8(light + 128) / 4096;
            green += weight * r_u8(light + 129) / 4096;
            blue += weight * r_u8(light + 130) / 4096;
        }
        cursor = next;
        next = r_u32(next);
    }
    w_u8(output, (sint32)red < 255 ? red : 255);
    w_u8(output + 1, (sint32)green < 255 ? green : 255);
    blue_below_limit = (sint32)blue < 255;
    w_u8(output + 2, blue_below_limit ? blue : 255);
    return blue_below_limit;
}

uint32 sub_8010243C(uint32 count)
{
    uint32 result;
    FUNCTION_MARKER(0x0000243C, "LOAD.DLL");
    result = sub_800116F4((count << 4) + 48);
    w_u32(result + 28, count);
    return result;
}
