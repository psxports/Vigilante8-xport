#include "batch.h"

uint32 sub_80106184(uint32 first_low, sint32 first_high,
    uint32 second_low, sint32 second_high)
{
    FUNCTION_MARKER(0x00006184, "LOAD.DLL");
    if (first_high < second_high)
        return 0;
    if (first_high > second_high)
        return 2;
    if (first_low < second_low)
        return 0;
    if (first_low > second_low)
        return 2;
    return 1;
}
