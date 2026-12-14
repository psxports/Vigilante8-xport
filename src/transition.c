#include <string.h>

#include "game.h"
#include "hd.h"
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
    uint32 rot;
    uint32 ticks;
    uint32 complete;
    uint32 active;
} TRANSITION;

static TRANSITION transition;
static sint32 packets_registered;
static HD_CLOCK transition_clock;
static uint32 transition_steps;
static sint32 transition_hd;
static float transition_previous;

void transition_reset(void)
{
    transition.rot = 0;
    transition.ticks = 0;
    transition.complete = 0;
    transition.active = 0;
    transition_steps = 0;
    transition_previous = 0;
    hd_transition_clear();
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
        PutDrawEnvNative(&draw);
        setPolyFT4(&poly);
        poly.rgbc.code = 0x2D;
        for (x = 0; x < 320; x += 64)
        {
            page = x >> 5 & 15;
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
            XASSERT(0 && "Cannot register transition packets");
        packets_registered = 1;
    }
    memset(transition.packets, 0, sizeof(transition.packets));
    transition.rot = 0;
    transition.ticks = 0;
    transition.complete = 0;
    for (buffer = 0; buffer < 2; ++buffer)
    {
        for (y = 0; y < 240; y += 16)
        {
            for (x = 0; x < 320; x += 16)
            {
                tile = &transition.packets[buffer][y / 16 * 20 + x / 16];
                setPolyFT4(tile);
                tile->p[1].attr = (x + 640 & 1023) >> 6 | 0x100;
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
        }
    }
    geometry_set_offset(160, 120);
    geometry_set_proj(256);
    PutDispEnv(&disp);
    idx = video_state.ot_buffer_idx;
    PutDrawEnv(&video_state.draw_env[idx]);
}

void transition_start(uint32 mode)
{
    FUNCTION_MARKER(0x80016678, "SLUS_005.10");
    XASSERT(!transition.active);
    vram_destroy();
    gpu_frame_begin();
    gpu_set_raster(1);
    transition_prepare(mode);
    gpu_frame_end();
    transition.active = 1;
    transition_steps = 0;
    transition_previous = 0;
    transition_hd = xport_hd != 0;
    gpu_set_raster(!transition_hd);
    hd_clock_reset(&transition_clock, xport_frame(), 1);
    video_state.draw_env[1].isbg = 1;
    video_state.draw_env[0].isbg = 1;
}

void transition_render_frame(void)
{
    uint32 idx, val, brightness;
    POLY_FT4 *poly;
    sint32 x, y;
    uint8 shade;
    SVECTOR rot = {0};
    MATRIX matrix = {0};
    FUNCTION_MARKER(0x80016364, "SLUS_005.10");
    idx = video_state.ot_buffer_idx;
    XASSERT(idx < 2);
    poly = transition.packets[idx];
    rot.vx = (sint16)transition.rot;
    rot.vy = (sint16)(transition.rot << 1);
    brightness = 128 - transition.ticks;
    if ((sint32)brightness <= 0)
        brightness = 0;
    shade = brightness;
    idx = video_state.ot_buffer_idx;
    PutDrawEnv(&video_state.draw_env[idx]);
    idx = video_state.ot_buffer_idx;
    PutDispEnv(&video_state.disp_env[idx]);
    RotMatrixYXZ(&rot, &matrix);
    SetRotMatrix(&matrix);
    val = transition.ticks;
    xport_gte_write_control(5, 0 - val);
    xport_gte_write_control(6, 0 - val);
    xport_gte_write_control(7, (val << 2) + 256);
    video_swap_buffer();
    for (y = -120; y < 120; y += 16)
    {
        for (x = -160; x < 160; x += 16)
        {
            xport_gte_write_data(0, (uint32)y << 16 | (uint16)x);
            xport_gte_write_data(1, 0);
            xport_gte_write_data(2, (uint32)y << 16 | (uint16)(x + 16));
            xport_gte_write_data(3, 0);
            xport_gte_write_data(4, (uint32)(y + 16) << 16 | (uint16)x);
            xport_gte_write_data(5, 0);
            xport_gte_execute(0x00280030);
            poly->rgbc.r = shade;
            poly->rgbc.g = shade;
            poly->rgbc.b = shade;
            poly->p[0].xy.xy = xport_gte_read_data(12);
            poly->p[1].xy.xy = xport_gte_read_data(13);
            poly->p[2].xy.xy = xport_gte_read_data(14);
            xport_gte_write_data(0, (uint32)(y + 16) << 16 | (uint16)(x + 16));
            xport_gte_write_data(1, 0);
            xport_gte_execute(0x00180001);
            poly->p[3].xy.xy = xport_gte_read_data(14);
            AddPrim(video_state.ordering, poly);
            ++poly;
        }
    }
    DrawOTag(video_state.ordering);
}

static void transition_draw_og(void)
{
    uint32 idx = video_state.ot_buffer_idx;
    PSX_RECT source = video_state.draw_env[idx].clip;
    transition_render_frame();
    if (MoveImage(&source, video_state.disp_env[idx].disp.x, video_state.disp_env[idx].disp.y) != 0)
        XASSERT(0);
}

static sint32 transition_present(sint32 loading)
{
    uint64 field;
    uint32 due, step;
    sint32 reset, changed, selected;
    float fraction, phase;
    if (!transition.active || loading && transition.complete)
        return 1;
    gpu_frame_begin();
    psx_native_poll_events();
    gpu_frame_end();
    selected = xport_hd != 0;
    changed = selected != transition_hd;
    transition_hd = selected;
    gpu_set_raster(!selected);
    field = xport_frame();
    if (changed)
        hd_clock_reset(&transition_clock, field, 1);
    due = hd_clock_due(&transition_clock, field, &reset);
    if (loading && due == 0 && !changed)
        return 1;
    gpu_frame_begin();
    for (step = 0; step < due && !transition.complete; ++step)
    {
        transition_previous = (float)transition.ticks;
        transition.ticks = transition_steps;
        transition.rot = transition.ticks * 34;
        if (selected)
            transition_render_frame();
        else
            transition_draw_og();
        ++transition_steps;
        transition.complete = transition_steps >= 128;
        hd_clock_step(&transition_clock);
    }
    if (reset || changed)
        transition_previous = (float)transition.ticks;
    if (changed && !selected && step == 0 && transition_steps != 0)
        transition_draw_og();
    gpu_frame_end();
    if (!selected)
        return gpu_present();
    fraction = xport_frame_fract(&field);
    phase = transition_previous + ((float)transition.ticks - transition_previous) * hd_clock_phase(&transition_clock, field, fraction);
    if (transition.complete)
        phase = 128;
    return hd_transition_present(phase);
}

void transition_poll(void)
{
    if (!transition_present(1))
        XASSERT(0);
}

void transition_stop(uint32 wait)
{
    uint32 idx;
    DRAWENV *environment;
    FUNCTION_MARKER(0x800165CC, "SLUS_005.10");
    if (transition.active)
    {
        if (wait == 0)
        {
            while (!transition.complete)
            {
                if (!transition_present(0))
                {
                    XASSERT(0);
                    break;
                }
            }
        }
        idx = video_state.ot_buffer_idx;
        environment = &video_state.draw_env[1 - idx];
        PutDrawEnv(environment);
        transition.active = 0;
        video_state.draw_env[1].isbg = 0;
        video_state.draw_env[0].isbg = 0;
        hd_transition_clear();
    }
}
