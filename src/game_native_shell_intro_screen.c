#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "game_movie.h"
#include "xport_trace.h"
#include <stdio.h>
#include <stdlib.h>

void sub_80019E7C(uint32 flags);
uint32 sub_80015F80(uint32 path);
uint32 sub_80019034(uint32 asset, uint32 size);
void sub_8001A0AC(uint32 rectangle, uint32 color);
uint32 sub_80017160(void);
void sub_80019A58(uint32 object, uint32 text, uint32 rectangle, uint32 flags, uint32 incoming_s2, uint32 incoming_s3);
uint32 sub_800120D4(void);
uint32 sub_800190D8(uint32 object);

static void shell_intro_223C(uint32 base)
{
    sub_8001A0AC(base + 0x43C, 0);
}

static sint32 shell_intro_compose(void *context, const uint8 *rgb, uint32 width, uint32 height, uint32 number)
{
    uint32 *pixels = context;
    uint32 i, pixel, channel, component, value;
    PSX_RECT rectangle = {96, 112, 448, 160};
    if (width != 448 || height != 160)
        return 0;
    for (i = 0; i < 448 * 160; i += 2)
    {
        value = 0;
        for (pixel = 0; pixel < 2; ++pixel)
            for (channel = 0; channel < 3; ++channel)
            {
                component = (rgb[(i + pixel) * 3 + channel] + 4) >> 3;
                if (component > 31)
                    component = 31;
                value |= component << (pixel * 16 + channel * 5);
            }
        pixels[i / 2] = value;
    }
    if (LoadImagePSX(&rectangle, pixels) < 0)
        return 0;
    (void)sub_800120D4();
    SetDispMask(1);
    return 1;
}

static void shell_intro_movie(const char *path)
{
    char source[260];
    uint32 *pixels;
    XportFmvPresentation presentation = {0};
    XportFmvPlayback playback = {0};
    sint32 result;
    if (!v8_movie_data_path(path, source, sizeof(source)))
    {
        V8_DEBUG_FPRINTF(stderr, "V8: invalid logo movie path\n");
        return;
    }
    pixels = malloc(448 * 160 * 2);
    if (pixels == NULL)
    {
        V8_DEBUG_FPRINTF(stderr, "V8: logo movie allocation failed\n");
        return;
    }
    presentation.controllers = 3;
    presentation.skip_buttons = PADRdown | PADstart;
    presentation.context = pixels;
    presentation.compose = shell_intro_compose;
    playback.presentation = &presentation;
    playback.preserve_vsync = 1;
    playback.preserve_volume = 1;
    result = xport_fmv_play_configured(source, 90, 0, &playback);
    if (result < 0)
        V8_DEBUG_FPRINTF(stderr, "V8: logo movie playback failed: %d\n", result);
    else
        SetDispMask(1);
    free(pixels);
}

void sub_8010238C(uint32 base)
{
    uint32 asset, object, random, index, text;
    FUNCTION_MARKER(0x0000238C, "SHELL.DLL");
    SetDispMask(0);
    (void)sub_80019E7C(0);
    asset = sub_80015F80(base + 0x588);
    object = sub_80019034(asset, 0);
    shell_intro_223C(base);
    random = sub_80017160();
    index = (random * 11) >> 15;
    text = r_u32(base + 0x11D6C + (index << 2));
    /* Flags2 overwrite both coordinate carriers before their first use */
    sub_80019A58(object, text, base + 0x59C, 2, object, 0);
    shell_intro_movie((const char *)psx_addr(base + 0x5A4, 18));
    (void)sub_800190D8(object);
}

void sub_80045088(uint32 allocation);
uint32 sub_8001A24C(uint32 rectangle);
uint32 sub_8001A2AC(uint32 rectangle, uint32 x, uint32 y);
uint32 sub_800190A8(uint32 object);
uint32 sub_800126F0(void);
void v8_native_shell_bitmap_draw(uint32 base, uint32 asset, uint32 source_rectangle, uint32 destination_rectangle, uint32 flags);

static void v8_prompt_input_trace(uint32 cycle, uint32 frame, uint32 first, uint32 second)
{
#ifndef NDEBUG
    static uint32 previous_first = 0xFFFFFFFFu, previous_second = 0xFFFFFFFFu, rows;
    const char *path = getenv("V8_PROMPT_INPUT_TRACE");
    FILE *file;
    if (!path || !path[0] || rows >= 128u || (first == previous_first && second == previous_second))
        return;
    previous_first = first;
    previous_second = second;
    ++rows;
    file = fopen(path, "a");
    if (!file)
        return;
    V8_DEBUG_FPRINTF(file, "cycle=%u frame=%u first=%08X second=%08X host=%08X old=%08X producer=%u consumer=%u accept=%u\n", cycle, frame, first, second, xport_input_read(0), r_u32(0x800658D8u), r_u8(0x80065905u), r_u8(0x80065918u), ((first | second) & 0x08000000u) != 0u);
    fclose(file);
#endif
}

uint32 sub_801024BC(uint32 base)
{
    uint32 asset, saved_rectangle, cycle, object, font, first, second, frames;
    FUNCTION_MARKER(0x000024BCu, "SHELL.DLL");
    asset = sub_80015F80(base + 0x5B8u);
    SetDispMask(0);
    (void)sub_80019E7C(0u);
    v8_native_shell_bitmap_draw(base, asset, base + 0x108Cu, base + 0x108Cu, 0u);
    SetDispMask(1);
    sub_80045088(asset);
    saved_rectangle = sub_8001A24C(base + 0x11D98u);
    for (cycle = 0u; cycle < 30u; ++cycle)
    {
        font = r_u32(base + 0x13388u);
        asset = r_u32(font + 4u);
        object = sub_80019034(font + asset, 1u);
        w_u8(object + 4u, 0x7Cu);
        w_u8(object + 5u, 0x60u);
        w_u8(object + 6u, 0u);
        /* Flags4446 assign both coordinate carriers before use */
        sub_80019A58(object, base + 0x5C8u, base + 0x11D98u, 0x4446u, cycle, 0x80060000u);
        (void)sub_800190A8(object);
        for (frames = 0u; frames < 45u; ++frames)
        {
            (void)VSync(0);
            sub_800126F0();
            first = r_u32(0x80065930u);
            second = r_u32(0x80065934u);
            v8_prompt_input_trace(cycle, frames, first, second);
            if (((first | second) & 0x08000000u) != 0u)
                return 1u;
        }
        first = (uint32)(sint32)(sint16)r_u16(base + 0x11D98u);
        second = (uint32)(sint32)(sint16)r_u16(base + 0x11D9Au);
        (void)sub_8001A2AC(saved_rectangle, first, second);
        for (frames = 0u; frames < 15u; ++frames)
        {
            (void)VSync(0);
            sub_800126F0();
            first = r_u32(0x80065930u);
            second = r_u32(0x80065934u);
            v8_prompt_input_trace(cycle, frames, first, second);
            if (((first | second) & 0x08000000u) != 0u)
                return 1u;
        }
    }
    return 0u;
}
