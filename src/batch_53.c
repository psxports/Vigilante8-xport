#include "batch.h"

uint32 sub_80017324(uint32 object)
{
    uint32 matrix, translation;
    sint32 angle_x, angle_y, angle_z, velocity_x, velocity_y, velocity_z;
    MATRIX *native_matrix;
    FUNCTION_MARKER(0x80017324, "SLUS_005.10");
    matrix = object + 16;
    angle_x = r_s32(object + 144);
    angle_y = r_s32(object + 148);
    angle_z = r_s32(object + 152);
    sub_800439B8(matrix, angle_x / 128, angle_y / 128, angle_z / 128);
    velocity_x = r_s32(object + 128);
    translation = r_u32(object + 36);
    velocity_y = r_s32(object + 132);
    w_u32(object + 36, translation + velocity_x / 128);
    translation = r_u32(object + 40);
    velocity_z = r_s32(object + 136);
    w_u32(object + 40, translation + velocity_y / 128);
    translation = r_u32(object + 44);
    w_u32(object + 44, translation + velocity_z / 128);
    native_matrix = (MATRIX *)psx_addr(matrix, sizeof(MATRIX));
    return MatrixNormal(native_matrix, native_matrix);
}
