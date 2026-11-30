#include "batch.h"

static void upload_tim_pixels(uint32 rectangle, uint32 pixels)
{
    sint32 width, height;
    uint32 bytes = 1;
    width = r_s16(rectangle + 4);
    height = r_s16(rectangle + 6);
    if (width > 0 && height > 0)
        bytes = width * height * 2;
    LoadImagePSX((PSX_RECT *)psx_addr(rectangle, sizeof(PSX_RECT)),
        (uint32 *)psx_addr(pixels, bytes));
}

uint32 sub_8001A1AC(uint32 image)
{
    uint32 parsed[5];
    FUNCTION_MARKER(0x8001A1AC, "SLUS_005.10");
    v8_native_185CC_host(parsed, image);
    upload_tim_pixels(parsed[3], parsed[4]);
    return DrawSync(0);
}
