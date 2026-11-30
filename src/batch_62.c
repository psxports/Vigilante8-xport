#include "batch.h"

uint32 sub_80029CB4(uint32 x, uint32 z)
{
    uint32 block;
    FUNCTION_MARKER(0x80029CB4, "SLUS_005.10");
    block = r_u32(0x800911A0 + ((z >> 6) << 2) + ((x >> 6) << 7));
    return block + ((x & 63) << 7) + ((z & 63) << 1);
}

uint32 sub_80029CF4(uint32 x, uint32 z)
{
    uint32 block;
    FUNCTION_MARKER(0x80029CF4, "SLUS_005.10");
    block = r_u32(0x800911A0 + ((z >> 6) << 2) + ((x >> 6) << 7));
    return r_u16(block + ((z & 63) << 1) + ((x & 63) << 7));
}

uint32 sub_80029D3C(uint32 x, uint32 z)
{
    uint32 block;
    FUNCTION_MARKER(0x80029D3C, "SLUS_005.10");
    block = r_u32(0x800911A0 + ((z >> 6) << 2) + ((x >> 6) << 7));
    return r_u8(block + (z & 63) + ((x & 63) << 6) + 8192);
}

uint32 sub_80029D80(uint32 block, uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80029D80, "SLUS_005.10");
    return r_u16(block + ((z & 63) << 1) + ((x & 63) << 7));
}

uint32 sub_8002A478(uint32 object, uint32 mode, uint32 kind)
{
    FUNCTION_MARKER(0x8002A478, "SLUS_005.10");
    return sub_8002A350(object, mode, kind, 0x8005EAF0);
}

uint32 sub_8002A49C(uint32 object, uint32 mode, uint32 kind)
{
    FUNCTION_MARKER(0x8002A49C, "SLUS_005.10");
    return sub_8002A350(object, mode, kind, 0x8005EB14);
}

uint32 sub_8002A550(uint32 object, uint32 mode, uint32 kind)
{
    FUNCTION_MARKER(0x8002A550, "SLUS_005.10");
    return sub_8002A350(object, mode, kind, 0x8005EBEC);
}

uint32 sub_8002A574(uint32 object, uint32 mode, uint32 kind)
{
    FUNCTION_MARKER(0x8002A574, "SLUS_005.10");
    return sub_8002A350(object, mode, kind, 0x8005EBC8);
}
