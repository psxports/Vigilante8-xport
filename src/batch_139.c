#include "batch.h"

uint32 sub_801118C4(void)
{
    FUNCTION_MARKER(0x000118C4, "SHELL.DLL");
    (void)EnterCriticalSectionPSX();
    w_u32(0x80113574, 0x80111974);
    w_u32(0x80113578, 0x801119DC);
    w_u32(0x80113570, 0);
    w_u32(0x8011357C, 0);
    (void)SysDeqIntRP(1, 0x80113570);
    (void)SysEnqIntRP(1, 0x80113570);
    ExitCriticalSection();
    return 1;
}
