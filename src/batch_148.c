#include "batch.h"
#include <stdlib.h>

uint32 sub_8004EF34(uint32 *pixels, sint32 depth, sint32 abr, sint32 x, sint32 y, sint32 width, sint32 height)
{
    FUNCTION_MARKER(0x8004EF34, "SLUS_005.10");
    if (depth < 0 || depth > 2)
        abort();
    return LoadTPage(pixels, depth, abr, x, y, width, height);
}

void sub_80045240(uint32 cause, uint32 incoming_at, uint32 exception_pc, uint32 bad_address, V8_EXCEPTION_CONTINUATION continue_execution, void *context)
{
    uint32 target;
    uint32 restored_at;
    FUNCTION_MARKER(0x80045240, "SLUS_005.10");
    w_u32(0x80045350, incoming_at);
    target = r_u32(0x80045274 + (cause & 0x7C));
    restored_at = r_u32(0x80045350);
    if (target == 0x800452F4) {
        sub_80015390(cause, exception_pc, bad_address);
        return;
    }
    if (target == 0x800452FC)
        target = exception_pc + 4;
    else if (target != 0x80045310)
        abort();
    if (continue_execution == NULL)
        abort();
    continue_execution(target, restored_at, context);
}
