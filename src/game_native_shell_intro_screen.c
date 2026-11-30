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

static uint32 shell_intro_rgb15(const uint8 *rgb)
{
    uint32 channel, component, value = 0;
    for (channel = 0; channel < 3; ++channel)
    {
        component = (rgb[channel] + 4) >> 3;
        if (component > 31)
            component = 31;
        value |= component << (channel * 5);
    }
    return value;
}

static void shell_intro_movie(const char *path)
{
    enum
    {
        RGB_BYTES = 320 * 240 * 3,
        PIXELS = 448 * 160
    };

    char source[260];
    uint8 *storage, *rgb[2];
    uint32 *pixels, incoming = 1, pending = 0, held_number, first, second, i;
    XportFmvFrame frame;
    PSX_RECT rectangle = {96, 112, 448, 160};
    sint32 result;
    if (!v8_movie_data_path(path, source, sizeof(source)))
    {
        V8_DEBUG_FPRINTF(stderr, "V8: invalid logo movie path\n");
        return;
    }
    storage = malloc(2 * RGB_BYTES + PIXELS * 2);
    if (storage == NULL)
    {
        V8_DEBUG_FPRINTF(stderr, "V8: logo movie allocation failed\n");
        return;
    }
    rgb[0] = storage;
    rgb[1] = storage + RGB_BYTES;
    pixels = (uint32 *)(storage + 2 * RGB_BYTES);
    result = xport_fmv_open(source);
    if (result <= 0)
    {
        V8_DEBUG_FPRINTF(stderr, "V8: logo movie open failed: %d\n", result);
        free(storage);
        return;
    }
    do
    {
        result = xport_fmv_next(rgb[pending], RGB_BYTES, &frame);
        if (result == 0)
        {
            psx_native_poll_events();
            (void)VSync(0);
        }
    } while (result == 0);
    if (result == 1 && frame.width == 448 && frame.height == 160)
    {
        held_number = frame.number;
        (void)SetDispMask(1);
        for (;;)
        {
            (void)sub_800120D4();
            first = r_u32(0x80065930);
            second = r_u32(0x80065934);
            if (((first | second) & 0x840) != 0)
                break;
            do
            {
                result = xport_fmv_next(rgb[incoming], RGB_BYTES, &frame);
                if (result == 0)
                {
                    psx_native_poll_events();
                    (void)VSync(0);
                }
            } while (result == 0);
            if (result != 1)
            {
                if (result < 0)
                    V8_DEBUG_FPRINTF(stderr, "V8: logo movie frame failed: %d\n", result);
                break;
            }
            if (frame.number < held_number)
                break;
            if (frame.width != 448 || frame.height != 160)
            {
                V8_DEBUG_FPRINTF(stderr, "V8: unsupported logo movie geometry: %u x %u\n", frame.width, frame.height);
                break;
            }
            for (i = 0; i < PIXELS; i += 2)
            {
                first = shell_intro_rgb15(rgb[pending] + i * 3);
                second = shell_intro_rgb15(rgb[pending] + (i + 1) * 3);
                pixels[i / 2] = first | (second << 16);
            }
            (void)LoadImagePSX(&rectangle, pixels);
            held_number = frame.number;
            pending = incoming;
            incoming = 1 - incoming;
        }
    }
    else
    {
        V8_DEBUG_FPRINTF(stderr, "V8: logo movie has no valid initial frame: %d\n", result);
    }
    xport_fmv_close();
    free(storage);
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
