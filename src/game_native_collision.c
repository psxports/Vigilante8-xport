#include "game_diagnostics.h"
#include "batch.h"
#include "psx.h"
#include "xport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32 sub_800255F4(uint32 x, uint32 z);

uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value);
uint32 sub_80016A20(uint32 vector);
uint32 sub_8002B940(uint32 object);
uint32 sub_8002C018(uint32 object);
uint32 sub_8002BC18(uint32 object);
uint32 sub_8003FEA8(uint32 position, uint32 color);
uint32 sub_8002D44C(uint32 object);
uint32 sub_800129E8(uint32 player, const char *message);
uint32 sub_8002C6FC(uint32 object, sint32 damage, uint32 point, uint32 mode);
uint32 sub_8002C958(uint32 object, sint32 damage, uint32 point, uint32 mode);
uint32 sub_8004410C(void);
void sub_8004483C(uint32 voice, uint32 table, uint32 sample, uint32 position);
uint32 sub_80012068(uint32 lane, uint32 strength, uint32 secondary, uint32 duration);
void v8_native_43408(uint32 matrix, uint32 vector, uint32 *destination);
void inverse_transform_host_point(uint32 matrix, const sint32 *source, sint32 *destination);

static sint64 dot_short_normal(sint32 x, sint32 y, sint32 z, sint16 nx, sint16 ny, sint16 nz)
{
    return (sint64)x * nx + (sint64)y * ny + (sint64)z * nz;
}

sint64 v8_native_17240(const sint32 *vector, uint32 normal)
{
    uint32 packed = r_u32(normal);
    sint32 x = vector[0];
    sint32 y = vector[1];
    sint32 z = vector[2];
    sint16 nz = r_s16(normal + 4);
    return dot_short_normal(x, y, z, packed, packed >> 16, nz);
}

sint64 sub_80017240(uint32 vector, uint32 normal)
{
    FUNCTION_MARKER(0x80017240, "SLUS_005.10");
    return v8_native_17240(psx_addr(vector, 12), normal);
}

sint64 v8_native_17240_host(const sint32 *vector, const SVECTOR *normal)
{
    return dot_short_normal(vector[0], vector[1], vector[2], normal->vx, normal->vy, normal->vz);
}

static void collision_transform_long(sint32 *vector)
{
    uint32 input[3], high[3], i;
    for (i = 0u; i < 3u; ++i)
    {
        input[i] = (uint32)vector[i];
        xport_gte_write_data(9u + i, (uint32)(vector[i] >> 15));
    }
    xport_gte_execute(0x41E012u);
    for (i = 0u; i < 3u; ++i)
        high[i] = xport_gte_read_data(25u + i) << 3;
    for (i = 0u; i < 3u; ++i)
        xport_gte_write_data(9u + i, input[i] & 0x7FFFu);
    xport_gte_execute(0x49E012u);
    for (i = 0u; i < 3u; ++i)
        vector[i] = (sint32)(xport_gte_read_data(25u + i) + high[i]);
}

static uint32 collision_absolute_pair(uint32 value)
{
    if ((sint32)value < 0)
        value = 0u - value;
    if ((value & 0x8000u) != 0u)
        value ^= 0xFFFFu;
    return value;
}

uint32 v8_native_1E1C0(uint32 first_box, const uint32 *first_matrix, uint32 second_box, const uint32 *second_matrix)
{
    uint32 relative[5], column[3][3], i, j, value;
    sint32 delta[3], center[3], extent[3];
    FUNCTION_MARKER(0x8001E1C0u, "SLUS_005.10");
    for (i = 0u; i < 3u; ++i)
    {
        delta[i] = (sint32)(second_matrix[5u + i] - first_matrix[5u + i]);
        value = r_u32(second_box + i * 4u) + r_u32(second_box + 12u + i * 4u);
        center[i] = (sint32)value / 2;
        value = r_u32(second_box + 12u + i * 4u) - r_u32(second_box + i * 4u);
        extent[i] = (sint32)value / 2;
    }
    xport_gte_write_control(0u, (first_matrix[0] & 0xFFFFu) | (first_matrix[1] & 0xFFFF0000u));
    xport_gte_write_control(3u, (first_matrix[1] & 0xFFFFu) | (first_matrix[2] & 0xFFFF0000u));
    xport_gte_write_control(1u, (first_matrix[0] & 0xFFFF0000u) | (first_matrix[3] & 0xFFFFu));
    xport_gte_write_control(2u, (first_matrix[3] & 0xFFFF0000u) | (first_matrix[2] & 0xFFFFu));
    xport_gte_write_control(4u, first_matrix[4]);
    collision_transform_long(delta);
    for (i = 0u; i < 3u; ++i)
    {
        uint32 xy, z;
        if (i == 0u)
        {
            xy = (second_matrix[0] & 0xFFFFu) | (second_matrix[1] & 0xFFFF0000u);
            z = second_matrix[3];
        }
        else if (i == 1u)
        {
            xy = (second_matrix[0] >> 16) | (second_matrix[2] << 16);
            z = (uint32)(sint32)(sint16)(second_matrix[3] >> 16);
        }
        else
        {
            xy = (second_matrix[1] & 0xFFFFu) | (second_matrix[2] & 0xFFFF0000u);
            z = second_matrix[4];
        }
        xport_gte_write_data(0u, xy);
        xport_gte_write_data(1u, z);
        xport_gte_execute(0x486012u);
        for (j = 0u; j < 3u; ++j)
            column[i][j] = xport_gte_read_data(9u + j);
    }
    relative[0] = (column[0][0] & 0xFFFFu) | (column[1][0] << 16);
    relative[1] = (column[2][0] & 0xFFFFu) | (column[0][1] << 16);
    relative[2] = (column[1][1] & 0xFFFFu) | (column[2][1] << 16);
    relative[3] = (column[0][2] & 0xFFFFu) | (column[1][2] << 16);
    relative[4] = column[2][2];
    for (i = 0u; i < 5u; ++i)
        xport_gte_write_control(i, relative[i]);
    collision_transform_long(center);
    for (i = 0u; i < 3u; ++i)
        center[i] = (sint32)((uint32)center[i] + (uint32)delta[i]);
    for (i = 0u; i < 4u; ++i)
        xport_gte_write_control(i, collision_absolute_pair(relative[i]));
    value = (uint32)(sint32)(sint16)relative[4];
    if ((sint32)value < 0)
        value = 0u - value;
    xport_gte_write_control(4u, value);
    collision_transform_long(extent);
    for (i = 0u; i < 3u; ++i)
    {
        if ((sint32)r_u32(first_box + 12u + i * 4u) < (sint32)((uint32)center[i] - (uint32)extent[i]) || (sint32)((uint32)center[i] + (uint32)extent[i]) < (sint32)r_u32(first_box + i * 4u))
            return 0u;
    }
    return 1u;
}

