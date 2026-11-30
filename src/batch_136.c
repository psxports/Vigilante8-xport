#include "batch.h"
#include "game_diagnostics.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 gpu_field_parity(uint32 target)
{
    if (target != 0x80050AFC) {
        V8_DEBUG_FPRINTF(stderr, "V8: unsupported GPU status target %08X\n", target);
        abort();
    }
    return GetODE();
}

uint32 sub_80015040(PsxInterruptCallback callback)
{
    uint32 before, after;
    FUNCTION_MARKER(0x80015040, "SLUS_005.10");
    (void)EnterCriticalSectionPSX();
    before = GetRCnt(0xF2000002);
    if (callback == NULL) {
        V8_DEBUG_FPRINTF(stderr, "V8: null timed callback\n");
        abort();
    }
    callback();
    after = GetRCnt(0xF2000002);
    ExitCriticalSection();
    return after - before;
}

uint32 sub_800502DC(void)
{
    uint32 table;
    FUNCTION_MARKER(0x800502DC, "SLUS_005.10");
    table = r_u32(0x8006501C);
    return gpu_field_parity(r_u32(table + 0x38));
}

uint32 sub_800502E4(uint32 table)
{
    FUNCTION_MARKER(0x800502E4, "SLUS_005.10");
    return gpu_field_parity(r_u32(table + 0x38));
}
