#include "batch.h"

uint32 sub_800481B8(void)
{
    uint32 mask;
    FUNCTION_MARKER(0x800481B8, "SLUS_005.10");
    mask = r_u32(0x8005FF7C);
    return r_u16(mask);
}

uint32 sub_80050404(uint32 packet, uint32 inhibit, uint32 enabled)
{
    uint32 command = 0xE6000000;
    FUNCTION_MARKER(0x80050404, "SLUS_005.10");
    w_u8(packet + 3, 2);
    if (inhibit != 0)
        command |= 2;
    command |= enabled != 0;
    w_u32(packet + 4, command);
    w_u32(packet + 8, 0);
    return command;
}

uint32 sub_8005042C(uint32 packet, uint32 enabled)
{
    DR_STP *native_packet;
    FUNCTION_MARKER(0x8005042C, "SLUS_005.10");
    native_packet = psx_addr(packet, sizeof(DR_STP));
    SetDrawStp(native_packet, enabled != 0);
    return 0xE6000000 | (enabled != 0);
}
