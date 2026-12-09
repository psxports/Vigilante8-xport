#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "video.h"
#include "psx_gpu.h"
#include "game.h"
#include "xport_trace.h"
#include "psx.h"
#include "psx_press.h"

VIDEO_STATE video_state;

enum
{
    VIDEO_ORDERING_ACTIVE_WORDS = 4096,
    VIDEO_ORDERING_STORAGE_WORDS = 17 * 1024 / sizeof(uint32)
};

static uint32 ordering_tables[2][VIDEO_ORDERING_STORAGE_WORDS];
static sint32 ordering_tables_registered;

typedef struct VIDEO_ORDERING_COPY
{
    uint32 tag, command;
    XY src, dst;
    uint16 width, height;
} VIDEO_ORDERING_COPY;

static VIDEO_ORDERING_COPY ordering_copy = {0, 0x80000000, {0}, {0}, 2, 1};
static sint32 ordering_copy_registered;

typedef struct VIDEO_DEFERRED_ALLOCATION
{
    void *allocation;
    struct VIDEO_DEFERRED_ALLOCATION *next;
} VIDEO_DEFERRED_ALLOCATION;

static struct
{
    VIDEO_DEFERRED_ALLOCATION *head;
    VIDEO_DEFERRED_ALLOCATION *tail;
} deferred_allocations[2];

void video_defer_packets(void *allocation)
{
    VIDEO_DEFERRED_ALLOCATION *node;
    uint32 idx = video_state.ot_buffer_idx;
    FUNCTION_MARKER(0x800118B4, "SLUS_005.10");
    XASSERT(idx < 2u);
    node = (VIDEO_DEFERRED_ALLOCATION *)malloc(sizeof(*node));
    XASSERT(node != NULL);

    node->allocation = allocation;
    node->next = NULL;
    if (deferred_allocations[idx].tail != NULL)
        deferred_allocations[idx].tail->next = node;
    else
        deferred_allocations[idx].head = node;
    deferred_allocations[idx].tail = node;
}

void video_release_deferred(uint32 idx)
{
    VIDEO_DEFERRED_ALLOCATION *node, *next;
    FUNCTION_MARKER(0x80011914, "SLUS_005.10");
    XASSERT(idx < 2u);
    node = deferred_allocations[idx].head;
    while (node != NULL)
    {
        next = node->next;
        gpu_packet_free(node->allocation);
        free(node);
        node = next;
    }
    deferred_allocations[idx].head = NULL;
    deferred_allocations[idx].tail = NULL;
}

void video_discard_deferred(void)
{
    VIDEO_DEFERRED_ALLOCATION *node, *next;
    uint32 idx;
    for (idx = 0; idx < 2; ++idx)
    {
        node = deferred_allocations[idx].head;
        while (node != NULL)
        {
            next = node->next;
            gpu_packet_free(node->allocation);
            free(node);
            node = next;
        }
        deferred_allocations[idx].head = NULL;
        deferred_allocations[idx].tail = NULL;
    }
}

void video_ordering_reset(void)
{
    memset(ordering_tables, 0, sizeof(ordering_tables));
    video_state.ordering = NULL;
}

uint32 *video_ordering_try_slot(uint32 *origin, sint64 displacement)
{
    uintptr relative;
    sint64 idx;
    uint32 buffer;
    if (origin == &video_state.overlay_ordering)
        return displacement == 0 ? origin : NULL;
    for (buffer = 0; buffer < 2; ++buffer)
    {
        relative = (uintptr)origin - (uintptr)ordering_tables[buffer];
        if (relative >= sizeof(ordering_tables[buffer]) || (relative & 3) != 0u)
            continue;
        idx = (sint64)(relative / sizeof(uint32));
        if (displacement < -idx || displacement >= VIDEO_ORDERING_STORAGE_WORDS - idx)
            return NULL;
        return &ordering_tables[buffer][(size_t)(idx + displacement)];
    }
    return NULL;
}

