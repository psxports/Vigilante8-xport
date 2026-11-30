#include "batch.h"

uint32 sub_8001856C(uint32 page)
{
    FUNCTION_MARKER(0x8001856C, "SLUS_005.10");
    return sub_80018530((page & 15) << 6, (page & 16) << 4);
}

uint32 sub_8001A604(uint32 descriptor)
{
    uint32 last, tag;
    FUNCTION_MARKER(0x8001A604, "SLUS_005.10");
    last = r_u32(descriptor);
    tag = r_u32(last);
    w_u32(last, tag | 0xFFFFFF);
    return DrawOTagPSX(descriptor + 4);
}

uint32 sub_8001D544(uint32 owner, uint32 inserted)
{
    uint32 previous;
    FUNCTION_MARKER(0x8001D544, "SLUS_005.10");
    previous = r_u32(owner + 56);
    w_u32(owner + 56, inserted);
    w_u32(inserted + 60, owner);
    w_u32(inserted + 52, previous);
    if (previous != 0)
        w_u32(previous + 60, inserted);
    return previous;
}

uint32 sub_8001D6E0(uint32 object)
{
    uint32 matrix = object + 16;
    FUNCTION_MARKER(0x8001D6E0, "SLUS_005.10");
    RotMatrixYXZ((SVECTOR *)psx_addr(object + 64, 6),
        (MATRIX *)psx_addr(matrix, sizeof(MATRIX)));
    return matrix;
}

uint32 sub_8001E19C(uint32 object)
{
    uint32 bound;
    FUNCTION_MARKER(0x8001E19C, "SLUS_005.10");
    bound = r_u32(object + 84);
    return sub_8001DB54(object + 36, bound);
}
