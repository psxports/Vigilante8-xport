#include <stdlib.h>

#include "game.h"
#include "screen_capture.h"

static PSX_RECT *capture_rect(VRAM_NODE *allocation)
{
    return &allocation->area;
}

SCREEN_CAPTURE *scr_capture_create(const PSX_RECT *rect, uint32 x, uint32 y, uint32 color)
{
    SCREEN_CAPTURE *capture;
    PSX_RECT *saved, *working;
    DRAWENV environment;
    uint32 width = (rect->w);
    uint32 height = (rect->h);
    FUNCTION_MARKER(0x8001A2CCu, "SLUS_005.10");
    capture = (SCREEN_CAPTURE *)calloc(1, sizeof(*capture));
    XASSERT(capture != NULL);
    if (capture == NULL)
        abort();
    capture->src_x = rect->x;
    capture->src_y = rect->y;
    capture->viewport_x = x;
    capture->viewport_y = y;
    capture->saved = vram_allocate(width, height, 64u, 1u, 64u, 1u);
    saved = capture_rect(capture->saved);
    SetDefDrawEnv(&environment, saved->x, saved->y, rect->w, rect->h);
    environment.dfe = 1u;
    if ((sint32)color < 0)
    {
        capture->working = vram_allocate(width, height, 1u, 1u, 1u, 1u);
        SetDrawEnv(&capture->environment, &environment);
        working = capture_rect(capture->working);
        MoveImage((PSX_RECT *)rect, working->x, working->y);
    }
    else
    {
        environment.isbg = 1u;
        environment.r0 = (uint8)color;
        environment.g0 = (uint8)(color >> 8);
        environment.b0 = (uint8)(color >> 16);
        SetDrawEnv(&capture->environment, &environment);
    }
    return capture;
}

void scr_capture_draw(SCREEN_CAPTURE *capture, uint32 disp)
{
    PSX_RECT *saved, *working;
    FUNCTION_MARKER(0x8001A4F8u, "SLUS_005.10");
    if (disp != 0u)
        scr_capture_restore(capture);
    if (capture->working != 0u)
    {
        working = capture_rect(capture->working);
        saved = capture_rect(capture->saved);
        MoveImage(working, saved->x, saved->y);
    }
    DrawPrimNative(&capture->environment, sizeof(capture->environment));
    geometry_set_offset(capture->viewport_x, capture->viewport_y);
}

uint32 scr_capture_restore(const SCREEN_CAPTURE *capture)
{
    FUNCTION_MARKER(0x8001A584u, "SLUS_005.10");
    return MoveImage(capture_rect(capture->saved), capture->src_x, capture->src_y);
}

uint32 scr_capture_destroy(SCREEN_CAPTURE *capture, uint32 result)
{
    FUNCTION_MARKER(0x8001A4ACu, "SLUS_005.10");
    if (capture->working != 0u)
        result = vram_release(capture->working, result);
    result = vram_release(capture->saved, result);
    free(capture);
    return result;
}