uint32 *video_ordering_slot(uint32 *origin, sint64 displacement)
{
    uint32 *slot = video_ordering_try_slot(origin, displacement);
    XASSERT(slot != NULL);
    return slot;
}

void video_swap_buffer(void)
{
    FUNCTION_MARKER(0x80011A10, "SLUS_005.10");
    video_select_buffer(1 - video_state.ot_buffer_idx);
}

void video_select_buffer(uint32 idx)
{
    uint32 *table;
    FUNCTION_MARKER(0x800119C0, "SLUS_005.10");
    XASSERT(idx < 2u);
    if (!ordering_tables_registered)
    {
        if (!gpu_register_packet_range(ordering_tables, sizeof(ordering_tables)))
            XASSERT(0);
        ordering_tables_registered = 1;
    }
    table = ordering_tables[idx];
    video_state.ot_buffer_idx = idx;
    video_state.ordering = table;
    if (!ordering_copy_registered)
    {
        if (!gpu_register_packet_range(&ordering_copy, sizeof(ordering_copy)) || !gpu_register_packet_range((void *)gpu_dma_nop_terminator, sizeof(gpu_dma_nop_terminator)))
            XASSERT(0);
        ordering_copy.tag = 0x04000000 | gpu_packet_link((uintptr)gpu_dma_nop_terminator);
        ordering_copy_registered = 1;
    }
    ClearOTagR(table, VIDEO_ORDERING_ACTIVE_WORDS);
    table[0] = gpu_packet_link((uintptr)&ordering_copy);
    video_release_deferred(idx);
}

void video_draw_solid_rect(const PSX_RECT *rect, uint32 color)
{
    TILE packet;
    FUNCTION_MARKER(0x8001A0AC, "SLUS_005.10");
    packet.tag = 0x03000000;
    packet.rgbc.code = 0x60;
    packet.rgbc.r = (uint8)color;
    packet.rgbc.g = (uint8)(color >> 8);
    packet.rgbc.b = (uint8)(color >> 16);
    packet.p[0].x = rect->x;
    packet.p[0].y = rect->y;
    packet.w = rect->w;
    packet.h = rect->h;
    DrawPrimNative(&packet, sizeof(packet));
}

void video_draw_blended_rect(const PSX_RECT *rect, uint32 color)
{
    TILE packet = {0};
    FUNCTION_MARKER(0x8001A11C, "SLUS_005.10");
    packet.tag = 3 << 24;
    packet.rgbc.code = 0x62;
    packet.rgbc.r = color;
    packet.rgbc.g = color >> 8;
    packet.rgbc.b = color >> 16;
    if (rect != NULL)
    {
        packet.p[0].x = rect->x;
        packet.p[0].y = rect->y;
        packet.w = rect->w;
        packet.h = rect->h;
    }
    else
    {
        packet.w = 640;
        packet.p[0].y = 0;
        packet.p[0].x = 0;
        packet.h = 511;
    }
    DrawPrimNative(&packet, sizeof(packet));
}

void video_draw_line(uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 color)
{
    LINE_F2 packet;
    FUNCTION_MARKER(0x80019F44, "SLUS_005.10");
    packet.tag = 0x03000000;
    packet.rgbc.code = 64;
    packet.p[0].x = (uint16)x0;
    packet.p[0].y = (uint16)y0;
    packet.p[1].x = (uint16)x1;
    packet.p[1].y = (uint16)y1;
    packet.rgbc.r = (uint8)color;
    packet.rgbc.g = (uint8)(color >> 8);
    packet.rgbc.b = (uint8)(color >> 16);
    DrawPrimNative(&packet, sizeof(packet));
}

