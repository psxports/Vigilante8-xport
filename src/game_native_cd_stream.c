#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include <stdio.h>
#include <stdlib.h>

extern const uint32 xport_cd_ready_callback_address;
CdlLOC *CdIntToPos(sint32 sector, CdlLOC *position);

static void v8_native_cd_ready_dispatch(uint8 status, uint8 *result)
{
    uint32 target = r_u32(xport_cd_ready_callback_address);
    if (target == 0u)
        return;
    if (target == 0x80043C34u)
    {
        (void)sub_80043C34(status, result);
        return;
    }
    V8_DEBUG_FPRINTF(stderr, "Unsupported native CD ready callback %08X\n", target);
    abort();
}

uint32 v8_native_cd_ready_register(uint32 guest_callback)
{
    uint32 previous = CdReadyCallbackPSX(guest_callback);
    CdReadyCallback(guest_callback != 0u ? v8_native_cd_ready_dispatch : NULL);
    return previous;
}

sint32 sub_80043BB4(void)
{
    uint8 result[8];
    FUNCTION_MARKER(0x80043BB4u, "SLUS_005.10");
    (void)CdControlB(1u, NULL, result);
    return (result[0] >> 4u) & 1u;
}
