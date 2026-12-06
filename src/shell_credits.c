#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "object_lifecycle.h"
#include "game.h"
#include "shell_resources.h"
#include "movie.h"
#include "bitmap.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "psx_gpu.h"
#include "asset_stream.h"
#include "xport_trace.h"

static uint32 credits_rgb15(const uint8 *rgb)
{
    uint32 channel, val = 0, component;
    for (channel = 0; channel < 3; ++channel)
    {
        component = (rgb[channel] + 4u) >> 3;
        if (component > 31)
            component = 31;
        val |= component << (channel * 5);
    }
    return val;
}

static sint32 credits_preview(const PSX_RECT pages[2], VRAM_NODE *const handles[2], uint32 *input)
{
    uint32 pix0, pix1;

    enum
    {
        RGB_BYTES = 320 * 240 * 3,
        PIXELS = 320 * 240
    };

    uint8 *storage, *rgb[2];
    uint32 *pix, incoming = 0, pending = 0, slot = 0, i, pad_bits0, pad_bits1;
    XportFmvFrame frame, held;
    PSX_RECT rect;
    sint32 result, have_frame = 0, have_input = 0;
    storage = (uint8 *)malloc(2 * RGB_BYTES + PIXELS * 2);
    if (storage == NULL)
    {
        GAME_DEBUG_FPRINTF(stderr, "Credits preview allocation failed\n");
        return 0;
    }
    rgb[0] = storage;
    rgb[1] = storage + RGB_BYTES;
    pix = (uint32 *)(storage + 2 * RGB_BYTES);
    result = xport_fmv_open("DATA/VIDEO/CREDITS.STR");
    if (result <= 0)
    {
        GAME_DEBUG_FPRINTF(stderr, "Credits preview open failed: %d\n", result);
        free(storage);
        return 0;
    }
    for (;;)
    {
        result = xport_fmv_next(rgb[incoming], RGB_BYTES, &frame);
        if (result == 0)
        {
            psx_native_poll_events();
            continue;
        }
        if (result != 1)
        {
            if (result < 0)
                GAME_DEBUG_FPRINTF(stderr, "Credits preview frame failed: %d\n", result);
            break;
        }
        if (frame.width != 320 || frame.height != 240)
        {
            GAME_DEBUG_FPRINTF(stderr, "Credits preview has unsupported geometry: %u x %u\n", frame.width, frame.height);
            break;
        }
        if (have_frame)
        {
            // The original advance validates its lookahead before returning a page
            if (frame.number < held.number)
                break;
            for (i = 0; i < PIXELS; i += 2)
            {
                pix0 = credits_rgb15(rgb[pending] + i * 3);
                pix1 = credits_rgb15(rgb[pending] + (i + 1) * 3);
                pix[i / 2] = pix0 | (pix1 << 16);
            }
            slot = 1 - slot;
            rect = pages[slot];
            (void)LoadImagePSX(&rect, pix);
            (void)vram_blit(handles[slot], 272, 96);
            (void)input_poll();
            pad_bits0 = input_buttons.pad[0];
            pad_bits1 = input_buttons.pad[1];
            *input = pad_bits0 | pad_bits1;
            have_input = 1;
            if ((*input & 0xFFFF0000u) != 0)
                break;
        }
        held = frame;
        pending = incoming;
        incoming = 1 - incoming;
        have_frame = 1;
    }
    xport_fmv_close();
    free(storage);
    return have_input;
}

uint32 shell_show_credits(void)
{
    FONT *font;
    VRAM_NODE *handles[2];
    uint32 input = 0u;
    uint32 pad_bits0;
    uint32 pad_bits1;
    uint32 val;
    PSX_RECT pages[2];
    FUNCTION_MARKER(0x0000BFA4u, "SHELL.DLL");
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    font->tint.r = 50;
    font->tint.g = 115;
    font->tint.b = 100;
    font_draw_aligned(font, shell_menu_text.credits_title, &shell_options_layout.title, 2, 1, 0);
    (void)font_destroy(font);
    do
    {
        handles[0] = vram_allocate(320, 240, 1, 1, 1, 1);
        handles[1] = vram_allocate(320, 240, 1, 1, 1, 1);
        pages[1].x = handles[1]->area.x;
        pages[0].x = handles[0]->area.x;
        pages[0].y = handles[0]->area.y;
        pages[1].y = handles[1]->area.y;
        pages[0].w = pages[1].w = 320;
        pages[0].h = pages[1].h = 240;
        if (!credits_preview(pages, handles, &input))
        {
            input_poll();
            pad_bits0 = input_buttons.pad[0];
            pad_bits1 = input_buttons.pad[1];
            input = pad_bits0 | pad_bits1;
        }
        val = vram_release(handles[0], 0);
        (void)vram_release(handles[1], val);
    } while ((input & 0x58D00000u) == 0);
    (void)audio_start_effect(1, shell_session.sound_bank, 0);
    if ((input & 0x08400000u) == 0)
        return 0;
    (void)game_movie_play("Video\\Credits.str", 1, 0x08400000u);
    (void)audio_start_effect(1, shell_session.sound_bank, 0);
    return 0xFFFFFFFFu;
}
