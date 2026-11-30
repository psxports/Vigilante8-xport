#include "batch.h"
#include "game_diagnostics.h"
#include <stdio.h>
#include <stdlib.h>

uint32 v8_native_data_media_ready(void)
{
    static const char *required[] = { "QUEST.BIN", "SHELL/SHELL.DLL" };
    CdlLOC toc[100];
    size_t bytes;
    uint32 index;

    for (index = 0; index < sizeof(required) / sizeof(required[0]); ++index) {
        if (!xport_cd_file_size_native(required[index], "DATA", &bytes) || bytes == 0) {
            V8_DEBUG_FPRINTF(stderr, "V8: required DATA asset is missing: %s\n", required[index]);
            abort();
        }
    }
    if (CdGetToc2(0, toc) != 13) {
        V8_DEBUG_FPRINTF(stderr, "V8: reviewed MUSIC track catalogue is unavailable\n");
        abort();
    }
    w_u32(0x800658B0, 4);
    sub_80043A74();
    return r_u32(0x800658B0);
}

uint32 sub_8001356C(uint32 font)
{
    FUNCTION_MARKER(0x8001356C, "SLUS_005.10");
    return v8_native_data_media_ready();
}
