#include "batch.h"
#include "psx.h"


uint32 sub_801012F8(uint32 module_base)
{
    uint32 result = 0u;
    uint32 flags;
    FUNCTION_MARKER(0x000012F8u, "SHELL.DLL");
    if (sub_80101294(0u) != 3u || sub_80101294(1u) != 3u)
        result |= 1u << 4;
    if (sub_80101294(2u) != 3u || sub_80101294(3u) != 3u)
        result |= 1u << 5;
    if (sub_80101294(6u) != 3u || sub_80101294(7u) != 3u)
        result |= 1u << 10;
    if (sub_80101294(8u) != 3u || sub_80101294(9u) != 3u)
        result |= 1u << 11;
    if (sub_80101294(4u) != 3u || sub_80101294(10u) != 3u)
        result |= 1u << 13;
    if (sub_80101294(5u) != 3u || sub_80101294(11u) != 3u)
        result |= 1u << 14;
    if ((result & 0x6000u) != 0u)
        result |= 0x1000u;
    flags = r_u32(0x80065908u);
    if ((flags & 0x40u) != 0u)
        result &= 0xFFFFF000u;
    if ((flags & 0x80u) != 0u)
        result &= 0xFFFFEFFFu;
    if ((flags & 0x100u) != 0u)
        result &= 0xFFFF9FFFu;
    if ((flags & 0x200u) != 0u)
        result = 0u;
    return result;
}
