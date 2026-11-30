#include "batch.h"

uint32 sub_800476C4(uint32 descriptor, uint32 buffer, uint32 length)
{
    uint32 remaining = length;
    uint32 total = 0;
    FUNCTION_MARKER(0x800476C4, "SLUS_005.10");

    while (remaining != 0) {
        uint32 requested = remaining > 0x8000 ? 0x8000 : remaining;
        uint32 transferred = sub_80047784(0, descriptor, requested, buffer);

        total += transferred;
        if (transferred == 0xFFFFFFFF)
            return 0xFFFFFFFF;
        buffer += transferred;
        remaining -= transferred;
        if ((sint32)transferred < (sint32)requested)
            break;
    }
    return total;
}
