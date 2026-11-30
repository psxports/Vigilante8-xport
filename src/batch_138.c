#include "batch.h"

uint32 sub_8011185C(void)
{
    FUNCTION_MARKER(0x0001185C, "SHELL.DLL");
    (void)StartPAD();
    (void)ChangeClearPAD(0);
    sub_80111A60();
    return 1;
}

uint32 sub_8011188C(void)
{
    uint32 result;
    FUNCTION_MARKER(0x0001188C, "SHELL.DLL");
    sub_80111A74();
    StopPAD();
    result = sub_8011193C();
    w_u32(0x80113374, 0);
    return result;
}

uint32 sub_8011193C(void)
{
    FUNCTION_MARKER(0x0001193C, "SHELL.DLL");
    (void)EnterCriticalSectionPSX();
    (void)SysDeqIntRP(1, 0x80113570);
    ExitCriticalSection();
    return 1;
}
