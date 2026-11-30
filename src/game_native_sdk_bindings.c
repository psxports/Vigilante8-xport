#include "batch.h"
#include "psx.h"
#include "xport.h"

uint32 sub_80046C94(uint32 voice, uint32 pitch)
{
    SpuSetVoicePitch((sint32)voice, (uint16)pitch);
    return 0u;
}

uint32 sub_80046C14(uint32 voice, sint32 left, sint32 right)
{
    SpuSetVoiceVolume((sint32)voice, (sint16)((uint32)left & 0x7FFFu), (sint16)((uint32)right & 0x7FFFu));
    return 0u;
}

uint32 sub_80046D04(uint32 voice, uint32 address)
{
    SpuSetVoiceStartAddr((sint32)voice, address);
    return 0u;
}

uint32 normalize_guest_matrix(uint32 matrix, uint32 destination)
{
    return (uint32)MatrixNormal((MATRIX *)psx_addr(matrix, 12), (MATRIX *)psx_addr(destination, 18));
}
