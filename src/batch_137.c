#include "batch.h"

void sub_80111A60(void)
{
    FUNCTION_MARKER(0x00011A60, "SHELL.DLL");
    EnablePAD();
}

void sub_80111A74(void)
{
    FUNCTION_MARKER(0x00011A74, "SHELL.DLL");
    DisablePAD();
}
