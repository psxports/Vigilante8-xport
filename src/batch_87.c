#include "batch.h"

uint32 sub_8002C4BC(uint32 object)
{
    uint32 flags, random, allocated, table;
    sint32 voice, identifier;
    FUNCTION_MARKER(0x8002C4BC, "SLUS_005.10");
    flags = r_u32(object);
    if ((flags & 0x08000000) != 0)
        return 12;
    if (r_u8(object + 208) == 12)
        return flags | 0x08000000;
    w_u32(object, flags | 0x08000000);
    random = sub_80017160();
    voice = r_s8(object + 5);
    w_u16(object + 176, ((random * 180) >> 15) + 180);
    w_u16(object + 166, 0xFF88);
    if (voice == 0)
        voice = sub_8004410C();
    table = r_u32(0x800658FC);
    sub_8004483C(voice, table, 32, object + 36);
    identifier = r_s16(object + 6);
    if (identifier < 0) {
        w_u8(object + 5, 0);
        return identifier;
    }
    allocated = sub_8004410C();
    w_u8(object + 5, allocated);
    table = r_u32(0x800658FC);
    voice = (sint8)allocated;
    return sub_800443C8(voice, table, 33, 0, allocated << 24);
}
