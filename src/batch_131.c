#include "batch.h"
#include "psx_press.h"
#include <stdlib.h>

uint32 sub_8010E7E0(sint32 size)
{
    sint32 previous;
    FUNCTION_MARKER(0x0000E7E0, "SHELL.DLL");
    if (size == (sint32)0x80000000)
        abort();
    previous = DecDCTvlcSize2(size);
    return previous == -1 ? 0xFFFFFF : previous;
}

uint32 sub_8010E810(uint32 source, uint32 destination, uint32 table)
{
    size_t source_bytes, destination_bytes;
    uint32 *source_words = NULL;
    uint32 *destination_words = NULL;
    FUNCTION_MARKER(0x0000E810, "SHELL.DLL");
    if (source != 0) {
        source_words = psx_addr_available(source, &source_bytes);
        if (source_words == NULL || source_bytes < 12)
            abort();
        destination_words = psx_addr_available(destination, &destination_bytes);
        if (destination_words == NULL || destination_bytes < 4)
            abort();
    }
    return DecDCTvlc2(source_words, destination_words, psx_addr(table, 69632));
}
