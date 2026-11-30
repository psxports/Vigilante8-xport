#include "batch.h"

uint32 sub_80044054(void)
{
    FUNCTION_MARKER(0x80044054, "SLUS_005.10");
    w_u32(0x80065C00, 0);
    return sub_80043FF0(0, 0xFFFFFF);
}

uint32 sub_80044188(void)
{
    uint32 voice;
    uint32 mask;
    FUNCTION_MARKER(0x80044188, "SLUS_005.10");
    voice = sub_8004410C();
    if (voice == 0) return 0;
    mask = r_u32(0x80065C00);
    mask |= (uint32)1 << ((voice - 1) & 31);
    w_u32(0x80065C00, mask);
    return mask;
}

uint32 sub_80044594(uint32 voice, uint32 pitch, uint32 incoming_v0)
{
    uint32 address;
    FUNCTION_MARKER(0x80044594, "SLUS_005.10");
    if (voice == 0) return incoming_v0;
    address = 0x1F801C00 + ((voice - 1) << 4);
    w_u16(address + 4, pitch);
    return address;
}