uint32 v8_native_1E408(uint32 box, const uint32 *box_matrix, uint32 plane, const uint32 *plane_matrix)
{
    sint16 normal[3];
    sint32 local_normal[3], coordinate, distance;
    sint64 dot = 0;
    uint32 i, center, product, projection = 0u;
    FUNCTION_MARKER(0x8001E408u, "SLUS_005.10");
    for (i = 0u; i < 5u; ++i)
        xport_gte_write_control(i, plane_matrix[i]);
    xport_gte_write_data(0u, r_u32(plane));
    xport_gte_write_data(1u, r_u32(plane + 4u));
    xport_gte_execute(0x486012u);
    for (i = 0u; i < 3u; ++i)
        normal[i] = (sint16)xport_gte_read_data(9u + i);
    for (i = 0u; i < 3u; ++i)
    {
        center = r_u32(box + i * 4u) + r_u32(box + 12u + i * 4u);
        coordinate = (sint32)(box_matrix[5u + i] + (uint32)((sint32)center / 2) - plane_matrix[5u + i]);
        dot += (sint64)normal[i] * coordinate;
    }
    distance = (sint32)((uint32)(dot >> 12) - r_u32(plane + 8u));
    if (distance < 0)
        return 1u;
    xport_gte_write_data(0u, (uint32)(uint16)normal[0] | ((uint32)(uint16)normal[1] << 16));
    xport_gte_write_data(1u, (uint32)(uint16)normal[2]);
    xport_gte_write_control(0u, (box_matrix[0] & 0xFFFFu) | (box_matrix[1] & 0xFFFF0000u));
    xport_gte_write_control(3u, (box_matrix[1] & 0xFFFFu) | (box_matrix[2] & 0xFFFF0000u));
    xport_gte_write_control(1u, (box_matrix[0] & 0xFFFF0000u) | (box_matrix[3] & 0xFFFFu));
    xport_gte_write_control(2u, (box_matrix[3] & 0xFFFF0000u) | (box_matrix[2] & 0xFFFFu));
    xport_gte_write_control(4u, box_matrix[4]);
    xport_gte_execute(0x486012u);
    for (i = 0u; i < 3u; ++i)
        local_normal[i] = (sint32)xport_gte_read_data(9u + i);
    for (i = 0u; i < 3u; ++i)
    {
        product = (uint32)local_normal[i] * (r_u32(box + 12u + i * 4u) - r_u32(box + i * 4u));
        if ((sint32)product < 0)
            product = 0u - product;
        projection += product;
    }
    return ((uint32)distance - (uint32)((sint32)projection / 8192)) >> 31;
}

uint32 v8_native_1E9A0(uint32 first, uint32 second, const uint32 *first_matrix, const uint32 *second_matrix)
{
    uint32 first_shape = r_u32(first + 92u), second_shape;
    uint32 first_kind, second_kind, index, count, intersects;
    FUNCTION_MARKER(0x8001E9A0u, "SLUS_005.10");
    if (first_shape == 0u || r_u32(second + 92u) == 0u)
        return 0u;
    while ((first_kind = r_u16(first_shape)) != 0u)
    {
        second_shape = r_u32(second + 92u);
        if (first_kind != 1u && first_kind != 2u)
            continue;
        while ((second_kind = r_u16(second_shape)) != 0u)
        {
            intersects = 0u;
            if (first_kind == 1u && second_kind == 1u)
            {
                intersects = v8_native_1E1C0(first_shape + 4u, first_matrix, second_shape + 4u, second_matrix);
                if (intersects != 0u)
                    intersects = v8_native_1E1C0(second_shape + 4u, second_matrix, first_shape + 4u, first_matrix);
                if (intersects == 0u)
                    second_shape += 28u;
            }
            else if (first_kind == 1u && second_kind == 2u)
            {
                count = r_u16(second_shape + 2u);
                intersects = 1u;
                for (index = 0u; index < count; ++index)
                {
                    if (v8_native_1E408(first_shape + 4u, first_matrix, second_shape + 4u + index * 12u, second_matrix) == 0u)
                    {
                        intersects = 0u;
                        break;
                    }
                }
                if (intersects == 0u)
                    second_shape += r_u16(second_shape + 2u) * 12u + 4u;
            }
            else if (first_kind == 2u && second_kind == 1u)
            {
                count = r_u16(first_shape + 2u);
                intersects = 1u;
                for (index = 0u; index < count; ++index)
                {
                    if (v8_native_1E408(second_shape + 4u, second_matrix, first_shape + 4u + index * 12u, first_matrix) == 0u)
                    {
                        intersects = 0u;
                        break;
                    }
                }
                if (intersects == 0u)
                    second_shape += 28u;
            }
            else if (first_kind == 2u && second_kind == 2u)
            {
                second_shape += r_u16(second_shape + 2u) * 12u + 4u;
            }
            if (intersects != 0u)
            {
                w_u32(0x1F800004u, first_shape);
                w_u32(0x1F800008u, second_shape);
                w_u32(0x1F80000Cu, first);
                w_u32(0x1F800010u, second);
                return 0x1F800000u;
            }
        }
        first_shape += first_kind == 1u ? 28u : r_u16(first_shape + 2u) * 12u + 4u;
    }
    return 0u;
}

