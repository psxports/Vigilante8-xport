#include "batch.h"

uint32 sub_80045EC8(uint32 index, uint32 mode)
{
    uint32 base, value, shift;
    FUNCTION_MARKER(0x80045EC8, "SLUS_005.10");
    base = r_u32(0x8005EDD4);
    value = r_u16(base + (index << 1));
    if (mode == 0xFFFFFFFF)
        return value;
    shift = r_u32(0x8005EDFC);
    return value << (shift & 31);
}

uint32 sub_8004F1D4(uint32 value)
{
    uint32 previous;
    FUNCTION_MARKER(0x8004F1D4, "SLUS_005.10");
    previous = r_u32(0x80064FC4);
    w_u32(0x80064FC4, value);
    return previous;
}

uint32 sub_8004F478(void)
{
    FUNCTION_MARKER(0x8004F478, "SLUS_005.10");
    return r_u8(0x80065026);
}

uint32 sub_800543AC(void)
{
    uint32 previous;
    FUNCTION_MARKER(0x800543AC, "SLUS_005.10");
    previous = r_u32(0x800652C4);
    w_u32(0x800652C4, 0);
    return previous;
}
