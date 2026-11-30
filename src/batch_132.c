#include "batch.h"

void sub_80111720(uint32 value)
{
    FUNCTION_MARKER(0x00011720, "SHELL.DLL");
    w_u32(0x80113374, value);
}

uint32 sub_801119DC(void)
{
    uint32 status;
    FUNCTION_MARKER(0x000119DC, "SHELL.DLL");
    status = r_u32(0x8011337C);
    if ((r_u32(status + 4) & 1) == 0)
        return 0;
    return r_u32(status) & 1;
}