uint32 sub_8001E120(uint32 object, uint32 mode, uint32 contact, uint32 return_pc, uint32 caller_sp)
{
    uint32 callback, result, restored_ra, restored_sp;
    volatile uint32 callback_sp;
    FUNCTION_MARKER(0x8001E120, "SLUS_005.10");
    callback = r_u32(object + 100);
    if (callback == 0)
        return 0;
    w_u32(0x1F8003F8, return_pc);
    w_u32(0x1F8003FC, caller_sp);
    /* Keep the scratch SP read observable at the native callback boundary */
    callback_sp = r_u32(0x1F8003F4);
    (void)callback_sp;
    result = v8_native_terrain_call3(callback, object, mode, contact);
    restored_ra = r_u32(0x1F8003F8);
    restored_sp = r_u32(0x1F8003FC);
    if (restored_ra != return_pc || restored_sp != caller_sp)
    {
        V8_DEBUG_FPRINTF(stderr, "Unresolved collision callback return RA=%08X SP=%08X\n", restored_ra, restored_sp);
        abort();
    }
    return result;
}

static void collision_read_matrix(uint32 address, uint32 *matrix)
{
    uint32 i;
    for (i = 0u; i < 8u; ++i)
        matrix[i] = r_u32(address + 4u * i);
}

static void collision_rotate_normal(const uint32 *matrix, const sint16 *input, sint16 *output, uint32 transpose)
{
    uint32 i;
    xport_gte_write_data(0u, (uint32)(uint16)input[0] | ((uint32)(uint16)input[1] << 16));
    xport_gte_write_data(1u, (uint32)(uint16)input[2]);
    if (transpose != 0u)
    {
        xport_gte_write_control(0u, (matrix[0] & 0xFFFFu) | (matrix[1] & 0xFFFF0000u));
        xport_gte_write_control(3u, (matrix[1] & 0xFFFFu) | (matrix[2] & 0xFFFF0000u));
        xport_gte_write_control(1u, (matrix[0] & 0xFFFF0000u) | (matrix[3] & 0xFFFFu));
        xport_gte_write_control(2u, (matrix[3] & 0xFFFF0000u) | (matrix[2] & 0xFFFFu));
        xport_gte_write_control(4u, matrix[4]);
    }
    else
    {
        for (i = 0u; i < 5u; ++i)
            xport_gte_write_control(i, matrix[i]);
    }
    xport_gte_execute(0x486012u);
    for (i = 0u; i < 3u; ++i)
        output[i] = (sint16)xport_gte_read_data(9u + i);
}

sint32 sub_8001E6DC(uint32 box, uint32 box_matrix, const uint32 *plane, uint32 plane_matrix)
{
    SVECTOR normal = {0, 0, 0, 0};
    uint32 min_x, min_y, min_z, max_x, max_y, max_z;
    uint32 plane_x, plane_y, plane_z, matrix_x, matrix_y, matrix_z;
    uint32 product_x, product_y, product_z, projection;
    sint32 x, y, z, distance;
    sint64 dot;

    FUNCTION_MARKER(0x8001E6DC, "SLUS_005.10");
    ApplyMatrixSV((MATRIX *)psx_addr(plane_matrix, 20), (SVECTOR *)plane, &normal);
    min_x = r_u32(box);
    max_x = r_u32(box + 12);
    plane_x = r_u32(plane_matrix + 20);
    min_y = r_u32(box + 4);
    max_y = r_u32(box + 16);
    matrix_x = r_u32(box_matrix + 20);
    matrix_y = r_u32(box_matrix + 24);
    plane_y = r_u32(plane_matrix + 24);
    max_z = r_u32(box + 20);
    min_z = r_u32(box + 8);
    matrix_z = r_u32(box_matrix + 28);
    plane_z = r_u32(plane_matrix + 28);
    x = (sint32)(matrix_x + (uint32)((sint32)(min_x + max_x) / 2) - plane_x);
    y = (sint32)(matrix_y + (uint32)((sint32)(min_y + max_y) / 2) - plane_y);
    z = (sint32)(matrix_z + (uint32)((sint32)(min_z + max_z) / 2) - plane_z);
    dot = (sint64)normal.vx * x + (sint64)normal.vy * y + (sint64)normal.vz * z;
    distance = (sint32)((uint32)(dot >> 12) - plane[2]);
    sub_8004366C(box_matrix);
    v8_native_4316C_host(&normal, &normal);
    max_x = r_u32(box + 12);
    min_x = r_u32(box);
    max_y = r_u32(box + 16);
    min_y = r_u32(box + 4);
    max_z = r_u32(box + 20);
    min_z = r_u32(box + 8);
    product_x = (uint32)(sint32)normal.vx * (max_x - min_x);
    product_y = (uint32)(sint32)normal.vy * (max_y - min_y);
    product_z = (uint32)(sint32)normal.vz * (max_z - min_z);
    if ((sint32)product_x < 0)
        product_x = 0 - product_x;
    if ((sint32)product_y < 0)
        product_y = 0 - product_y;
    if ((sint32)product_z < 0)
        product_z = 0 - product_z;
    projection = product_x + product_y + product_z;
    return (sint32)((uint32)distance - (uint32)((sint32)projection / 8192));
}

