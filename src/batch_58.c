#include "batch.h"

uint32 sub_80021838(uint32 tree, uint32 excluded, sint32 kind_from_v0)
{
    FUNCTION_MARKER(0x80021838, "SLUS_005.10");
    return sub_8002111C(tree, kind_from_v0, excluded);
}

uint32 sub_80021864(uint32 tree, uint32 value, uint32 event_from_v0)
{
    FUNCTION_MARKER(0x80021864, "SLUS_005.10");
    return sub_800211A4(tree, event_from_v0, value);
}

uint32 sub_800218D0(sint32 kind, uint32 excluded)
{
    uint32 object;
    FUNCTION_MARKER(0x800218D0, "SLUS_005.10");
    object = sub_80020000(0x80065A18, kind, excluded);
    if (object != 0)
        return object;
    return sub_8002111C(r_u32(0x80065A00), kind, excluded);
}

uint32 sub_8002249C(uint32 cursor)
{
    uint32 address, value;
    FUNCTION_MARKER(0x8002249C, "SLUS_005.10");
    address = r_u32(cursor);
    value = r_u8(address);
    w_u32(cursor, address + 1);
    return value;
}

uint32 sub_800224B4(uint32 cursor)
{
    uint32 high, low;
    FUNCTION_MARKER(0x800224B4, "SLUS_005.10");
    high = sub_8002249C(cursor);
    low = sub_8002249C(cursor);
    return (high << 8) | low;
}

uint32 sub_800224EC(uint32 cursor)
{
    uint32 high, low;
    FUNCTION_MARKER(0x800224EC, "SLUS_005.10");
    high = sub_800224B4(cursor);
    low = sub_800224B4(cursor);
    return (high << 16) | low;
}
