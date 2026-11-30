#include "batch.h"

uint32 sub_80048118(void)
{
    uint32 table;
    uint32 target;
    FUNCTION_MARKER(0x80048118, "SLUS_005.10");
    table = r_u32(0x8005FF74);
    target = r_u32(table + 0x14);
    return xport_guest_call0(target);
}
