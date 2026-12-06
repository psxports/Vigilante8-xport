#include <string.h>

#include "game.h"
#include "psx_gpu.h"
#include "transition.h"
#include "xport_trace.h"

enum
{
    TRANSITION_TILE_COUNT = 300
};

typedef struct TRANSITION
{
    POLY_FT4 packets[2][TRANSITION_TILE_COUNT];
    uint32 rotation;
    uint32 ticks;
    uint32 complete;
    uint32 active;
} TRANSITION;

static TRANSITION transition;
static sint32 packets_registered;

void transition_reset(void)
{
    transition.rotation = 0;
    transition.ticks = 0;
    transition.complete = 0;
    transition.active = 0;
}

static void transition_prepare(uint32 mode)
{
    DISPENV disp = {0};
    DRAWENV draw = {0};
    POLY_FT4 poly = {0};
    POLY_FT4 *tile;
    PSX_RECT rect = {0, 0, 320, 240};
    uint32 x, y, buffer, page, idx;
    FUNCTION_MARKER(0x80016024, "SLUS_005.10");
    SetDefDispEnv(&disp, 640, 0, 320, 240);
    disp.screen.x = game_options.scr_x;
    disp.screen.y = game_options.scr_y;
    if (mode != 0)
    {
        SetDefDrawEnv(&draw, 640, 0, 320, 240);
        draw.isbg = 1;
        (void)PutDrawEnvNative(&draw);
        setPolyFT4(&poly);
        poly.rgbc.code = 0x2D;
        for (x = 0; x < 320; x += 64)
        {
            page = (x >> 5) & 15;
            poly.p[1].attr = page | 0x100;
            poly.p[0].uv.u = 0;
            poly.p[0].uv.v = 0;
            poly.p[1].uv.u = 128;
            poly.p[1].uv.v = 0;
            poly.p[2].uv.u = 0;
            poly.p[2].uv.v = 255;
            poly.p[3].uv.u = 128;
            poly.p[3].uv.v = 255;
            poly.p[0].xy.x = x;
            poly.p[0].xy.y = 0;
            poly.p[1].xy.x = x + 64;
            poly.p[1].xy.y = 0;
            poly.p[2].xy.x = x;
            poly.p[2].xy.y = 128;
            poly.p[3].xy.x = x + 64;
            poly.p[3].xy.y = 128;
            DrawPrimNative(&poly, sizeof(poly));
            poly.p[2].uv.v = 224;
            poly.p[3].uv.v = 224;
            poly.p[1].attr = page | 0x110;
            poly.p[0].uv.u = 0;
            poly.p[0].uv.v = 0;
            poly.p[1].uv.u = 128;
            poly.p[1].uv.v = 0;
            poly.p[2].uv.u = 0;
            poly.p[3].uv.u = 128;
            poly.p[0].xy.x = x;
            poly.p[0].xy.y = 128;
            poly.p[1].xy.x = x + 64;
            poly.p[1].xy.y = 128;
            poly.p[2].xy.x = x;
            poly.p[2].xy.y = 240;
            poly.p[3].xy.x = x + 64;
            poly.p[3].xy.y = 240;
            DrawPrimNative(&poly, sizeof(poly));
        }
    }
    else
        MoveImage(&rect, 640, 0);
    if (!packets_registered)
    {
        if (!gpu_register_packet_range(transition.packets, sizeof(transition.packets)))
            game_fatal("Cannot register transition packets");
        packets_registered = 1;
    }
    memset(transition.packets, 0, sizeof(transition.packets));
    transition.rotation = 0;
    transition.ticks = 0;
    transition.complete = 0;
    for (buffer = 0; buffer < 2; ++buffer)
        for (y = 0; y < 240; y += 16)
            for (x = 0; x < 320; x += 16)
            {
                tile = &transition.packets[buffer][(y / 16) * 20 + x / 16];
                setPolyFT4(tile);
                tile->p[1].attr = (((x + 640) & 1023) >> 6) | 0x100;
                tile->rgbc.r = 128;
                tile->rgbc.g = 128;
                tile->rgbc.b = 128;
                tile->p[0].uv.u = x & 63;
                tile->p[0].uv.v = y;
                tile->p[1].uv.u = (x & 63) + (x == 304 ? 15 : 16);
                tile->p[1].uv.v = y;
                tile->p[2].uv.u = x & 63;
                tile->p[2].uv.v = y + (y == 224 ? 15 : 16);
                tile->p[3].uv.u = (x & 63) + (x == 304 ? 15 : 16);
                tile->p[3].uv.v = y + (y == 224 ? 15 : 16);
                tile->p[0].xy.x = x;
                tile->p[0].xy.y = y;
                tile->p[1].xy.x = x + 16;
                tile->p[1].xy.y = y;
                tile->p[2].xy.x = x;
                tile->p[2].xy.y = y + 16;
                tile->p[3].xy.x = x + 16;
                tile->p[3].xy.y = y + 16;
            }
    geometry_set_offset(160, 120);
    geometry_set_proj(256);
    (void)PutDispEnv(&disp);
    idx = video_state.ot_buffer_idx;
    (void)PutDrawEnv(&video_state.draw_env[idx]);
}

