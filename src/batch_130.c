#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include "psx_press.h"
#include <stdio.h>

PsxInterruptCallback sub_8010DF1C(PsxInterruptCallback callback)
{
    FUNCTION_MARKER(0x0000DF1C, "SHELL.DLL");
    return DMACallback(3, callback);
}

uint32 sub_8010E150(sint32 mode)
{
    FUNCTION_MARKER(0x0000E150, "SHELL.DLL");
    if (mode == 0) ResetCallback();
    return sub_8010E410(mode);
}

PsxInterruptCallback sub_8010E3C8(PsxInterruptCallback callback)
{
    FUNCTION_MARKER(0x0000E3C8, "SHELL.DLL");
    return DMACallback(0, callback);
}

PsxInterruptCallback sub_8010E3EC(PsxInterruptCallback callback)
{
    FUNCTION_MARKER(0x0000E3EC, "SHELL.DLL");
    return DMACallback(1, callback);
}

uint32 sub_8010E410(sint32 mode)
{
    char message[64];
    sint32 count;
    FUNCTION_MARKER(0x0000E410, "SHELL.DLL");
    if (mode == 0) {
        DecDCTReset(0);
        return 0x1F801088;
    }
    if (mode == 1) {
        DecDCTReset(1);
        return 0x60000000;
    }
    count = snprintf(message, sizeof(message), "MDEC_rest:bad option(%d)\n", mode);
    V8_DEBUG_FPRINTF(stderr, "%s", message);
    return (uint32)count;
}

uint32 sub_8010E75C(uint32 label)
{
    uint32 length = 0;
    FUNCTION_MARKER(0x0000E75C, "SHELL.DLL");
    while (r_u8(label + length) != 0) ++length;
#ifndef NDEBUG
    {
        const char *text = psx_addr(label, (size_t)length + 1);
        V8_DEBUG_FPRINTF(stderr, "%s timeout:\n", text);
    }
#endif
    DecDCTReset(1);
    return 0;
}