uint32 sub_8001D624(uint32 object);

static uint32 resolve_contact(uint32 object, uint32 contact, V8_CONTACT *host_contact)
{
    uint32 matrix_address, box, shape, kind, i, j, count, selected = 0;
    uint32 plane[3] = {0, 0, 0};
    SVECTOR input = {0, 0, 0, 0};
    sint32 depth, best = -2147483647 - 1;
    matrix_address = sub_8001D624(host_contact != NULL ? host_contact->second_object : r_u32(contact + 16));
    box = host_contact != NULL ? host_contact->first_shape : r_u32(contact + 4);
    if (r_u16(box) != 1)
        return contact;
    box += 4;
    shape = host_contact != NULL ? host_contact->second_shape : r_u32(contact + 8);
    kind = r_u16(shape);
    if (kind != 1 && kind != 2)
        return contact;
    if (kind == 1)
    {
        for (i = 0; i < 6; ++i)
        {
            input.vx = i == 0 ? -4096 : (i == 3 ? 4096 : 0);
            input.vy = i == 1 ? -4096 : (i == 4 ? 4096 : 0);
            input.vz = i == 2 ? -4096 : (i == 5 ? 4096 : 0);
            plane[0] = (uint16)input.vx | ((uint32)(uint16)input.vy << 16);
            plane[1] = (uint16)input.vz;
            plane[2] = r_u32(shape + 4 + i * 4);
            if (i < 3)
                plane[2] = 0 - plane[2];
            depth = sub_8001E6DC(box, object + 16, plane, matrix_address);
            if (best < depth)
            {
                best = depth;
                selected = i;
            }
        }
        input.vx = selected == 0 ? -4096 : (selected == 3 ? 4096 : 0);
        input.vy = selected == 1 ? -4096 : (selected == 4 ? 4096 : 0);
        input.vz = selected == 2 ? -4096 : (selected == 5 ? 4096 : 0);
        ApplyMatrixSV(psx_addr(matrix_address, 20), &input, host_contact != NULL ? &host_contact->world_normal : psx_addr(contact + 32, 8));
    }
    else
    {
        count = r_u16(shape + 2);
        i = 0;
        while (i < count)
        {
            shape = host_contact != NULL ? host_contact->second_shape : r_u32(contact + 8);
            depth = sub_8001E6DC(box, object + 16, psx_addr(shape + 4 + i * 12, 12), matrix_address);
            if (best < depth)
            {
                best = depth;
                selected = i;
            }
            shape = host_contact != NULL ? host_contact->second_shape : r_u32(contact + 8);
            count = r_u16(shape + 2);
            ++i;
        }
        shape = (host_contact != NULL ? host_contact->second_shape : r_u32(contact + 8)) + 4 + selected * 12;
        ApplyMatrixSV(psx_addr(matrix_address, 20), psx_addr(shape, 8), host_contact != NULL ? &host_contact->world_normal : psx_addr(contact + 32, 8));
    }
    if (host_contact != NULL)
    {
        sint16 normal[3];
        normal[0] = host_contact->world_normal.vx;
        normal[1] = host_contact->world_normal.vy;
        normal[2] = host_contact->world_normal.vz;
        v8_native_434F8(object + 16, normal);
        host_contact->local_normal.vx = normal[0];
        host_contact->local_normal.vy = normal[1];
        host_contact->local_normal.vz = normal[2];
    }
    else
    {
        sub_800434F8(object + 16, contact + 32, contact + 40);
    }
    for (j = 0; j < 3; ++j)
    {
        uint32 corner = box + j * 4;
        sint16 normal = host_contact != NULL ? (j == 0 ? host_contact->local_normal.vx : (j == 1 ? host_contact->local_normal.vy : host_contact->local_normal.vz)) : r_s16(contact + 40 + j * 2);
        if (normal < 0)
            corner += 12;
        if (host_contact != NULL)
            host_contact->point[j] = r_u32(corner);
        else
            w_u32(contact + 20 + j * 4, r_u32(corner));
    }
    if (host_contact != NULL)
        host_contact->depth = best;
    else
        w_u32(contact + 48, best);
    return contact;
}

uint32 sub_8001F5A0(uint32 object, uint32 contact)
{
    FUNCTION_MARKER(0x8001F5A0, "SLUS_005.10");
    return resolve_contact(object, contact, NULL);
}

void v8_native_1F974(uint32 object, uint32 contact, V8_CONTACT *destination)
{
    uint32 other;
    destination->object = object;
    destination->first_shape = r_u32(contact + 8);
    destination->second_shape = r_u32(contact + 4);
    destination->first_object = r_u32(contact + 16);
    destination->second_object = r_u32(contact + 12);
    other = r_u32(contact);
    resolve_contact(other, 0, destination);
}

uint32 sub_80012028(uint32 lane, uint32 period, uint32 strength, uint32 secondary, uint32 duration)
{
    uint32 base = 0x80065940u + (lane << 3);
    FUNCTION_MARKER(0x80012028u, "SLUS_005.10");
    w_u8(base + 4u, period);
    w_u8(base + 5u, strength);
    w_u8(base + 6u, secondary);
    w_u8(base + 7u, duration);
    return duration;
}

