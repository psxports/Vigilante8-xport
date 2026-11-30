#include "batch.h"

uint32 sub_80043BE4(void)
{
    FUNCTION_MARKER(0x80043BE4, "SLUS_005.10");
    return CdControl(9, NULL, NULL);
}

uint32 sub_80043C0C(void)
{
    FUNCTION_MARKER(0x80043C0C, "SLUS_005.10");
    return CdControl(3, NULL, NULL);
}
