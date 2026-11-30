#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "xport_trace.h"
#include <stdio.h>
#include <stdlib.h>


static uint32 sub_80014FF0(void)
{
    uint32 next;
    FUNCTION_MARKER(0x80014FF0u, "SLUS_005.10");
    next = r_u16(0x800102F2) + 1;
    w_u16(0x800102F2, next);
    return next;
}

static sint32 v8_native_bios_callback(void *context, uint32 address)
{
    switch (address)
    {
        case 0x80014FF0u:
            (void)sub_80014FF0();
            return 1;
        case 0x80011CCCu:
            (void)sub_80011CCC();
            return 1;
        case 0x80012710u:
            sub_80012710();
            return 1;
        case 0x80016364u:
            sub_80016364();
            return 1;
        default:
            V8_DEBUG_FPRINTF(stderr, "V8: unsupported BIOS callback %08X\n", address);
            return 0;
    }
}

sint32 v8_native_dispatch_bios_callback(uint32 address)
{
    return v8_native_bios_callback(NULL, address);
}

void v8_native_bind_bios_callbacks(void)
{
    psx_bios_bind_guest_callback_service(v8_native_bios_callback, NULL);
    if (!psx_vblank_bind_native_counter(0x8005FFB4u))
        abort();
}
