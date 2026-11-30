#include "xport.h"
#include "batch.h"

uint32 sub_8001E164(uint32 object, uint32 mode, uint32 value)
{
    uint32 callback;
    FUNCTION_MARKER(0x8001E164, "SLUS_005.10");
    callback = r_u32(object + 100);
    if (callback == 0) return 0;
    return v8_native_terrain_call3(callback, object, mode, value);
}
