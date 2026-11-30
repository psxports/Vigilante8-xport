#include "batch.h"
#include "game_diagnostics.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 callback_driver_transition(uint32 target)
{
    PsxCallbackDriver *driver;
    if (target == 0x800485D8)
        driver = stopIntr();
    else if (target == 0x80048678)
        driver = restartIntr();
    else {
        V8_DEBUG_FPRINTF(stderr, "V8: unsupported callback driver target %08X\n", target);
        abort();
    }
    return driver == NULL ? 0 : 0x8005EEEC;
}

uint32 sub_80048148(void)
{
    uint32 table;
    FUNCTION_MARKER(0x80048148, "SLUS_005.10");
    table = r_u32(0x8005FF74);
    return callback_driver_transition(r_u32(table + 0x10));
}

uint32 sub_80048150(uint32 table)
{
    FUNCTION_MARKER(0x80048150, "SLUS_005.10");
    return callback_driver_transition(r_u32(table + 0x10));
}

uint32 sub_80048178(void)
{
    uint32 table;
    FUNCTION_MARKER(0x80048178, "SLUS_005.10");
    table = r_u32(0x8005FF74);
    return callback_driver_transition(r_u32(table + 0x18));
}

uint32 sub_80048180(uint32 table)
{
    FUNCTION_MARKER(0x80048180, "SLUS_005.10");
    return callback_driver_transition(r_u32(table + 0x18));
}
