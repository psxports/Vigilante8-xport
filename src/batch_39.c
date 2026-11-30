#include "batch.h"

uint32 sub_8010CFEC(uint32 value)
{
    FUNCTION_MARKER(0x0000CFEC, "SHELL.DLL");
    return ((value & 0xFF) << 8) | ((value >> 8) & 0xFF);
}

uint32 sub_8010D004(uint32 value)
{
    FUNCTION_MARKER(0x0000D004, "SHELL.DLL");
    return ((value & 0xFF) << 24) | ((value & 0xFF00) << 8) |
        ((value >> 8) & 0xFF00) | (value >> 24);
}

uint32 sub_8010DBCC(uint32 stream, uint32 rectangle, uint32 flags)
{
    FUNCTION_MARKER(0x0000DBCC, "SHELL.DLL");
    return sub_8010D7C4(stream, rectangle, rectangle, flags);
}

uint32 sub_8010DEE0(uint32 module, uint32 value)
{
    uint32 previous;
    FUNCTION_MARKER(0x0000DEE0, "SHELL.DLL");
    previous = r_u32(module + 0x13410);
    w_u32(module + 0x13410, value);
    return previous;
}

uint32 sub_8010DEF4(uint32 module, uint32 value)
{
    uint32 previous;
    FUNCTION_MARKER(0x0000DEF4, "SHELL.DLL");
    previous = r_u32(module + 0x13414);
    w_u32(module + 0x13414, value);
    return previous;
}

uint32 sub_8010DF08(uint32 module, uint32 value)
{
    uint32 previous;
    FUNCTION_MARKER(0x0000DF08, "SHELL.DLL");
    previous = r_u32(module + 0x13418);
    w_u32(module + 0x13418, value);
    return previous;
}