static uint32 apply_collision_impulse(uint32 object, const sint32 *impulse, uint32 point, const sint32 *host_point)
{
    sint32 transformed[3], lever[3], product;
    uint32 i, mac, result = 0, velocity_y, velocity_z;
    for (i = 0; i < 5; ++i)
        xport_gte_write_control(i, r_u32(object + 16 + i * 4));
    for (i = 0; i < 3; ++i)
        transformed[i] = impulse[i];
    collision_transform_long(transformed);
    for (i = 0; i < 3; ++i)
        lever[i] = host_point != NULL ? host_point[i] : r_s32(point + i * 4);
    for (i = 0; i < 3; ++i)
        xport_gte_write_control(i * 2, lever[i] >> 4);
    for (i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, impulse[i] >> 3);
    xport_gte_execute(0x178000C);
    w_u32(object + 128, r_u32(object + 128) + transformed[0]);
    velocity_y = r_u32(object + 132);
    velocity_z = r_u32(object + 136);
    w_u32(object + 132, velocity_y + transformed[1]);
    w_u32(object + 136, velocity_z + transformed[2]);
    for (i = 0; i < 3; ++i)
    {
        mac = xport_gte_read_data(25 + i);
        product = mac * (uint32)r_s16(object + 156 + i * 2);
        result = r_u32(object + 144 + i * 4) + product / 64;
        w_u32(object + 144 + i * 4, result);
    }
    return result;
}

uint32 sub_80017594(uint32 object, uint32 impulse, uint32 point)
{
    FUNCTION_MARKER(0x80017594, "SLUS_005.10");
    return apply_collision_impulse(object, psx_addr(impulse, 12), point, NULL);
}

uint32 v8_native_17594(uint32 object, const sint32 *impulse, uint32 point)
{
    return apply_collision_impulse(object, impulse, point, NULL);
}

uint32 v8_native_17594_point(uint32 object, const sint32 *impulse, const sint32 *point)
{
    return apply_collision_impulse(object, impulse, 0, point);
}

static sint32 collision_divide(sint32 dividend, sint32 divisor)
{
    if (divisor == 0)
        return dividend < 0 ? 1 : -1;
    if (dividend == (sint32)0x80000000u && divisor == -1)
        return dividend;
    return dividend / divisor;
}

uint32 rotate_contact_normal(uint32 matrix, uint32 normal, uint32 guest_output, sint32 *host_output)
{
    uint32 result, index, value;
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    result = sub_8004366C(matrix);
    xport_gte_execute(0x486012);
    for (index = 0; index < 3; ++index)
    {
        value = xport_gte_read_data(9 + index);
        if (host_output != NULL)
            host_output[index] = value;
        else
            w_u32(guest_output + index * 4, value);
    }
    return result;
}

