#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "game_diagnostics.h"

uint32 game_prepare_media(void)
{
    static const char *required[] = {"QUEST.BIN"};
    size_t bytes;
    uint32 idx;
    FUNCTION_MARKER(0x8001356C, "SLUS_005.10");

    for (idx = 0; idx < sizeof(required) / sizeof(required[0]); ++idx)
    {
        if (!xport_cd_file_size_native(required[idx], "DATA", &bytes) || bytes == 0)
        {
            GAME_DEBUG_FPRINTF(stderr, "V8: required DATA asset is missing: %s\n", required[idx]);
            abort();
        }
    }
    audio_playback.media_format = 4;
    audio_initialize_music_catalogue();
    return audio_playback.media_format;
}
