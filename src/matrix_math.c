#include <string.h>
#include <stdlib.h>

#include "matrix_math.h"
#include "xport_trace.h"

void matrix_rotate_long(const MATRIX *matrix, const sint32 *input, sint32 *output)
{
    FUNCTION_MARKER(0x80043358u, "SLUS_005.10");
    uint32 words[5];
    uint32 x, y, z, high_x, high_y, high_z;
    memcpy(words, matrix, sizeof(words));
    xport_gte_write_control(0, words[0]);
    xport_gte_write_control(1, words[1]);
    xport_gte_write_control(2, words[2]);
    xport_gte_write_control(3, words[3]);
    xport_gte_write_control(4, words[4]);
    x = input[0];
    y = input[1];
    z = input[2];
    xport_gte_write_data(9, (sint32)x >> 15);
    xport_gte_write_data(10, (sint32)y >> 15);
    xport_gte_write_data(11, (sint32)z >> 15);
    x &= 0x7FFF;
    y &= 0x7FFF;
    xport_gte_execute(0x41E012);
    z &= 0x7FFF;
    high_x = xport_gte_read_data(25);
    high_y = xport_gte_read_data(26);
    high_z = xport_gte_read_data(27);
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    high_x <<= 3;
    high_y <<= 3;
    xport_gte_mvmva(0x49E012);
    high_z <<= 3;
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    x += high_x;
    y += high_y;
    z += high_z;
    output[0] = x;
    output[1] = y;
    output[2] = z;
}

void matrix_transform_long(const MATRIX *matrix, const sint32 *input_vector, sint32 *dst)
{
    FUNCTION_MARKER(0x80043408u, "SLUS_005.10");
    uint32 rotation[5];
    uint32 translation[3];
    uint32 input[3];
    uint32 high[3];
    uint32 low[3];
    uint32 i;

    memcpy(rotation, matrix, sizeof(rotation));
    for (i = 0; i < 5; ++i)
        xport_gte_write_control(i, rotation[i]);
    for (i = 0; i < 3; ++i)
        input[i] = input_vector[i];
    for (i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, (sint32)input[i] >> 15);
    xport_gte_execute(0x0041E012);
    for (i = 0; i < 3; ++i)
        translation[i] = matrix->t[i];
    for (i = 0; i < 3; ++i)
        xport_gte_write_control(5 + i, translation[i]);
    for (i = 0; i < 3; ++i)
        high[i] = xport_gte_read_data(25 + i);
    for (i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, input[i] & 0x7FFF);
    xport_gte_execute(0x00498012);
    for (i = 0; i < 3; ++i)
        low[i] = xport_gte_read_data(25 + i);
    for (i = 0; i < 3; ++i)
        dst[i] = low[i] + (high[i] << 3);
}

uint32 matrix_load_transpose(const MATRIX *matrix)
{
    uint32 matrix_word0, matrix_word1, matrix_word2, matrix_word3, last, result;
    FUNCTION_MARKER(0x8004366Cu, "SLUS_005.10");
    memcpy(&matrix_word0, (const uint8 *)matrix + 0u, sizeof(matrix_word0));
    memcpy(&matrix_word1, (const uint8 *)matrix + 4u, sizeof(matrix_word1));
    memcpy(&matrix_word2, (const uint8 *)matrix + 8u, sizeof(matrix_word2));
    xport_gte_write_control(0u, (matrix_word0 & 0xFFFFu) | (matrix_word1 & 0xFFFF0000u));
    memcpy(&matrix_word3, (const uint8 *)matrix + 12u, sizeof(matrix_word3));
    xport_gte_write_control(3u, (matrix_word1 & 0xFFFFu) | (matrix_word2 & 0xFFFF0000u));
    result = (matrix_word0 & 0xFFFF0000u) | (matrix_word3 & 0xFFFFu);
    matrix_word3 = (matrix_word3 & 0xFFFF0000u) | (matrix_word2 & 0xFFFFu);
    memcpy(&last, (const uint8 *)matrix + 16u, sizeof(last));
    xport_gte_write_control(1u, result);
    xport_gte_write_control(2u, matrix_word3);
    xport_gte_write_control(4u, last);
    return result;
}

