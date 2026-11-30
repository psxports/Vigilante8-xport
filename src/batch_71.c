#include "batch.h"

uint32 sub_8002BD84(uint32 object)
{
    uint8 message[64];
    uint32 name;
    FUNCTION_MARKER(0x8002BD84, "SLUS_005.10");
    name = sub_8002B940(object);
    v8_format_result_buffer(message, sizeof(message), 0, 0x8006571C, &name, 1);
    sub_800129E8(0, (const char *)message);
    return sub_8002BC18(object);
}
