#include "batch.h"

uint32 sub_80015264(void)
{
    uint32 font;
    FUNCTION_MARKER(0x80015264, "SLUS_005.10");
    font = r_u32(0x80065988);
    return sub_800190D8(font);
}

uint32 sub_80015268(uint32 font)
{
    FUNCTION_MARKER(0x80015268, "SLUS_005.10");
    return sub_800190D8(font);
}