static void inverse_transform_vector(const MATRIX *matrix, const sint32 *input, sint32 *output, uint32 subtract_translation)
{
    uint32 vals[3], translation[3], difference, high[3], low[3], i;
    matrix_load_transpose(matrix);
    for (i = 0u; i < 3u; ++i)
        vals[i] = input[i];
    if (subtract_translation != 0)
    {
        for (i = 0; i < 3; ++i)
            translation[i] = matrix->t[i];
        for (i = 0; i < 3; ++i)
        {
            difference = vals[i] - translation[i];
            if (((vals[i] ^ translation[i]) & (vals[i] ^ difference) & 0x80000000) != 0)
                xport_mips_overflow_exception(0x800435E4 + 4 * i);
            vals[i] = difference;
        }
    }
    for (i = 0u; i < 3u; ++i)
        xport_gte_write_data(9u + i, ((sint32)vals[i] >> 15));
    xport_gte_execute(0x0041E012u);
    for (i = 0u; i < 3u; ++i)
        high[i] = xport_gte_read_data(25u + i);
    for (i = 0u; i < 3u; ++i)
        xport_gte_write_data(9u + i, vals[i] & 0x7FFFu);
    xport_gte_execute(0x0049E012u);
    for (i = 0u; i < 3u; ++i)
        low[i] = xport_gte_read_data(25u + i);
    for (i = 0u; i < 3u; ++i)
    {
        output[i] = (low[i] + (high[i] << 3));
    }
}

void matrix_inverse_rotate_long(const MATRIX *matrix, const sint32 *input, sint32 *output)
{
    FUNCTION_MARKER(0x8004352Cu, "SLUS_005.10");
    inverse_transform_vector(matrix, input, output, 0u);
}

void matrix_inverse_transform_long(const MATRIX *matrix, const sint32 *input, sint32 *output)
{
    FUNCTION_MARKER(0x800435C0u, "SLUS_005.10");
    inverse_transform_vector(matrix, input, output, 1u);
}

MATRIX *matrix_inverse(const MATRIX *src, MATRIX *dst)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x80016DFCu, "SLUS_005.10");
    TransposeMatrix((MATRIX *)src, dst);
    matrix_rotate_long(dst, src->t, dst->t);
    x = dst->t[0];
    y = dst->t[1];
    z = dst->t[2];
    dst->t[0] = (-x);
    dst->t[1] = (-y);
    dst->t[2] = (-z);
    return dst;
}

void matrix_remove_yaw(MATRIX *matrix)
{
    uint32 scaled_x;
    uint32 x, z, root, reciprocal, matrix_component, scaled_z, nx, nz, a, b, result;
    FUNCTION_MARKER(0x80016E64u, "SLUS_005.10");
    x = (matrix->m[0][0]);
    z = (matrix->m[2][0]);
    root = SquareRoot0((x * x + z * z));
    reciprocal = root == 0u ? 0xFFFFFFFFu : (uint32)((sint64)0x1000000 / (sint32)root);
    x = (matrix->m[0][0]);
    scaled_x = x * reciprocal;
    if ((sint32)scaled_x < 0)
        scaled_x += 4095u;
    z = (matrix->m[2][0]);
    scaled_z = z * reciprocal;
    nx = ((sint32)scaled_x >> 12);
    if ((sint32)scaled_z < 0)
        scaled_z += 4095u;
    matrix->m[2][2] = (sint16)root;
    a = (matrix->m[1][0]);
    b = (matrix->m[1][2]);
    nz = ((sint32)scaled_z >> 12);
    result = nx * a - nz * b;
    matrix->m[2][0] = 0;
    if ((sint32)result < 0)
        result += 4095u;
    b = (matrix->m[1][2]);
    matrix_component = ((sint32)result >> 12);
    result = nz * a + nx * b;
    matrix->m[1][0] = (sint16)matrix_component;
    if ((sint32)result < 0)
        result += 4095u;
    x = (matrix->m[0][0]);
    z = (matrix->m[0][2]);
    matrix_component = ((sint32)result >> 12);
    result = nx * x - nz * z;
    matrix->m[1][2] = (sint16)matrix_component;
    if ((sint32)result < 0)
        result += 4095u;
    matrix->m[0][0] = (sint16)((uint32)((sint32)result >> 12));
    matrix->m[0][2] = 0;
}

sint32 matrix_get_pitch(const MATRIX *matrix)
{
    FUNCTION_MARKER(0x80016C54, "SLUS_005.10");
    return (sint16) - (uint32)ratan2(matrix->m[1][2], matrix->m[2][2]);
}

sint32 matrix_get_yaw(const MATRIX *matrix)
{
    FUNCTION_MARKER(0x80016C88, "SLUS_005.10");
    return (sint16)ratan2(matrix->m[0][2], matrix->m[2][2]);
}

sint32 matrix_get_roll(const MATRIX *matrix)
{
    FUNCTION_MARKER(0x80016CB8, "SLUS_005.10");
    return (sint16) - (uint32)ratan2(matrix->m[1][0], matrix->m[0][0]);
}

void matrix_load(const MATRIX *matrix)
{
    FUNCTION_MARKER(0x80043974, "SLUS_005.10");
    SetRotMatrix((MATRIX *)matrix);
    SetTransMatrix((MATRIX *)matrix);
}

