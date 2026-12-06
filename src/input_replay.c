#include <stdlib.h>
#include <string.h>

#include "input_replay.h"
#include "asset_stream.h"
#include "random.h"
#include "xport_trace.h"

INPUT_REPLAY input_replay;

static uint32 replay_begin(uint32 gate)
{
    MATCH_SETTINGS settings;

    if (gate == 0)
        return 0;
    XASSERT(input_replay.file != NULL && input_replay.frame_count != 0);
    if (input_replay.file == NULL || input_replay.frame_count == 0)
        abort();
    match_capture_settings(&match_saved_settings);
    memcpy(&settings, input_replay.file, sizeof(settings));
    match_restore_settings(&settings);
    random_seed(0xBB40E64Du);
    input_replay.mode = 1;
    input_replay.remaining = 0;
    input_replay.cursor = 0;
    return 1;
}

uint32 replay_rec(void)
{
    MATCH_SETTINGS settings;

    FUNCTION_MARKER(0x80012584u, "SLUS_005.10");
    match_capture_settings(&match_saved_settings);
    free(input_replay.file);
    input_replay.file = (REPLAY_FILE *)malloc(1024);
    if (input_replay.file == NULL)
        abort();
    input_replay.frame_count = (1024u - 8u) / sizeof(REPLAY_FRAME);
    match_capture_settings(&settings);
    memcpy(input_replay.file, &settings, sizeof(settings));
    input_replay.mode = 2;
    input_replay.cursor = 0;
    random_seed(0xBB40E64Du);
    return 2;
}

uint32 replay_start(void)
{
    FUNCTION_MARKER(0x800125FCu, "SLUS_005.10");
    return replay_begin(input_replay.file != NULL);
}

uint32 replay_start_if(uint32 gate)
{
    FUNCTION_MARKER(0x80012600u, "SLUS_005.10");
    return replay_begin(gate);
}

uint32 replay_stop(void)
{
    FUNCTION_MARKER(0x8001265Cu, "SLUS_005.10");
    if (input_replay.mode == 2)
    {
        XASSERT(input_replay.file != NULL && input_replay.cursor < input_replay.frame_count);
        if (input_replay.file == NULL || input_replay.cursor >= input_replay.frame_count)
            abort();
        input_replay.file->frames[input_replay.cursor].ticks = 0xFFFFu;
    }
    input_replay.mode = 0;
    return 0xFFFFu;
}

uint32 replay_load(const char *path)
{
    uint32 bytes = 0;

    FUNCTION_MARKER(0x80012684u, "SLUS_005.10");
    free(input_replay.file);
    input_replay.file = (REPLAY_FILE *)asset_read_file(path, &bytes);
    input_replay.frame_count = 0;
    if (input_replay.file != NULL && bytes < sizeof(MATCH_SETTINGS))
    {
        free(input_replay.file);
        input_replay.file = NULL;
    }
    if (input_replay.file != NULL)
        input_replay.frame_count = (bytes - 8u) / sizeof(REPLAY_FRAME);
    return input_replay.file != NULL;
}

void replay_release(void)
{
    FUNCTION_MARKER(0x800126C8u, "SLUS_005.10");
    free(input_replay.file);
    input_replay.file = NULL;
    input_replay.frame_count = 0;
}
