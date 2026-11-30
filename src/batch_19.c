#include "batch.h"

uint32 sub_801060AC(uint32 stream, uint32 rectangle, uint32 flags)
{
    FUNCTION_MARKER(0x000060AC, "LOAD.DLL");
    return sub_80105CA4(stream, rectangle, rectangle, flags);
}

static uint32 image_at_host_rectangle(uint32 stream, const PSX_RECT *rectangle,
    uint32 flags)
{
    FUNCTION_MARKER(0x000060AC, "LOAD.DLL");
    return v8_native_load_5CA4(stream, rectangle, 0, rectangle, flags);
}

uint32 sub_801060D0(uint32 module, uint32 stream, uint32 flags)
{
    FUNCTION_MARKER(0x000060D0, "LOAD.DLL");
    return sub_801060AC(stream, module + 0xF0, flags);
}

uint32 sub_801060F8(uint32 image, uint32 x, uint32 y, uint32 flags)
{
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x000060F8, "LOAD.DLL");
    rectangle.x = (sint16)x;
    rectangle.y = (sint16)y;
    rectangle.w = (sint16)r_u16(image);
    rectangle.h = (sint16)r_u16(image + 2);
    return image_at_host_rectangle(image + 4, &rectangle, flags);
}

uint32 sub_8010613C(uint32 image, uint32 x, uint32 y, uint32 clip, uint32 flags)
{
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x0000613C, "LOAD.DLL");
    rectangle.x = (sint16)x;
    rectangle.y = (sint16)y;
    rectangle.w = (sint16)r_u16(image);
    rectangle.h = (sint16)r_u16(image + 2);
    return v8_native_load_5CA4(image + 4, &rectangle, clip, 0, flags);
}

uint32 sub_801061C4(uint32 packet, uint32 next)
{
    uint32 tag;
    FUNCTION_MARKER(0x000061C4, "LOAD.DLL");
    tag = r_u32(packet);
    tag = (tag & 0xFF000000) | (next & 0xFFFFFF);
    w_u32(packet, tag);
    return tag;
}

uint32 sub_801061F4(uint32 packet)
{
    FUNCTION_MARKER(0x000061F4, "LOAD.DLL");
    w_u8(packet + 3, 9);
    w_u8(packet + 7, 0x2C);
    return 0x2C;
}

uint32 sub_80106214(uint32 packet)
{
    FUNCTION_MARKER(0x00006214, "LOAD.DLL");
    w_u8(packet + 3, 12);
    w_u8(packet + 7, 0x3C);
    return 0x3C;
}

uint32 sub_8010638C(uint32 stream)
{
    FUNCTION_MARKER(0x0000638C, "LOAD.DLL");
    return r_u16(stream);
}