void matrix_set_identity(MATRIX *matrix)
{
    FUNCTION_MARKER(0x80016DA8u, "SLUS_005.10");
    memcpy(matrix, psx_identity_rotation_words, sizeof(psx_identity_rotation_words));
    memcpy(matrix->t, psx_identity_matrix.t, sizeof(matrix->t));
}

void matrix_scale(MATRIX *matrix, const SVECTOR *scale)
{
    VECTOR factors;
    sint32 last;
    sint16 padding;
    FUNCTION_MARKER(0x80043864, "SLUS_005.10");
    factors.vx = scale->vx;
    factors.vy = scale->vy;
    factors.vz = scale->vz;
    factors.pad = 0;
    last = matrix->m[2][2] * factors.vz;
    ScaleMatrix(matrix, &factors);
    /* the original final word also writes the matrix padding */
    padding = last >> 28;
    memcpy((uint8 *)matrix + 18, &padding, sizeof(padding));
}

uint32 matrix_inverse_rotate_n(const MATRIX *matrix, const SVECTOR *n, sint32 *output)
{
    FUNCTION_MARKER(0x800434D0u, "SLUS_005.10");
    uint32 result, idx, val;
    xport_gte_write_data(0, (uint16)n->vx | ((uint32)(uint16)n->vy << 16));
    xport_gte_write_data(1, (uint16)n->vz);
    result = matrix_load_transpose(matrix);
    xport_gte_execute(0x486012);
    for (idx = 0; idx < 3; ++idx)
    {
        val = xport_gte_read_data(9 + idx);
        output[idx] = val;
    }
    return result;
}

MATRIX *matrix_apply_small_rotation(MATRIX *output, MATRIX *src, const SVECTOR *rotation)
{
    MATRIX delta;
    uint32 angle;
    FUNCTION_MARKER(0x800172B4, "SLUS_005.10");
    memset(&delta, 0, sizeof(delta));
    delta.m[2][2] = 4096;
    delta.m[1][1] = 4096;
    delta.m[0][0] = 4096;
    angle = (uint16)rotation->vx;
    delta.m[2][1] = angle;
    delta.m[1][2] = -angle;
    angle = (uint16)rotation->vy;
    delta.m[0][2] = angle;
    delta.m[2][0] = -angle;
    angle = (uint16)rotation->vz;
    delta.m[1][0] = angle;
    delta.m[0][1] = -angle;
    MulMatrix0(&delta, src, output);
    return output;
}

sint32 *matrix_rotate_loaded_long(const sint32 *src, sint32 *dst)
{
    FUNCTION_MARKER(0x80043248, "SLUS_005.10");
    uint32 input[3];
    uint32 high[3];
    uint32 low[3];
    uint32 i;
    for (i = 0; i < 3; ++i)
        input[i] = src[i];
    for (i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, (sint32)input[i] >> 15);
    xport_gte_execute(0x41E012);
    for (i = 0; i < 3; ++i)
        high[i] = xport_gte_read_data(25 + i);
    for (i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, input[i] & 0x7FFF);
    xport_gte_execute(0x49E012);
    for (i = 0; i < 3; ++i)
        low[i] = xport_gte_read_data(25 + i);
    for (i = 0; i < 3; ++i)
        dst[i] = low[i] + (high[i] << 3);
    return dst;
}

MATRIX *matrix_from_n(MATRIX *output, const sint16 *n)
{
    VECTOR right, up;
    sint32 x, y, z;
    FUNCTION_MARKER(0x80016FA8, "SLUS_005.10");
    x = n[0];
    right.vx = -x;
    y = n[1];
    right.vy = -y;
    z = n[2];
    right.vz = -z;
    y = n[1];
    up.vx = -y;
    x = n[0];
    up.vz = 0;
    up.vy = x;
    VectorNormal(&up, &up);
    VectorNormal(&right, &right);
    xport_gte_write_control(0, up.vx);
    xport_gte_write_control(2, up.vy);
    xport_gte_write_control(4, up.vz);
    xport_gte_write_data(11, right.vz);
    xport_gte_write_data(9, right.vx);
    xport_gte_write_data(10, right.vy);
    xport_gte_execute(0x178000C);
    output->m[0][0] = up.vx;
    output->m[1][0] = up.vy;
    output->m[2][0] = up.vz;
    output->m[0][1] = right.vx;
    output->m[1][1] = right.vy;
    output->m[2][1] = right.vz;
    output->m[0][2] = xport_gte_read_data(25);
    output->m[1][2] = xport_gte_read_data(26);
    output->m[2][2] = xport_gte_read_data(27);
    return output;
}
