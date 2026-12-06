#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "game_diagnostics.h"
#include "psx.h"
#include "asset_stream.h"
#include "psx_spu.h"
#include "xport_trace.h"
#include "vehicle.h"
#include "game_text.h"
#include "drive_controls.h"
#include "video_state.h"
#include "resource.h"
#include "ground_model.h"
#include "terrain.h"
#include "xport.h"
#include "psx_gpu.h"
#include "game.h"

uint32 math_sqrt64_approx(uint64 val)
{
    uint32 low = (uint32)val;
    uint32 high = (uint32)(val >> 32);
    uint32 leading, scale, shift, upper_shift, n;
    FUNCTION_MARKER(0x800170C8u, "SLUS_005.10");
    xport_gte_write_data(30u, high);
    leading = xport_gte_read_data(31u);
    if ((high & 0x80000000u) != 0u)
        leading = 0u;
    scale = (35u - leading) >> 1;
    shift = scale << 1;
    upper_shift = shift << 26;
    if ((sint32)upper_shift < 0)
    {
        n = high >> (shift & 31u);
    }
    else
    {
        n = low >> (shift & 31u);
        if (upper_shift != 0u)
            n |= high << ((-shift) & 31u);
    }
    return SquareRoot0(n) << (scale & 31u);
}

uint64 vector_dot(const VECTOR3 *v0, const VECTOR3 *v1)
{
    sint32 left, right;
    uint64 x, y, z;
    FUNCTION_MARKER(0x800171D4u, "SLUS_005.10");
    left = v0->v[0];
    right = v1->v[0];
    x = (left * (sint64)right);
    left = v0->v[1];
    right = v1->v[1];
    y = (left * (sint64)right);
    left = v0->v[2];
    right = v1->v[2];
    z = (left * (sint64)right);
    return x + y + z;
}

uint32 vector_len(const VECTOR3 *vector)
{
    uint64 pair;
    FUNCTION_MARKER(0x80016A20u, "SLUS_005.10");
    pair = vector_dot(vector, vector);
    return math_sqrt64_approx(pair);
}

uint32 vector_distance(const VECTOR3 *v0, const VECTOR3 *v1)
{
    VECTOR3 delta;
    uint32 i, component0, component1;
    FUNCTION_MARKER(0x80016AACu, "SLUS_005.10");
    for (i = 0; i < 3; ++i)
    {
        component0 = v0->v[i];
        component1 = v1->v[i];
        delta.v[i] = (component0 - component1);
    }
    return vector_len(&delta);
}

static sint32 short_dot(sint32 lx, sint32 rx, sint32 ly, sint32 ry, sint32 lz, sint32 rz)
{
    uint32 sum = (lx * rx) + (uint32)(ly * ry);
    return (sum + (lz * rz));
}

sint32 vector_dot_short(const sint16 *left, const sint16 *right)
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

sint16 *vector_normalize_components(const VECTOR3 *vector, sint16 *n)
{
    sint32 shift, divisor, dividend, quotient;
    uint32 len, i;
    FUNCTION_MARKER(0x80016B08u, "SLUS_005.10");
    len = vector_len(vector);
    if (len == 0)
    {
        n[2] = n[1] = n[0] = 0;
        return n;
    }
    xport_gte_write_data(30u, len);
    shift = (sint32)xport_gte_read_data(31u) - 1;
    if ((len & 0x80000000u) != 0u)
    {
        for (i = 0u; i < 3u; ++i)
            n[i] = (sint16)(((sint64)vector->v[i] * 4096) / len);
        return n;
    }
    if (shift > 12)
        shift = 12;
    divisor = (sint32)len >> ((12u - shift) & 31u);
    for (i = 0u; i < 3u; ++i)
    {
        dividend = ((uint32)vector->v[i] << (shift & 31u));
        if (divisor == 0)
            quotient = dividend < 0 ? 1 : -1;
        else if (dividend == (sint32)0x80000000u && divisor == -1)
            quotient = dividend;
        else
            quotient = dividend / divisor;
        n[i] = (sint16)quotient;
    }
    return n;
}

sint16 *vector_dir(sint16 *n, const VECTOR3 *v0, const VECTOR3 *v1)
{
    VECTOR3 vector;
    uint32 i, word0, word1;
    FUNCTION_MARKER(0x80016BD8, "SLUS_005.10");
    for (i = 0; i < 3; ++i)
    {
        word1 = v1->v[i];
        word0 = v0->v[i];
        vector.v[i] = (word1 - word0);
    }
    return vector_normalize_components(&vector, n);
}

static uint32 vector_dot_wrapped(const VECTOR3 *v0, const VECTOR3 *v1)
{
    uint32 x0, x1, y0, y1, z0, z1;
    FUNCTION_MARKER(0x80016860, "SLUS_005.10");
    x0 = v0->v[0];
    x1 = v1->v[0];
    y0 = v0->v[1];
    y1 = v1->v[1];
    z0 = v0->v[2];
    z1 = v1->v[2];
    return x0 * x1 + y0 * y1 + z0 * z1;
}