void transition_start(uint32 mode)
{
    PsxInterruptCallback callback;
    FUNCTION_MARKER(0x80016678, "SLUS_005.10");
    XASSERT(!transition.active);
    vram_destroy();
    transition_prepare(mode);
    transition.active = 1;
    callback = psx_bios_vsync_callback(transition_render_frame);
    frame_callbacks.transition_prev = callback;
    video_state.draw_env[1].isbg = 1;
    video_state.draw_env[0].isbg = 1;
}

void transition_render_frame(void)
{
    uint32 idx, val, rotation_word, brightness, result;
    POLY_FT4 *poly;
    PsxInterruptCallback callback;
    sint32 x, y;
    uint8 shade;
    SVECTOR rotation = {0};
    MATRIX matrix = {0};
    FUNCTION_MARKER(0x80016364, "SLUS_005.10");
    idx = video_state.ot_buffer_idx;
    XASSERT(idx < 2);
    poly = transition.packets[idx];
    rotation.vx = (sint16)transition.rotation;
    val = transition.rotation;
    rotation.vy = (sint16)(val << 1);
    val = transition.ticks;
    brightness = 128 - val;
    if ((sint32)brightness <= 0)
        brightness = 0;
    shade = brightness;
    idx = video_state.ot_buffer_idx;
    (void)PutDrawEnv(&video_state.draw_env[idx]);
    idx = video_state.ot_buffer_idx;
    (void)PutDispEnv(&video_state.disp_env[idx]);
    (void)RotMatrixYXZ(&rotation, &matrix);
    SetRotMatrix(&matrix);
    val = transition.ticks;
    xport_gte_write_control(5, -val);
    xport_gte_write_control(6, -val);
    xport_gte_write_control(7, (val << 2) + 256);
    (void)video_swap_buffer();
    for (y = -120; y < 120; y += 16)
        for (x = -160; x < 160; x += 16)
        {
            xport_gte_write_data(0, ((uint32)y << 16) | (uint16)x);
            xport_gte_write_data(1, 0);
            xport_gte_write_data(2, ((uint32)y << 16) | (uint16)(x + 16));
            xport_gte_write_data(3, 0);
            xport_gte_write_data(4, ((uint32)(y + 16) << 16) | (uint16)x);
            xport_gte_write_data(5, 0);
            xport_gte_execute(0x00280030);
            poly->rgbc.r = shade;
            poly->rgbc.g = shade;
            poly->rgbc.b = shade;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            xport_gte_write_data(0, ((uint32)(y + 16) << 16) | (uint16)(x + 16));
            xport_gte_write_data(1, 0);
            xport_gte_execute(0x00180001);
            poly->p[3].xy.xy = xport_gte_read_data(14);
            AddPrim(video_state.ordering, poly);
            ++poly;
        }
    DrawOTag(video_state.ordering);
    val = transition.ticks;
    rotation_word = transition.rotation;
    callback = frame_callbacks.transition_prev;
    val += 1;
    rotation_word += 34;
    transition.ticks = val;
    result = (sint32)val >= 128;
    transition.rotation = rotation_word;
    transition.complete = result;
    if (callback != NULL)
        callback();
}

void transition_stop(uint32 wait)
{
    uint32 val, idx;
    DRAWENV *environment;
    PsxInterruptCallback prev;
    FUNCTION_MARKER(0x800165CC, "SLUS_005.10");
    if (transition.active)
    {
        if (wait == 0)
        {
            val = transition.complete;
            if (val == 0)
            {
                do
                {
                    (void)VSync(-1);
                    val = transition.complete;
                    if (val != 0)
                        break;
                } while (wait == 0);
            }
        }
        prev = frame_callbacks.transition_prev;
        (void)psx_bios_vsync_callback(prev);
        idx = video_state.ot_buffer_idx;
        environment = &video_state.draw_env[1u - idx];
        (void)PutDrawEnv(environment);
        transition.active = 0;
        video_state.draw_env[1].isbg = 0;
        video_state.draw_env[0].isbg = 0;
    }
}
