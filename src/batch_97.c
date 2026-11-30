#include "batch.h"
#include <string.h>

static void height_rotate(uint32 matrix, const uint8 *host_matrix, const sint32 *source, sint32 *destination, uint32 transpose)
{
    sint32 vector[3];
    uint32 i;
    if (host_matrix != NULL)
    {
        for (i = 0; i < 3; ++i)
            vector[i] = source[i];
        v8_native_collision_height_rotate(host_matrix, vector, transpose);
        for (i = 0; i < 3; ++i)
            destination[i] = vector[i];
    }
    else if (transpose != 0)
    {
        inverse_rotate_host_vector(matrix, source, destination);
    }
    else
    {
        v8_native_43358(matrix, source, destination);
    }
}

static uint32 height_geometry(uint32 shape, uint32 matrix, const uint8 *host_matrix, uint32 height, uint32 point, const sint32 *host_point, uint32 normal, sint16 *host_normal)
{
    sint32 delta[3], local[3], best_normal[3] = {0};
    sint32 lower, upper, floor, world, candidate, ir_y, divisor;
    uint16 component;
    uint64 numerator;
    uint32 i, kind, value, translation, plane, index, rejected, x, z;
    if (shape == 0)
        return 0;
    for (i = 0; i < 3; ++i)
    {
        value = host_point != NULL ? host_point[i] : r_u32(point + 4 * i);
        if (host_matrix != NULL)
            memcpy(&translation, host_matrix + 20 + 4 * i, sizeof(translation));
        else
            translation = r_u32(matrix + 20 + 4 * i);
        delta[i] = value - translation;
    }
    while (r_u16(shape) != 0)
    {
        kind = r_u16(shape);
        if (kind == 1)
        {
            height_rotate(matrix, host_matrix, delta, local, 1);
            if (local[0] >= r_s32(shape + 16) || r_s32(shape + 4) >= local[0] || local[2] >= r_s32(shape + 24) || r_s32(shape + 12) >= local[2] || local[1] >= r_s32(shape + 20))
            {
                shape += 28;
                continue;
            }
            floor = r_s32(shape + 8);
            if (local[1] >= (sint32)((uint32)floor + 10240) || (sint32)((uint32)floor - 10240) >= local[1])
            {
                shape += 28;
                continue;
            }
            if (host_matrix != NULL)
                memcpy(&translation, host_matrix + 24, sizeof(translation));
            else
                translation = r_u32(matrix + 24);
            world = translation + (uint32)floor;
            if (world >= (sint32)height)
            {
                value = host_point != NULL ? host_point[1] : r_u32(point + 4);
                if ((sint32)(height + 65536) >= (sint32)value)
                {
                    x = host_point != NULL ? host_point[0] : r_u32(point);
                    z = host_point != NULL ? host_point[2] : r_u32(point + 8);
                    if (r_u16(sub_800255F4(x, z) + 2) != 0)
                    {
                        shape += 28;
                        continue;
                    }
                }
            }
            if (normal != 0 || host_normal != NULL)
            {
                for (i = 0; i < 3; ++i)
                {
                    if (host_matrix != NULL)
                    {
                        memcpy(&component, host_matrix + 2 + 6 * i, sizeof(component));
                        value = component;
                    }
                    else
                        value = r_u16(matrix + 2 + 6 * i);
                    value = 0 - value;
                    if (host_normal != NULL)
                        host_normal[i] = (sint16)value;
                    else
                        w_u16(normal + 2 * i, value);
                }
            }
            local[1] = r_s32(shape + 8);
            height_rotate(matrix, host_matrix, local, local, 0);
            if (host_matrix != NULL)
                memcpy(&translation, host_matrix + 24, sizeof(translation));
            else
                translation = r_u32(matrix + 24);
            return translation + local[1];
        }
        if (kind != 2)
            continue;
        SetRotMatrix(host_matrix != NULL ? (MATRIX *)host_matrix : (MATRIX *)psx_addr(matrix, 20));
        lower = (sint32)0x80010000;
        upper = 0x7FFF0000;
        rejected = 0;
        index = 0;
        if (r_u16(shape + 2) != 0)
        {
            do
            {
                plane = shape + 4 + 12 * index;
                xport_gte_write_data(0, r_u32(plane));
                xport_gte_write_data(1, r_u32(plane + 4));
                xport_gte_execute(0x486012);
                numerator = (uint64)((sint64)r_s32(plane + 8) * 4096);
                value = xport_gte_read_data(9);
                numerator -= (uint64)((sint64)(sint32)value * delta[0]);
                value = xport_gte_read_data(11);
                numerator -= (uint64)((sint64)(sint32)value * delta[2]);
                ir_y = (sint32)xport_gte_read_data(10);
                if (ir_y < 0)
                {
                    divisor = (sint32)xport_gte_read_data(10);
                    candidate = (uint32)__divdi3PSX(numerator, (uint64)(sint64)divisor);
                    if (lower < candidate)
                    {
                        lower = candidate;
                        best_normal[0] = (sint16)xport_gte_read_data(9);
                        best_normal[1] = (sint16)xport_gte_read_data(10);
                        best_normal[2] = (sint16)xport_gte_read_data(11);
                    }
                }
                else
                {
                    ir_y = (sint32)xport_gte_read_data(10);
                    if (ir_y > 0)
                    {
                        divisor = (sint32)xport_gte_read_data(10);
                        candidate = (uint32)__divdi3PSX(numerator, (uint64)(sint64)divisor);
                        if (candidate < delta[1])
                        {
                            rejected = 1;
                            break;
                        }
                        if (candidate < upper)
                            upper = candidate;
                    }
                    else if ((sint64)numerator < 0)
                    {
                        rejected = 1;
                        break;
                    }
                }
                value = r_u16(shape + 2);
                ++index;
            } while (index < value);
        }
        if (rejected == 0 && lower < upper)
        {
            if (host_matrix != NULL)
                memcpy(&translation, host_matrix + 24, sizeof(translation));
            else
                translation = r_u32(matrix + 24);
            world = (uint32)lower + translation;
            if (world < (sint32)height)
            {
                value = host_point != NULL ? host_point[1] : r_u32(point + 4);
                if ((sint32)(value - 10240) < world && best_normal[1] < -2048)
                {
                    if (host_normal != NULL)
                    {
                        host_normal[0] = (sint16)best_normal[0];
                        host_normal[1] = (sint16)best_normal[1];
                        host_normal[2] = (sint16)best_normal[2];
                    }
                    else if (normal != 0)
                    {
                        w_u32(normal, (uint16)best_normal[0] | ((uint32)(uint16)best_normal[1] << 16));
                        w_u32(normal + 4, (uint16)best_normal[2]);
                    }
                    if (host_matrix != NULL)
                        memcpy(&translation, host_matrix + 24, sizeof(translation));
                    else
                        translation = r_u32(matrix + 24);
                    return translation + lower;
                }
            }
        }
        shape += 4 + 12 * r_u16(shape + 2);
    }
    return 0;
}

