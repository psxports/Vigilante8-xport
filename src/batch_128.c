#include "xport.h"
#include "batch.h"

uint64 sub_8010DCA4(uint64 dividend, uint64 divisor)
{
    FUNCTION_MARKER(0x0000DCA4, "SHELL.DLL");
    return __udivmoddi4PSX(dividend, divisor, NULL);
}

uint64 sub_8010DCC4(uint64 dividend, uint64 divisor)
{
    uint64 remainder;
    FUNCTION_MARKER(0x0000DCC4, "SHELL.DLL");
    __udivmoddi4PSX(dividend, divisor, &remainder);
    return remainder;
}
