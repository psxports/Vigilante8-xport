#include "batch.h"
#include <string.h>

static sint32 matrix_roll(sint32 y, sint32 x)
{
    sint32 angle = ratan2(y, x);
    return (sint16)(0 - (uint32)angle);
}

uint64 sub_80016C34(uint32 vector)
{
    FUNCTION_MARKER(0x80016C34, "SLUS_005.10");
    return sub_800171D4(vector, vector);
}

sint32 sub_80016CB8(uint32 matrix)
{
    sint32 y, x;
    FUNCTION_MARKER(0x80016CB8, "SLUS_005.10");
    y = r_s16(matrix + 6);
    x = r_s16(matrix);
    return matrix_roll(y, x);
}

sint32 v8_native_16CB8_host(const MATRIX *matrix)
{
    return matrix_roll(matrix->m[1][0], matrix->m[0][0]);
}

uint32 sub_80016CEC(uint32 source, uint32 output)
{
    MATRIX matrix;
    uint32 words[8], i;
    sint32 angle;
    FUNCTION_MARKER(0x80016CEC, "SLUS_005.10");
    for (i = 0; i < 8; ++i)
        words[i] = r_u32(source + i * 4);
    memcpy(&matrix, words, sizeof(matrix));
    angle = v8_native_16C88_host(&matrix);
    w_u16(output + 2, angle);
    RotMatrixY(-angle, &matrix);
    angle = v8_native_16C54_host(&matrix);
    w_u16(output, angle);
    RotMatrixX(-angle, &matrix);
    angle = v8_native_16CB8_host(&matrix);
    w_u16(output + 4, angle);
    return output;
}

static uint32 build_direction_matrix(uint32 output, uint32 source, const sint16 *normal)
{
    VECTOR right, up;
    sint32 x, y, z;
    x = normal ? normal[0] : r_s16(source);
    right.vx = -x;
    y = normal ? normal[1] : r_s16(source + 2);
    right.vy = -y;
    z = normal ? normal[2] : r_s16(source + 4);
    right.vz = -z;
    y = normal ? normal[1] : r_s16(source + 2);
    up.vx = -y;
    x = normal ? normal[0] : r_s16(source);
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
    w_u16(output, up.vx);
    w_u16(output + 6, up.vy);
    w_u16(output + 12, up.vz);
    w_u16(output + 2, right.vx);
    w_u16(output + 8, right.vy);
    w_u16(output + 14, right.vz);
    w_u16(output + 4, xport_gte_read_data(25));
    w_u16(output + 10, xport_gte_read_data(26));
    w_u16(output + 16, xport_gte_read_data(27));
    return output;
}

uint32 sub_80016FA8(uint32 output, uint32 source)
{
    FUNCTION_MARKER(0x80016FA8, "SLUS_005.10");
    return build_direction_matrix(output, source, NULL);
}

uint32 v8_native_16FA8_host(uint32 output, const sint16 *normal)
{
    return build_direction_matrix(output, 0, normal);
}

uint32 sub_800172B4(uint32 output, uint32 source, uint32 rotation)
{
    MATRIX delta;
    uint32 angle;
    FUNCTION_MARKER(0x800172B4, "SLUS_005.10");
    memset(&delta, 0, sizeof(delta));
    delta.m[2][2] = 4096;
    delta.m[1][1] = 4096;
    delta.m[0][0] = 4096;
    angle = r_u16(rotation);
    delta.m[2][1] = angle;
    delta.m[1][2] = 0 - angle;
    angle = r_u16(rotation + 2);
    delta.m[0][2] = angle;
    delta.m[2][0] = 0 - angle;
    angle = r_u16(rotation + 4);
    delta.m[1][0] = angle;
    delta.m[0][1] = 0 - angle;
    MulMatrix0(&delta, (MATRIX *)psx_addr(source, sizeof(MATRIX)),
        (MATRIX *)psx_addr(output, sizeof(MATRIX)));
    return output;
}