uint32 sub_8002D82C(uint32 object, uint32 contact)
{
    uint32 other, kind, owner, flags, i, count, product, callback, voice, sample, tag, mass, component, other_mass, other_component;
    sint32 velocity[3], impulse[3], impact, transfer, damage, scale, player_kind, coefficient;
    char message[64];
    FUNCTION_MARKER(0x8002D82Cu, "SLUS_005.10");
    kind = r_u8(r_u32(contact + 16u) + 4u);
    other = r_u32(contact);
    if (kind == 3u)
        return 0u;
    sub_8001F5A0(object, contact);
    kind = r_u8(other + 4u);
    if (kind == 7u)
    {
        if (r_u16(object + 286u) != 0u)
        {
            sub_8002C018(object);
            return 0u;
        }
        if ((r_u32(other) & 0x800000u) != 0u)
        {
            owner = r_u32(other + 128u);
            if (r_u8(owner + 182u) != 0u && r_s16(object + 6u) == r_s8(owner + 183u) && r_u16(other + 10u) != r_u8(owner + 184u))
            {
                count = (r_u8(owner + 185u) + 1u) & 0xFFu;
                w_u8(owner + 185u, count);
                w_u8(owner + 182u, 30u);
                product = r_u16(other + 12u) * (count + 1u);
                tag = r_u8(other + 10u);
                w_u16(other + 12u, product < 0xFFFFu ? product : 0xFFFFu);
            }
            else
            {
                w_u8(owner + 182u, r_u8(owner + 185u) != 0u ? 1u : 30u);
                w_u8(owner + 183u, r_u8(object + 6u));
                tag = r_u8(other + 10u);
            }
            w_u8(owner + 184u, tag);
            flags = r_u32(other) & 0xFF7FFFFFu;
            w_u32(other, flags);
            if (r_u16(object + 12u) == 0u && (flags & 0x1000000u) != 0u)
            {
                if (r_s16(owner + 6u) < 0)
                {
                    uint32 name = sub_8002B940(object);
                    sprintf(message, (const char *)psx_addr(0x8006572Cu, 1u), (const char *)psx_addr(name, 1u));
                    sub_800129E8(r_u32(0x80065314u) != 0u ? 0u - (uint32)(sint32)r_s16(owner + 6u) : 0u, message);
                }
                sub_8002BC18(object);
                sub_8003FEA8(object + 36u, 0x080000FFu);
                component = r_u32(object + 132u);
                w_u32(object + 148u, 50000u);
                w_u32(object + 132u, component - 976512u);
                sub_8002D44C(owner);
                w_u8(owner + 187u, r_u8(owner + 187u) + 1u);
            }
        }
        sub_8002C6FC(object, -(sint32)r_u16(other + 12u), contact + 20u, 1u);
        return 0u;
    }
    if (kind == 1u)
    {
        if ((r_u32(other) & 0x10000u) != 0u)
        {
            coefficient = r_s32(other + 84u) / 256;
            product = r_u32(other + 132u);
        }
        else
        {
            product = sub_80016A20(other + 136u);
            coefficient = r_s32(other + 84u) / 256;
        }
        damage = (sint32)(product * (uint32)coefficient) / 4096;
        mass = r_u16(object + 12u) >> 2;
        if (damage >= (sint32)mass)
            damage = mass;
        w_u32(other, r_u32(other) | 0x20u);
        sub_8002C958(object, (sint32)(0u - (uint32)damage), contact + 20u, 0u);
        return 0u;
    }
    if (kind == 2u)
    {
        for (i = 0u; i < 3u; ++i)
        {
            mass = r_u16(object + 162u) >> 6;
            component = r_u32(object + 128u + i * 4u);
            other_mass = r_u16(other + 162u) >> 6;
            other_component = r_u32(other + 128u + i * 4u);
            velocity[i] = (sint32)(component * mass - other_component * other_mass);
        }
        impact = (sint32)(v8_native_17240(velocity, contact + 32u) >> 13);
        if (impact < 0)
        {
            transfer = collision_divide(impact, r_u16(object + 162u) >> 6);
            rotate_contact_normal(object + 16u, contact + 32u, 0, impulse);
            scale = (sint32)(0u - (r_u32(contact + 48u) * 2u + (uint32)transfer));
            for (i = 0u; i < 3u; ++i)
                impulse[i] = (sint32)((sint64)impulse[i] * scale >> 12);
            v8_native_17594(object, impulse, contact + 20u);
            damage = transfer / 8192;
            if (damage < -8)
            {
                sub_8002C958(object, damage, contact + 20u, 1u);
                player_kind = r_s16(object + 6u);
                if (player_kind < 0)
                    sub_80012028(~(uint32)player_kind, 10u, 192u, 0u, 64u);
            }
            sub_80043408(object + 16u, contact + 20u, contact + 20u);
            sub_800435C0(other + 16u, contact + 20u, contact + 20u);
            transfer = collision_divide(impact, r_u16(other + 162u) >> 6);
            rotate_contact_normal(other + 16u, contact + 32u, 0, impulse);
            scale = (sint32)(r_u32(contact + 48u) * 2u + (uint32)transfer);
            for (i = 0u; i < 3u; ++i)
                impulse[i] = (sint32)((sint64)impulse[i] * scale >> 12);
            v8_native_17594(other, impulse, contact + 20u);
            damage = transfer / 8192;
            if (damage < -8)
            {
                sub_8002C958(other, damage, contact + 20u, 1u);
                player_kind = r_s16(other + 6u);
                if (player_kind < 0)
                    sub_80012028(~(uint32)player_kind, 10u, 192u, 0u, 64u);
            }
            if ((r_u32(object) & 0x8000u) == 0u && r_s32(object + 140u) >= 458)
            {
                voice = sub_8004410C();
                sub_8004483C(voice, r_u32(0x800658FCu), 30u, other + 72u);
            }
        }
        w_u32(object, r_u32(object) | 0x18000u);
        return 1u;
    }
    if ((r_u32(object + 116u) == other || r_u32(object + 120u) == other) && r_s16(contact + 34u) < -2048)
        return 0u;
    impact = (sint32)(sub_80017240(object + 128u, contact + 32u) >> 13);
    if (impact >= 0)
        return 0u;
    transfer = (sint32)(0u - (uint32)impact) / 16384;
    transfer = (sint32)((uint32)transfer * r_u16(object + 162u)) / 4096;
    callback = r_u32(other + 100u);
    if (callback != 0u && v8_native_terrain_call3(callback, other, 8u, (uint32)transfer) != 0u)
        return 0u;
    rotate_contact_normal(object + 16u, contact + 32u, 0, impulse);
    scale = (sint32)(0u - (r_u32(contact + 48u) + (uint32)impact));
    for (i = 0u; i < 3u; ++i)
        impulse[i] = (sint32)((sint64)impulse[i] * scale >> 12);
    v8_native_17594(object, impulse, contact + 20u);
    if ((r_u32(object) & 0x8000u) == 0u)
    {
        damage = -(sint32)r_u16(other + 12u);
        if (damage < impact / 16384)
            damage = impact / 16384;
        sub_8002C958(object, damage, contact + 20u, 0u);
        player_kind = r_s16(object + 6u);
        if (player_kind < 0)
            sub_80012068(~(uint32)player_kind, 255u, 0u, 64u);
        if (r_s32(object + 140u) >= 458)
        {
            sample = r_u16(other + 6u) >> 4;
            if (sample >= 11u)
                sample = 11u;
            sample = r_u8(0x8001057Cu + sample);
            if (sample != 255u)
            {
                voice = sub_8004410C();
                sub_8004483C(voice, r_u32(0x800658FCu), sample, other + 36u);
            }
        }
    }
    w_u32(object, r_u32(object) | 0x18000u);
    return 0u;
}

