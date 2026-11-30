#include "batch.h"

uint32 sub_80102174(uint32 module, uint32 text, uint32 flags, uint32 incoming_s4, uint32 incoming_s7)
{
    FUNCTION_MARKER(0x00002174, "SHELL.DLL");
    return sub_80101E10(module, text, 0, 448, 240, flags, incoming_s4, incoming_s7);
}

uint32 sub_801021A0(uint32 module)
{
    FUNCTION_MARKER(0x000021A0, "SHELL.DLL");
    return sub_80101E10(module, module + 0x414, 0, 320, 240, 0, 0, 0);
}

uint32 sub_801021D4(uint32 module)
{
    FUNCTION_MARKER(0x000021D4, "SHELL.DLL");
    sub_800120D4();
    if (r_s16(0x80065C28) < 2) {
        sub_80101D6C(module + 0x428, 0, 448, 240);
        do {
            sub_800120D4();
        } while (r_s16(0x80065C28) < 2);
    }
    return 0;
}
