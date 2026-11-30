#include "batch.h"

uint32 sub_8001265C(void)
{
    FUNCTION_MARKER(0x8001265C, "SLUS_005.10");
    if (r_u32(0x8006591C) == 2)
        w_u16(r_u32(0x80065914), 0xFFFF);
    w_u32(0x8006591C, 0);
    return 0xFFFF;
}

uint32 sub_80012684(uint32 path)
{
    uint32 allocation, loaded;

    FUNCTION_MARKER(0x80012684, "SLUS_005.10");
    allocation = r_u32(0x80065938);
    if (allocation != 0)
        sub_80045088(allocation);
    loaded = sub_80015948(path);
    w_u32(0x80065938, loaded);
    return loaded != 0;
}

void sub_800126C8(void)
{
    uint32 allocation;

    FUNCTION_MARKER(0x800126C8, "SLUS_005.10");
    allocation = r_u32(0x80065938);
    if (allocation != 0)
        sub_80045088(allocation);
    w_u32(0x80065938, 0);
}

uint32 sub_8010E2A8(uint32 address)
{
    FUNCTION_MARKER(0x0000E2A8, "SHELL.DLL");
    return r_u16(address);
}
