#include "batch.h"

static char *capture_filename(uint32 address, char name[1024])
{
    uint32 index;
    for (index = 0; index < 1024; ++index) {
        uint8 value = r_u8(address + index);
        if (value == 0 || value == ';') {
            name[index] = 0;
            return name;
        }
        name[index] = value;
    }
    return NULL;
}

uint32 sub_80044B2C(uint32 filename)
{
    union {
        uint32 words[512];
        uint16 pixels[1024];
    } row;
    PSX_RECT rectangle = {0, 0, 1023, 1};
    uint16 magic = 0x4D42;
    char name[1024];
    sint32 handle;
    uint32 index;
    FUNCTION_MARKER(0x80044B2C, "SLUS_005.10");
    handle = PCcreat(capture_filename(filename, name), 0);
    PCwrite(handle, (char *)&magic, 2);
    PCwrite(handle, (char *)psx_addr(0x800658CC, 12), 12);
    PCwrite(handle, (char *)psx_addr(0x8005ED24, 40), 40);
    rectangle.y = 511;
    /* match the native GPU port's odd-transfer padding */
    row.words[511] = 0;
    do {
        StoreImage(&rectangle, row.words);
        DrawSync(0);
        for (index = 0; index < 1024; ++index) {
            uint32 pixel = row.pixels[index];
            row.pixels[index] = ((pixel & 31) << 10) | (pixel & 0x3E0) | ((pixel & 0x7C00) >> 10);
        }
        PCwrite(handle, (char *)row.words, 2048);
        --rectangle.y;
    } while (rectangle.y >= 0);
    return PCclose(handle);
}
