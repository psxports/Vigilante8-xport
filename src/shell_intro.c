#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "asset_stream.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "movie.h"
#include "bitmap.h"
#include "shell_resources.h"
#include "xport_trace.h"

static void shell_intro_clear(void)
{
    video_draw_solid_rect(&shell_scr_rect, 0);
}

static sint32 shell_intro_compose(void *context, const uint8 *rgb, uint32 width, uint32 height, uint32 number)
{
    uint32 *pix = context;
    uint32 i, pixel, channel, component, val;
    PSX_RECT rect = {96, 112, 448, 160};
    if (width != 448 || height != 160)
        return 0;
    for (i = 0; i < 448 * 160; i += 2)
    {
        val = 0;
        for (pixel = 0; pixel < 2; ++pixel)
            for (channel = 0; channel < 3; ++channel)
            {
                component = (rgb[(i + pixel) * 3 + channel] + 4) >> 3;
                if (component > 31)
                    component = 31;
                val |= component << (pixel * 16 + channel * 5);
            }
        pix[i / 2] = val;
    }
    if (LoadImagePSX(&rect, pix) < 0)
        return 0;
    (void)input_poll();
    SetDispMask(1);
    return 1;
}

static void shell_intro_movie(const char *path)
{
    char src[260];
    uint32 *pix;
    XportFmvPresentation presentation = {0};
    XportFmvPlayback playback = {0};
    sint32 result;
    if (!movie_data_path(path, src, sizeof(src)))
    {
        GAME_DEBUG_FPRINTF(stderr, "V8: invalid logo movie path\n");
        return;
    }
    pix = malloc(448 * 160 * 2);
    if (pix == NULL)
    {
        GAME_DEBUG_FPRINTF(stderr, "V8: logo movie allocation failed\n");
        return;
    }
    presentation.controllers = 3;
    presentation.skip_buttons = PADRdown | PADstart;
    presentation.context = pix;
    presentation.compose = shell_intro_compose;
    playback.presentation = &presentation;
    playback.preserve_vsync = 1;
    playback.preserve_volume = 1;
    result = xport_fmv_play_configured(src, 90, 0, &playback);
    if (result < 0)
        GAME_DEBUG_FPRINTF(stderr, "V8: logo movie playback failed: %d\n", result);
    else
        SetDispMask(1);
    free(pix);
}

void shell_show_logo(void)
{
    FONT *object;
    uint32 random, idx;
    const uint8 *text;
    static const PSX_RECT quote_area = {0, 320, 640, 160};
    FUNCTION_MARKER(0x0000238C, "SHELL.DLL");
    SetDispMask(0);
    (void)video_setup_bitmap_disp(0);
    object = font_load_file("Shell\\Slogan.fnt", 0);
    shell_intro_clear();
    random = random_next();
    idx = (random * 11) >> 15;
    text = shell_quotes[idx];
    /* Flags2 overwrite both coordinate carriers before their first use */
    font_draw_aligned(object, text, &quote_area, 2, 0u, 0);
    shell_intro_movie("Video\\Luxoflux.str");
    (void)font_destroy(object);
}

static void prompt_input_trace(uint32 cycle, uint32 frame, uint32 pad_bits0, uint32 pad_bits1)
{
#ifndef NDEBUG
    static uint32 prev_pad_bits0 = 0xFFFFFFFFu, prev_pad_bits1 = 0xFFFFFFFFu, rows;
    const char *path = getenv("V8_PROMPT_INPUT_TRACE");
    FILE *file;
    if (!path || !path[0] || rows >= 128u || (pad_bits0 == prev_pad_bits0 && pad_bits1 == prev_pad_bits1))
        return;
    prev_pad_bits0 = pad_bits0;
    prev_pad_bits1 = pad_bits1;
    ++rows;
    file = xport_fopen(path, "a");
    if (!file)
        return;
    GAME_DEBUG_FPRINTF(file, "cycle=%u frame=%u first=%08X second=%08X host=%08X old=%08X producer=%u consumer=%u accept=%u\n", cycle, frame, pad_bits0, pad_bits1, xport_input_read(0), input_buttons.held, input_queue.producer, input_queue.consumer, ((pad_bits0 | pad_bits1) & 0x08000000u) != 0u);
    fclose(file);
#endif
}

uint32 shell_show_start_prompt(void)
{
    uint32 pad_bits0, pad_bits1;
    uint32 bitmap_bytes = 0u;
    uint8 *bitmap_data;
    VRAM_NODE *saved_rect;
    uint32 cycle;
    FONT *object;
    uint32 capture_x;
    uint32 capture_y;
    uint32 frames;
    FUNCTION_MARKER(0x000024BCu, "SHELL.DLL");
    bitmap_data = asset_read_file("Shell\\Legal.bs", &bitmap_bytes);
    if (bitmap_data == NULL)
        game_fatal("Shell\\Legal.bs");
    SetDispMask(0);
    (void)video_setup_bitmap_disp(0u);
    bitmap_draw(bitmap_data, bitmap_bytes, &shell_scr_rect, &shell_scr_rect, 0u);
    SetDispMask(1);
    free(bitmap_data);
    saved_rect = vram_save_rect(&shell_prompt_rect);
    for (cycle = 0u; cycle < 30u; ++cycle)
    {
        object = shell_font_create(SHELL_FONT_TITLE, 1u);
        object->tint.r = 0x7Cu;
        object->tint.g = 0x60u;
        object->tint.b = 0u;
        /* Flags4446 assign both coordinate carriers before use */
        font_draw_aligned(object, (const uint8 *)"PRESS START", &shell_prompt_rect, 0x4446u, cycle, 0x80060000u);
        (void)font_destroy(object);
        for (frames = 0u; frames < 45u; ++frames)
        {
            (void)VSync(0);
            input_poll();
            pad_bits0 = input_buttons.pad[0];
            pad_bits1 = input_buttons.pad[1];
            prompt_input_trace(cycle, frames, pad_bits0, pad_bits1);
            if (((pad_bits0 | pad_bits1) & 0x08000000u) != 0u)
                return 1u;
        }
        capture_x = (shell_prompt_rect.x);
        capture_y = (shell_prompt_rect.y);
        (void)vram_blit(saved_rect, capture_x, capture_y);
        for (frames = 0u; frames < 15u; ++frames)
        {
            (void)VSync(0);
            input_poll();
            pad_bits0 = input_buttons.pad[0];
            pad_bits1 = input_buttons.pad[1];
            prompt_input_trace(cycle, frames, pad_bits0, pad_bits1);
            if (((pad_bits0 | pad_bits1) & 0x08000000u) != 0u)
                return 1u;
        }
    }
    return 0u;
}
