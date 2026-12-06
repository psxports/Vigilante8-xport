#include <stdio.h>

#include "game.h"
#include "game_diagnostics.h"
#include "movie.h"
#include "xport_trace.h"

sint32 movie_data_path(const char *path, char *src, size_t capacity)
{
    size_t idx;
    uint8 character;
    if (path == NULL || src == NULL || capacity < 6)
        return 0;
    src[0] = 'D';
    src[1] = 'A';
    src[2] = 'T';
    src[3] = 'A';
    src[4] = '/';
    for (idx = 0; path[idx] != 0; ++idx)
    {
        if (idx >= capacity - 6)
            return 0;
        character = path[idx];
        if (character >= 'a' && character <= 'z')
            character -= 'a' - 'A';
        if (character == '\\')
            character = '/';
        src[idx + 5] = character;
    }
    src[idx + 5] = 0;
    return 1;
}

typedef struct MOVIE_CONTEXT
{
    uint32 mask;
    uint32 prepared;
} MOVIE_CONTEXT;

static void video_game_prepare(MOVIE_CONTEXT *context)
{
    if (!context->prepared)
    {
        (void)vram_clear();
        context->prepared = 1;
    }
}

static sint32 video_game_frame(void *opaque, uint32 number)
{
    video_game_prepare(opaque);
    return 1;
}

static sint32 video_game_tick(void *opaque)
{
    MOVIE_CONTEXT *context = opaque;
    video_game_prepare(context);
    if (context->mask != 0)
        (void)input_poll();
    return 1;
}

static uint32 video_game_buttons(void *opaque, sint32 pad)
{
    MOVIE_CONTEXT *context = opaque;
    uint32 input;
    if (context->mask == 0)
        return 0;
    input = input_buttons.pad[pad];
    return (context->mask & 0xFFFF) != 0 ? input & 0xFFFF : input >> 16;
}

uint32 game_movie_play(const char *path, uint32 mode, uint32 mask)
{
    MOVIE_CONTEXT context = {0};
    XportFmvPresentation presentation = {0};
    XportFmvPlayback playback = {0};
    uint32 held = mask & 0xFFFF, edges = mask >> 16;
    char src[260];
    sint32 result;
    /* Reviewed callers use RGB24 and either held buttons or rising edges */
    if (mode != 1 || (held != 0 && edges != 0 && held != edges))
    {
        GAME_DEBUG_FPRINTF(stderr, "V8: unsupported fullscreen movie arguments mode=%u mask=%08X\n", mode, mask);
        return 0;
    }
    if (!movie_data_path(path, src, sizeof(src)))
    {
        GAME_DEBUG_FPRINTF(stderr, "V8: invalid fullscreen movie path\n");
        return 0;
    }
    context.mask = mask;
    presentation.width = 320;
    presentation.height = 240;
    presentation.screen_x = game_options.scr_x;
    presentation.screen_y = game_options.scr_y;
    presentation.controllers = 3;
    presentation.skip_buttons = held | edges;
    presentation.skip_held = held != 0;
    presentation.context = &context;
    presentation.frame = video_game_frame;
    presentation.tick = video_game_tick;
    presentation.read_buttons = video_game_buttons;
    playback.presentation = &presentation;
    playback.preserve_vsync = 1;
    result = xport_fmv_play_configured(src, 0, 0, &playback);
    if (result < 0)
    {
        GAME_DEBUG_FPRINTF(stderr, "V8: fullscreen movie playback failed: %s\n", path);
        return 0;
    }
    return result == 1 || result == 2;
}
