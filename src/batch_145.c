#include "batch.h"
#include <stdlib.h>

uint32 sub_80044D94(uint32 destination, uint32 source, uint32 count)
{
    FUNCTION_MARKER(0x80044D94, "SLUS_005.10");
    if (r_u32(0x80045298) != 0x800452FC)
        abort();
    return sub_80044D9C(destination, source, count);
}