uint32 v8_native_1ECC4(uint32 first, uint32 second, const uint32 *matrix)
{
    uint32 child = r_u32(second + 56u), child_matrix[8], result;
    MATRIX composed;
    FUNCTION_MARKER(0x8001ECC4u, "SLUS_005.10");
    while (child != 0u)
    {
        if (r_u32(child + 92u) != 0u && (r_u32(child) & 0x20u) == 0u)
        {
            uint32 first_matrix[8];
            collision_read_matrix(child + 16u, child_matrix);
            CompMatrixLV((MATRIX *)matrix, (MATRIX *)child_matrix, &composed);
            collision_read_matrix(first + 16u, first_matrix);
            result = v8_native_1E9A0(first, child, first_matrix, (const uint32 *)&composed);
            if (result != 0u)
                return result;
            if ((r_u32(child) & 0x800u) != 0u)
            {
                result = v8_native_1ECC4(first, child, (const uint32 *)&composed);
                if (result != 0u)
                    return result;
            }
        }
        else if ((r_u32(child) & 0x800u) != 0u)
        {
            collision_read_matrix(child + 16u, child_matrix);
            CompMatrixLV((MATRIX *)matrix, (MATRIX *)child_matrix, &composed);
            result = v8_native_1ECC4(first, child, (const uint32 *)&composed);
            if (result != 0u)
                return result;
        }
        child = r_u32(child + 52u);
    }
    return 0u;
}

uint32 sub_8001EDB4(uint32 first, uint32 second, uint32 caller_sp)
{
    sint32 radius, distance;
    uint32 i, contact = 0, result, fields[4];
    const uint32 *first_matrix, *second_matrix;
    uint32 first_value, second_value;
    sint32 first_id, second_id;
    FUNCTION_MARKER(0x8001EDB4, "SLUS_005.10");
    first_id = r_s16(first + 6);
    second_id = r_s16(second + 6);
    if (first_id == second_id)
        return 0;
    first_value = r_u32(first + 84);
    second_value = r_u32(second + 84);
    radius = (sint32)(first_value + second_value);
    for (i = 0; i < 3; ++i)
    {
        first_value = r_u32(first + 36 + 4 * i);
        second_value = r_u32(second + 36 + 4 * i);
        distance = (sint32)(first_value - second_value);
        if (distance < 0)
            distance = (sint32)(0 - (uint32)distance);
        if (distance >= radius)
            return 0;
    }
    if ((r_u32(second) & 0x40) != 0)
        w_u32(first + (r_u32(first + 116) != 0 ? 120 : 116), second);
    if ((r_u32(second) & 0x800) != 0)
    {
        second_matrix = psx_addr(second + 16, 32);
        contact = v8_native_1ECC4(first, second, second_matrix);
    }
    if (contact == 0)
    {
        first_matrix = psx_addr(first + 16, 32);
        second_matrix = psx_addr(second + 16, 32);
        contact = v8_native_1E9A0(first, second, first_matrix, second_matrix);
    }
    if (contact == 0)
        return 0;
    w_u32(contact, second);
    result = sub_8001E120(first, 3, contact, 0x8001EEF8, caller_sp - 0x20);
    if (result != 0 && result != 0xFFFFFFFF)
        return result >> 31;
    for (i = 0; i < 4; ++i)
        fields[i] = r_u32(contact + 4 + i * 4);
    w_u32(contact, first);
    w_u32(contact + 4, fields[1]);
    w_u32(contact + 8, fields[0]);
    w_u32(contact + 12, fields[3]);
    w_u32(contact + 16, fields[2]);
    result >>= 31;
    if ((sint32)sub_8001E120(second, 3, contact, 0x8001EF44, caller_sp - 0x20) < 0)
        result |= 2;
    return result;
}

uint32 sub_80020F14(uint32 tree, uint32 object, uint32 caller_sp)
{
    uint32 kind = r_u32(tree), node, next, other, coordinate, radius;
    uint32 frame_sp = caller_sp - 0x20;
    uint32 position, plane;
    FUNCTION_MARKER(0x80020F14, "SLUS_005.10");
    if (kind == 0)
    {
        node = r_u32(tree + 4);
        next = r_u32(node);
        while (next != 0)
        {
            other = r_u32(node + 8);
            if ((r_u32(other) & 0x20) == 0 && sub_8001EDB4(object, other, frame_sp) != 0)
                return 0;
            node = next;
            next = r_u32(next);
        }
        return 1;
    }
    if (kind != 1 && kind != 2)
        return 2;
    coordinate = kind == 1 ? 36 : 44;
    position = r_u32(object + coordinate);
    radius = r_u32(object + 84);
    plane = r_u32(tree + 4);
    if ((sint32)(position - radius) < (sint32)plane && sub_80020F14(r_u32(tree + 8), object, frame_sp) == 0)
        return 0;
    position = r_u32(object + coordinate);
    radius = r_u32(object + 84);
    plane = r_u32(tree + 4);
    if ((sint32)plane < (sint32)(position + radius) && sub_80020F14(r_u32(tree + 12), object, frame_sp) == 0)
        return 0;
    return 1;
}

void sub_8002169C(void)
{
    uint32 node = r_u32(0x80065A18), next = r_u32(node), object, candidate, following, other;
    uint32 flags;
    FUNCTION_MARKER(0x8002169C, "SLUS_005.10");
    while (next != 0)
    {
        object = r_u32(node + 8);
        if ((r_u32(object) & 0x20) == 0)
        {
            w_u32(object + 120, 0);
            w_u32(object + 116, 0);
            candidate = next;
            following = r_u32(candidate);
            while (following != 0)
            {
                other = r_u32(candidate + 8);
                flags = r_u32(other);
                if ((flags & 0x20) == 0 && (flags & r_u32(object) & 0x200) == 0 && sub_8001EDB4(object, other, 0x1F8003C0) != 0)
                    return;
                candidate = following;
                following = r_u32(following);
            }
            if ((r_u32(object) & 0x100) == 0)
                (void)sub_80020F14(r_u32(0x80065A00), object, 0x1F8003C0);
        }
        node = next;
        next = r_u32(next);
    }
}