static uint32 height_children(uint32 object, uint32 matrix, const uint8 *host_matrix, uint32 height, uint32 point, const sint32 *host_point, uint32 normal, sint16 *host_normal)
{
    uint32 child, result, shape, dot;
    sint16 middle;
    MATRIX composed = {0}, input;
    child = r_u32(object + 56);
    while (child != 0)
    {
        shape = r_u32(child + 92);
        if (shape != 0)
        {
            if (host_matrix != NULL)
            {
                memcpy(&input, host_matrix, 32);
                CompMatrixLV(&input, (MATRIX *)psx_addr(child + 16, 32), &composed);
            }
            else
            {
                CompMatrixLV((MATRIX *)psx_addr(matrix, 32), (MATRIX *)psx_addr(child + 16, 32), &composed);
            }
            middle = composed.m[1][1];
            if (middle > 0)
                dot = 2049;
            else
            {
                dot = composed.m[0][1] * r_s16(object + 18);
                dot += middle * r_s16(object + 24);
                dot += composed.m[2][1] * r_s16(object + 30);
            }
            if ((sint32)dot >= 2049)
            {
                shape = r_u32(child + 92);
                result = height_geometry(shape, 0, (const uint8 *)&composed, height, point, host_point, normal, host_normal);
                if (result != 0)
                    return result;
            }
            if ((r_u32(child) & 0x800) != 0)
            {
                result = height_children(child, 0, (const uint8 *)&composed, height, point, host_point, normal, host_normal);
                if (result != 0)
                    return result;
            }
        }
        else if ((r_u32(child) & 0x800) != 0)
        {
            if (host_matrix != NULL)
            {
                memcpy(&input, host_matrix, 32);
                CompMatrixLV(&input, (MATRIX *)psx_addr(child + 16, 32), &composed);
            }
            else
            {
                CompMatrixLV((MATRIX *)psx_addr(matrix, 32), (MATRIX *)psx_addr(child + 16, 32), &composed);
            }
            result = height_children(child, 0, (const uint8 *)&composed, height, point, host_point, normal, host_normal);
            if (result != 0)
                return result;
        }
        child = r_u32(child + 52);
    }
    return 0;
}

uint32 sub_8001EF74(uint32 shape, uint32 matrix, uint32 height, uint32 point, uint32 normal)
{
    FUNCTION_MARKER(0x8001EF74, "SLUS_005.10");
    return height_geometry(shape, matrix, NULL, height, point, NULL, normal, NULL);
}

uint32 sub_8001F3AC(uint32 object, uint32 matrix, uint32 height, uint32 point, uint32 normal)
{
    FUNCTION_MARKER(0x8001F3AC, "SLUS_005.10");
    return height_children(object, matrix, NULL, height, point, NULL, normal, NULL);
}

uint32 v8_native_1EF74(uint32 shape, uint32 matrix, const uint8 *host_matrix, uint32 height, const sint32 *point, sint16 *normal)
{
    return height_geometry(shape, matrix, host_matrix, height, 0, point, 0, normal);
}

uint32 v8_native_1F3AC(uint32 object, uint32 matrix, const uint8 *host_matrix, uint32 height, const sint32 *point, sint16 *normal)
{
    return height_children(object, matrix, host_matrix, height, 0, point, 0, normal);
}
