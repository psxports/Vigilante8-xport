#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include <stdlib.h>

static uint32 read_asset_byte(void)
{
    uint8 value;
    if (!v8_asset_stream_read_host(&value, 1)) {
        V8_DEBUG_FPRINTF(stderr, "Asset stream byte read failed\n");
        abort();
    }
    return value;
}

uint32 sub_80015B9C(void)
{
    FUNCTION_MARKER(0x80015B9C, "SLUS_005.10");
    return read_asset_byte();
}

uint32 sub_80015BA0(void)
{
    FUNCTION_MARKER(0x80015BA0, "SLUS_005.10");
    return read_asset_byte();
}