void video_draw_border(const PSX_RECT *rect, uint32 color)
{
    FUNCTION_MARKER(0x80019F9C, "SLUS_005.10");
    LINE_F4 packet;
    uint32 a;
    uint32 b;
    uint32 x;
    uint32 y;
    packet.tag = 0x06000000;
    packet.rgbc.code = 0x4C;
    packet.pad = 0x55555555;
    packet.rgbc.r = color;
    packet.rgbc.g = color >> 8;
    packet.rgbc.b = color >> 16;
    packet.p[0].x = rect->x;
    packet.p[0].y = rect->y;
    a = (uint16)rect->x;
    b = (uint16)rect->w;
    packet.p[1].x = a + b - 1;
    packet.p[1].y = rect->y;
    a = (uint16)rect->x;
    b = (uint16)rect->w;
    packet.p[2].x = a + b - 1;
    a = (uint16)rect->y;
    b = (uint16)rect->h;
    packet.p[2].y = a + b - 1;
    packet.p[3].x = rect->x;
    a = (uint16)rect->y;
    b = (uint16)rect->h;
    packet.p[3].y = a + b - 1;
    DrawPrimNative(&packet, sizeof(packet));
    x = rect->x;
    y = rect->y;
    video_draw_line(x, y, x, y + rect->h - 1, color);
}

FRAME_CALLBACKS frame_callbacks = {NULL, NULL, NULL, NULL, 1, 1};

static void frame_schedule_after_draw(void)
{
    PsxInterruptCallback prev;

    FUNCTION_MARKER(0x800127F4, "SLUS_005.10");
    frame_callbacks.drawn = 1;
    DrawSyncCallback(NULL);
    prev = psx_bios_vsync_callback(frame_flip);
    frame_callbacks.flip_prev = prev;
    return;
}

void frame_flip(void)
{
    PsxInterruptCallback prev;
    FUNCTION_MARKER(0x80012710, "SLUS_005.10");
    frame_callbacks.flipped = 1;
    PutDispEnv(frame_callbacks.disp);
    DrawOTag(frame_callbacks.ordering);
    prev = frame_callbacks.flip_prev;
    psx_bios_vsync_callback(prev);
    prev = frame_callbacks.flip_prev;
    if (prev != NULL)
        prev();
}

static void frame_draw_complete(void)
{
    frame_schedule_after_draw();
}

void frame_submit(DISPENV *disp, DRAWENV *draw, uint32 *ordering, uint32 *end)
{
    DR_ENV *packet = &draw->dr_env;
    uint32 prev;
    FUNCTION_MARKER(0x80012828, "SLUS_005.10");
    frame_callbacks.drawn = 0;
    frame_callbacks.disp = disp;
    frame_callbacks.ordering = end;
    frame_callbacks.flipped = frame_callbacks.drawn;
    SetDrawEnv(packet, draw);
    prev = *end;
    *end = gpu_packet_link((uintptr)packet);
    packet->tag = packet->tag & 0xFF000000 | prev;
    DrawSyncCallback(frame_draw_complete);
    DrawOTag(ordering);
}

uint32 frame_wait_for_flip(void)
{
    uint32 ready;
    FUNCTION_MARKER(0x800128BC, "SLUS_005.10");
    while ((ready = frame_callbacks.flipped) == 0)
    {
        xport_poll();
        VSync(-1);
    }
    return ready;
}

static PSX_RECT *capture_rect(VRAM_NODE *allocation)
{
    return &allocation->area;
}

