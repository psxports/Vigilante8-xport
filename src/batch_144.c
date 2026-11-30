#include "batch.h"
#include <stdlib.h>

uint32 sub_80047694(uint32 descriptor)
{
    FUNCTION_MARKER(0x80047694, "SLUS_005.10");
    return PCclose((sint32)descriptor);
}

uint32 sub_80047784(uint32 command, uint32 descriptor, uint32 length, uint32 buffer)
{
    FUNCTION_MARKER(0x80047784, "SLUS_005.10");
    if (command != 0 || length > 0x7FFFFFFF)
        abort();
    return PCwrite((sint32)descriptor, (char *)psx_addr(buffer, length), (sint32)length);
}