static sint32 n_component(sint32 component, uint32 len)
{
    sint32 numerator = component * 4096;
    if (len == 0)
        return numerator < 0 ? 1 : -1;
    return numerator / (sint32)len;
}

uint32 vector_len_sq_short_gte(const sint16 *v0)
{
    uint32 x, y, z, sum;
    FUNCTION_MARKER(0x80016988, "SLUS_005.10");
    x = (uint16)v0[0];
    y = (uint16)v0[1];
    z = (uint16)v0[2];
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    xport_gte_execute(0xA00428);
    sum = xport_gte_read_data(25);
    sum += xport_gte_read_data(26);
    return sum + xport_gte_read_data(27);
}

void geometry_set_proj(uint32 proj)
{
    FUNCTION_MARKER(0x8004D544u, "SLUS_005.10");
    gte_write_h((uint16)proj);
    return;
}

static uint32 negate_checked(uint32 val, uint32 pc)
{
    if (val == 0x80000000u)
        xport_mips_overflow_exception(pc);
    return -val;
}

void matrix_rotate_axes(MATRIX *matrix, uint32 x, uint32 y, uint32 z)
{
    uint32 a, b, c, d, e, ir_x, ir_y, ir_z, negative_z;
    uint32 rotation[5];
    FUNCTION_MARKER(0x800439B8u, "SLUS_005.10");
    memcpy(rotation, matrix->m, sizeof(rotation));
    a = rotation[0];
    b = rotation[1];
    c = rotation[2];
    d = rotation[3];
    e = rotation[4];
    xport_gte_write_control(0u, a);
    xport_gte_write_control(1u, b);
    xport_gte_write_control(2u, c);
    xport_gte_write_control(3u, d);
    xport_gte_write_control(4u, e);
    xport_gte_write_data(9u, 4096u);
    xport_gte_write_data(10u, z);
    xport_gte_write_data(11u, negate_checked(y, 0x800439ECu));
    negative_z = negate_checked(z, 0x800439F4u);
    xport_gte_mvmva(0x49E012u);
    ir_x = xport_gte_read_data(9u);
    ir_y = xport_gte_read_data(10u);
    ir_z = xport_gte_read_data(11u);
    xport_gte_write_data(9u, negative_z);
    xport_gte_write_data(10u, 4096u);
    xport_gte_write_data(11u, x);
    xport_gte_mvmva(0x49E012u);
    matrix->m[0][0] = ir_x;
    matrix->m[1][0] = ir_y;
    matrix->m[2][0] = ir_z;
    a = negate_checked(x, 0x80043A28u);
    ir_x = xport_gte_read_data(9u);
    ir_y = xport_gte_read_data(10u);
    ir_z = xport_gte_read_data(11u);
    xport_gte_write_data(9u, y);
    xport_gte_write_data(10u, a);
    xport_gte_write_data(11u, 4096u);
    xport_gte_mvmva(0x49E012u);
    matrix->m[0][1] = ir_x;
    matrix->m[1][1] = ir_y;
    matrix->m[2][1] = ir_z;
    ir_x = xport_gte_read_data(9u);
    ir_y = xport_gte_read_data(10u);
    ir_z = xport_gte_read_data(11u);
    matrix->m[0][2] = ir_x;
    matrix->m[1][2] = ir_y;
    matrix->m[2][2] = ir_z;
}

void geometry_set_offset(uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x8004D524u, "SLUS_005.10");
    SetGeomOffset(((sint16)(uint16)x), ((sint16)(uint16)y));
}

static SVECTOR *rotate_short_dir_result(SVECTOR *dst)
{
    sint16 x, y, z;
    xport_gte_execute(0x486012);
    x = (sint16)xport_gte_read_data(9);
    y = (sint16)xport_gte_read_data(10);
    z = (sint16)xport_gte_read_data(11);
    dst->vx = x;
    dst->vy = y;
    dst->vz = z;
    return dst;
}

SVECTOR *matrix_rotate_short_dir(const SVECTOR *src, SVECTOR *dst)
{
    FUNCTION_MARKER(0x8004316C, "SLUS_005.10");
    xport_gte_write_data(0, (uint16)src->vx | ((uint32)(uint16)src->vy << 16));
    xport_gte_write_data(1, (uint16)src->vz);
    return rotate_short_dir_result(dst);
}

static sint64 dot_short_n(sint32 x, sint32 y, sint32 z, sint16 nx, sint16 ny, sint16 nz)
{
    return (sint64)x * nx + (sint64)y * ny + (sint64)z * nz;
}

sint64 vector_dot_n(const sint32 *vector, const SVECTOR *n)
{
    FUNCTION_MARKER(0x80017240u, "SLUS_005.10");
    return dot_short_n(vector[0], vector[1], vector[2], n->vx, n->vy, n->vz);
}