SCREEN_CAPTURE *scr_capture_create(const PSX_RECT *rect, uint32 x, uint32 y, uint32 color)
{
    SCREEN_CAPTURE *capture;
    PSX_RECT *saved, *working;
    DRAWENV environment;
    uint32 width = rect->w;
    uint32 height = rect->h;
    FUNCTION_MARKER(0x8001A2CC, "SLUS_005.10");
    capture = (SCREEN_CAPTURE *)calloc(1, sizeof(*capture));
    XASSERT(capture != NULL);

    capture->src_x = rect->x;
    capture->src_y = rect->y;
    capture->viewport_x = x;
    capture->viewport_y = y;
    capture->saved = vram_allocate(width, height, 64, 1, 64, 1);
    saved = capture_rect(capture->saved);
    SetDefDrawEnv(&environment, saved->x, saved->y, rect->w, rect->h);
    environment.dfe = 1;
    if ((sint32)color < 0)
    {
        capture->working = vram_allocate(width, height, 1, 1, 1, 1);
        SetDrawEnv(&capture->environment, &environment);
        working = capture_rect(capture->working);
        MoveImage((PSX_RECT *)rect, working->x, working->y);
    }
    else
    {
        environment.isbg = 1;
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
    FUNCTION_MARKER(0x8001A4F8, "SLUS_005.10");
    if (disp != 0)
        scr_capture_restore(capture);
    if (capture->working != 0)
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
    FUNCTION_MARKER(0x8001A584, "SLUS_005.10");
    return MoveImage(capture_rect(capture->saved), capture->src_x, capture->src_y);
}

uint32 scr_capture_destroy(SCREEN_CAPTURE *capture, uint32 result)
{
    FUNCTION_MARKER(0x8001A4AC, "SLUS_005.10");
    if (capture->working != 0)
        result = vram_release(capture->working, result);
    result = vram_release(capture->saved, result);
    free(capture);
    return result;
}

static void bitmap_upload(const PSX_RECT *rect, const void *src, uint32 bytes)
{
    if (gpu_load_image_span(rect, src, bytes) < 0)
        XASSERT(0 && "Invalid bitmap output span");
}

uint32 bitmap_draw(const void *asset, uint32 bytes_available, const PSX_RECT *src, const PSX_RECT *clip, uint32 flags)
{
    const uint32 *data = asset;
    uint16 *workspace;
    uint32 *rle, *encoded, *buffers[2];
    uint32 table_bytes = sizeof(DECDCTTAB), encoded_bytes;
    uint8 *prev, *dst;
    uint32 rle_bytes, idx = 0;
    uint32 double_buffer = (flags >> 2 ^ 1) & 1;
    uint32 rgb24 = flags & 1, factor = rgb24 + 2;
    uint32 bytes, skip_bytes, column, src_offset, row, result;
    uint16 rle_words, pixel;
    sint32 bottom;
    sint32 rounded_height, skip, x, width, right, words;
    PSX_RECT rect;
    FUNCTION_MARKER(0x0000D7C4, "SHELL.DLL");
    FUNCTION_MARKER(0x00005CA4, "LOAD.DLL");
    XASSERT(((asset != NULL) && (bytes_available >= 12)) && (((uintptr)asset & 3u) == 0u));
    bottom = src->y + src->h;
    if (clip->y + clip->h < bottom)
        bottom = clip->y + clip->h;
    rounded_height = src->h + 15 & ~15;
    encoded_bytes = bytes_available & ~1;
    XASSERT(encoded_bytes <= 0xFFFFFFFF - table_bytes - 2);
    workspace = malloc(table_bytes + encoded_bytes + 2);
    memcpy(&rle_words, data, sizeof(rle_words));
    rle_bytes = (rle_words + 64) * 4;
    rle = calloc(rle_bytes / 4, 4);
    XASSERT((workspace != NULL) && (rle != NULL));
    skip = clip->y - src->y;
    if (skip <= 0)
        skip = 0;
    skip_bytes = (skip * (factor << 4) / 4) << 2;
    ResetCallback();
    DecDCTReset(0);
    bytes = rounded_height * (factor << 4);
    DecDCTvlcBuild(workspace);
    /* the VLC reader prefetches one halfword beyond the logical bitstream */
    encoded = (uint32 *)((uint8 *)workspace + table_bytes);
    memcpy(encoded, data, encoded_bytes);
    memset((uint8 *)encoded + encoded_bytes, 0, 2);
    if (mdec_vlc_decode_span(encoded, encoded_bytes + 2, rle, rle_bytes / 4, workspace) != 0)
        XASSERT(0 && "Invalid compressed bitmap span");
    free(workspace);
    DecDCTin(rle, flags & 3);
    buffers[0] = malloc(bytes);
    buffers[1] = double_buffer ? malloc(bytes) : NULL;
    XASSERT(((buffers[0] != NULL) && ((!(double_buffer)) || (buffers[1] != NULL))) && (skip_bytes <= bytes));
    x = src->x;
    if (rgb24)
        x = x / 2 * 3;
    rect.x = x;
    rect.y = src->y < clip->y ? (sint32)clip->y : (sint32)src->y;
    rect.w = factor << 3;
    rect.h = bottom - rect.y;
    width = src->w;
    if (rgb24)
        width = width / 2 * 3;
    right = rect.x + width;
    words = rounded_height * (sint32)(factor << 3) / 2;
    do
    {
        DecDCToutSync(0);
        DecDCTout(buffers[idx & 1], words);
        if (double_buffer)
        {
            ++idx;
            if (idx == 1)
                continue;
        }
        else
        {
            DecDCToutSync(0);
        }
        DrawSync(0);
        bitmap_upload(&rect, (uint8 *)buffers[idx & 1] + skip_bytes, bytes - skip_bytes);
        rect.x += rect.w;
    } while (rect.x < right - rect.w);
    DecDCToutSync(0);
    if (right - rect.x == rect.w)
    {
        bitmap_upload(&rect, ((uint8 *)buffers[~idx & double_buffer]) + skip_bytes, bytes - skip_bytes);
    }
    else
    {
        XASSERT(buffers[(~idx) & 1] != NULL);
        prev = (uint8 *)buffers[~idx & 1];
        dst = (uint8 *)buffers[idx & 1];
        rect.w = 1;
        column = 0;
        while (rect.x < right)
        {
            for (row = 0; (sint32)row < rect.h; ++row)
            {
                src_offset = skip_bytes + column + row * 32;
                XASSERT(((src_offset <= bytes) && (bytes - src_offset >= sizeof(pixel))) && (row < bytes / 2));
                memcpy(&pixel, prev + src_offset, sizeof(pixel));
                memcpy(dst + row * 2, &pixel, sizeof(pixel));
            }
            column += 2;
            bitmap_upload(&rect, dst, bytes);
            ++rect.x;
        }
    }
    result = DrawSync(0);
    free(rle);
    free(buffers[0]);
    free(buffers[1]);
    return result;
}

uint32 bitmap_draw_img(const void *asset, uint32 bytes, uint32 x, uint32 y, const PSX_RECT *clip, uint32 flags)
{
    const uint8 *data = asset;
    uint16 dimensions[2];
    PSX_RECT rect;
    FUNCTION_MARKER(0x0000DC18, "SHELL.DLL");
    XASSERT(((data != NULL) && (bytes >= 16)) && (((uintptr)data & 3u) == 0u));
    memcpy(dimensions, data, sizeof(dimensions));
    rect.x = (sint16)x;
    rect.y = (sint16)y;
    rect.w = dimensions[0];
    rect.h = dimensions[1];
    return bitmap_draw(data + 4, bytes - 4, &rect, clip != NULL ? clip : &rect, flags);
}

void video_setup_bitmap_disp(uint32 flags)
{
    uint32 wide = flags >> 1 & 1;
    sint8 offset_x, offset_y;
    DISPENV disp;
    DRAWENV draw;
    FUNCTION_MARKER(0x80019E7C, "SLUS_005.10");
    vram_initialize_menu(flags & 1);
    SetDefDispEnv(&disp, 0, 0, wide != 0 ? 960 : 640, 480);
    SetDefDrawEnv(&draw, 0, 0, 640, 480);
    offset_x = game_options.scr_x;
    offset_y = game_options.scr_y;
    disp.screen.h = 240;
    draw.dfe = 1;
    disp.isrgb24 = (uint8)wide;
    draw.tpage = 32;
    disp.screen.x = offset_x;
    disp.screen.y = offset_y;
    PutDrawEnvNative(&draw);
    PutDispEnv(&disp);
}

void video_setup_bitmap_draw(void)
{
    DRAWENV environment = {0};
    FUNCTION_MARKER(0x80019E20, "SLUS_005.10");
    SetDefDrawEnv(&environment, 0, 0, 640, 480);
    environment.dfe = 1;
    environment.tpage = GetTPage(0, 1, 0, 0);
    PutDrawEnvNative(&environment);
}
