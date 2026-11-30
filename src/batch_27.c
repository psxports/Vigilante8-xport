#include "batch.h"

uint32 sub_8002185C(uint32 event, uint32 value)
{
    uint32 tree;
    FUNCTION_MARKER(0x8002185C, "SLUS_005.10");
    tree = r_u32(0x80065A00);
    return sub_800211A4(tree, event, value);
}

uint32 sub_8001F974(uint32 object, uint32 contact, uint32 destination)
{
    uint32 value;
    uint32 other;
    FUNCTION_MARKER(0x8001F974, "SLUS_005.10");
    w_u32(destination, object);
    value = r_u32(contact + 8);
    w_u32(destination + 4, value);
    value = r_u32(contact + 4);
    w_u32(destination + 8, value);
    value = r_u32(contact + 16);
    w_u32(destination + 12, value);
    value = r_u32(contact + 12);
    w_u32(destination + 16, value);
    other = r_u32(contact);
    return sub_8001F5A0(other, destination);
}

uint32 sub_801025EC(uint32 object, uint32 mode, uint32 value)
{
    FUNCTION_MARKER(0x000025EC, "SCRTBASE.DLL");
    if (mode == 3) {
        uint32 other = r_u32(value);
        if (r_u8(other + 4) != 7)
            return 0;
        value = r_u16(other + 12);
    } else if (mode != 8) {
        return 0;
    }
    if (sub_80022320(object, value) != 0) {
        sint32 identity = r_s16(object + 6);
        sub_8002185C(9, identity);
    }
    return 0;
}
