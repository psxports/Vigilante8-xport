#include "batch.h"

uint32 sub_8001D840(uint32 object, uint32 point, uint32 output)
{
    sint16 normal[4];
    sint32 height;
    uint32 x, z;
    FUNCTION_MARKER(0x8001D840, "SLUS_005.10");
    height = sub_8001D748(object, (const sint32 *)psx_addr(point, 12), normal, NULL);
    x = r_u32(point);
    w_u32(output + 24, height);
    w_u32(output + 20, x);
    z = r_u32(point + 8);
    w_u32(output + 28, z);
    return v8_native_16FA8_host(output, normal);
}
