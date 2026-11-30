#include "batch.h"
#include <stddef.h>
#include <string.h>

uint32 sub_8002ACCC(void)
{
    uint32 index, carrier;
    FUNCTION_MARKER(0x8002ACCC, "SLUS_005.10");
    carrier = sub_8001BDDC(r_u32(0x80065BB4), 0);
    w_u32(0x80065BB4, 0);
    for (index = 0; index < 4; ++index) {
        sub_8001BDDC(r_u32(0x80065B70 + index * 4), carrier);
        carrier = index < 3;
    }
    return sub_800190D8(r_u32(0x80065B80));
}

uint32 sub_8002B8D0(uint32 player)
{
    SVECTOR angles;
    MATRIX matrix;
    uint32 model, ordering_table;
    FUNCTION_MARKER(0x8002B8D0, "SLUS_005.10");
    model = r_u32(0x80065BB4);
    if (model == 0)
        return model;
    angles.vx = -136;
    angles.vy = 0;
    angles.vz = (sint16)(r_s16(player + 164) * 2);
    angles.pad = 0;
    memset((uint8 *)&matrix + sizeof(matrix.m), 0, offsetof(MATRIX, t) - sizeof(matrix.m));
    RotMatrixYXZ(&angles, &matrix);
    model = r_u32(0x80065BB4);
    ordering_table = r_u32(0x80065910);
    matrix.t[0] = -1792;
    matrix.t[1] = 6144;
    matrix.t[2] = 8192;
    return v8_native_1BE5C(model, &matrix, ordering_table);
}

uint32 sub_8002B940(uint32 object)
{
    sint32 kind;
    uint32 character;
    FUNCTION_MARKER(0x8002B940, "SLUS_005.10");
    kind = r_s16(object + 6);
    if (kind == -1)
        return 0x80065704;
    if (kind == -2)
        return 0x800656F8;
    character = r_u8(object + 208);
    return r_u32(0x800567EC + (character << 3) + 4);
}

uint32 sub_8002BFB8(uint32 object, uint32 mode)
{
    uint32 parent, flags;
    FUNCTION_MARKER(0x8002BFB8, "SLUS_005.10");
    if (mode != 5)
        return 0;
    parent = sub_8001D5A0(object);
    flags = r_u32(parent);
    w_u32(parent, flags & 0xFFFDFFFF);
    sub_8001D564(object);
    sub_800204DC(object);
    return 0xFFFFFFFF;
}