void sub_80021678(void)
{
    uint32 restored_ra, restored_sp;
    FUNCTION_MARKER(0x80021678, "SLUS_005.10");
    /* The sole original call is 142FC in the fixed startup frame chain */
    w_u32(0x1F8003F0, 0x80014304);
    w_u32(0x1F8003F4, 0x801FFEE8);
    sub_8002169C();
    restored_ra = r_u32(0x1F8003F0);
    restored_sp = r_u32(0x1F8003F4);
    if (restored_ra != 0x80014304 || restored_sp != 0x801FFEE8)
    {
        V8_DEBUG_FPRINTF(stderr, "Unresolved collision return RA=%08X SP=%08X\n", restored_ra, restored_sp);
        abort();
    }
}

uint32 sub_8003FC50(uint32 object);
uint32 sub_8002BD84(uint32 object);
uint32 sub_8002BE84(uint32 object);

static uint32 apply_vehicle_damage(uint32 object, sint32 damage, uint32 point, uint32 mode, const sint32 *host_point)
{
    uint32 shape, index, health, part, part_health, before, after;
    sint32 remaining, multiplier, upper, z;
    shape = r_u32(object + 92) + 4;
    upper = r_s32(shape + 20);
    z = host_point != NULL ? host_point[2] : r_s32(point + 8);
    if (upper / 2 < z)
        index = 0;
    else
        index = z < r_s32(shape + 8) / 2 ? 2 : 1;
    health = r_u16(object + 12);
    if (damage >= 0 || health == 0)
        return 0;
    if ((r_u32(0x80065908) & 8) != 0 && r_s16(object + 6) < 0)
        return 0;
    remaining = health + (uint32)damage;
    if (r_u8(object + 208) == 12)
    {
        if (remaining > 0 || mode == 0)
        {
            w_u16(object + 12, remaining > 0 ? remaining : 1);
            return 0;
        }
    }
    else
    {
        if (r_u32(object + 236 + index * 4) == 0)
            return 0;
        for (;;)
        {
            part = r_u32(object + 236 + index * 4);
            part_health = r_u16(part + 12);
            multiplier = r_s8(part + 8);
            before = part_health * (uint32)multiplier + (health >> 1);
            remaining = part_health + (uint32)damage;
            after = (uint32)remaining * (uint32)multiplier + (health >> 1);
            if ((sint32)before / (sint32)health != (sint32)after / (sint32)health)
                sub_8003FC50(part);
            if (remaining >= 0)
            {
                w_u16(part + 12, remaining);
                return 0;
            }
            w_u16(part + 12, 0);
            damage = remaining;
            index = index == 1 ? (r_u16(r_u32(object + 236) + 12) == 0 ? 2 : 0) : 1;
            if (r_u16(r_u32(object + 236) + 12) == 0 && r_u16(r_u32(object + 240) + 12) == 0 && r_u16(r_u32(object + 244) + 12) == 0)
            {
                if (mode == 0)
                    return 0;
                break;
            }
            if (r_u32(object + 236 + index * 4) == 0)
                return 0;
        }
    }
    if (remaining < -20)
    {
        sub_8002BD84(object);
        return 1;
    }
    sub_8002BE84(object);
    return 0;
}

uint32 sub_8002C6FC(uint32 object, sint32 damage, uint32 point, uint32 mode)
{
    FUNCTION_MARKER(0x8002C6FC, "SLUS_005.10");
    return apply_vehicle_damage(object, damage, point, mode, NULL);
}

uint32 sub_8002C958(uint32 object, sint32 damage, uint32 point, uint32 mode)
{
    FUNCTION_MARKER(0x8002C958u, "SLUS_005.10");
    if (r_u16(object + 286u) == 0u)
        return sub_8002C6FC(object, damage, point, mode);
    sub_8002C018(object);
    return 0u;
}

uint32 apply_vehicle_damage_at_host_point(uint32 object, sint32 damage, const sint32 *point, uint32 mode)
{
    if (r_u16(object + 286) == 0)
        return apply_vehicle_damage(object, damage, 0, mode, point);
    sub_8002C018(object);
    return 0;
}

void v8_native_collision_height_rotate(const uint8 *bytes, sint32 *vector, uint32 transpose)
{
    uint32 matrix[5], i;
    for (i = 0; i < 5; ++i)
        memcpy(&matrix[i], bytes + 4 * i, sizeof(matrix[i]));
    if (transpose != 0)
    {
        xport_gte_write_control(0, (matrix[0] & 0xFFFF) | (matrix[1] & 0xFFFF0000));
        xport_gte_write_control(3, (matrix[1] & 0xFFFF) | (matrix[2] & 0xFFFF0000));
        xport_gte_write_control(1, (matrix[0] & 0xFFFF0000) | (matrix[3] & 0xFFFF));
        xport_gte_write_control(2, (matrix[3] & 0xFFFF0000) | (matrix[2] & 0xFFFF));
        xport_gte_write_control(4, matrix[4]);
    }
    else
    {
        for (i = 0; i < 5; ++i)
            xport_gte_write_control(i, matrix[i]);
    }
    collision_transform_long(vector);
}

uint32 sub_8001F51C(uint32 object, uint32 height, const sint32 *point, sint16 *normal)
{
    uint32 result;
    FUNCTION_MARKER(0x8001F51C, "SLUS_005.10");
    if ((r_u32(object) & 0x800) != 0)
    {
        result = v8_native_1F3AC(object, object + 16, NULL, height, point, normal);
        if (result != 0)
            return result;
    }
    return v8_native_1EF74(r_u32(object + 92), object + 16, NULL, height, point, normal);
}
