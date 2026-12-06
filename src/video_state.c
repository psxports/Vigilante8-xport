#include <stdlib.h>
#include <string.h>

#include "video_state.h"
#include "psx_gpu.h"
#include "game.h"
#include "xport_trace.h"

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

static VIDEO_ORDERING_COPY ordering_copy = {0u, 0x80000000u, {0}, {0}, 2u, 1u};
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
    FUNCTION_MARKER(0x800118B4u, "SLUS_005.10");
    XASSERT(idx < 2u);
    if (idx >= 2u)
        abort();
    node = (VIDEO_DEFERRED_ALLOCATION *)malloc(sizeof(*node));
    XASSERT(node != NULL);
    if (node == NULL)
        abort();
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
    FUNCTION_MARKER(0x80011914u, "SLUS_005.10");
    XASSERT(idx < 2u);
    if (idx >= 2u)
        abort();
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
    for (idx = 0u; idx < 2u; ++idx)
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

uint32 *video_ordering_slot(uint32 *origin, sint64 displacement)
{
    uintptr relative;
    sint64 idx;
    uint32 buffer;
    if (origin == &video_state.overlay_ordering)
    {
        XASSERT(displacement == 0);
        if (displacement != 0)
            abort();
        return origin;
    }
    for (buffer = 0u; buffer < 2u; ++buffer)
    {
        relative = (uintptr)origin - (uintptr)ordering_tables[buffer];
        if (relative >= sizeof(ordering_tables[buffer]) || (relative & 3u) != 0u)
            continue;
        idx = (sint64)(relative / sizeof(uint32));
        XASSERT(displacement >= -idx && displacement < VIDEO_ORDERING_STORAGE_WORDS - idx);
        if (displacement < -idx || displacement >= VIDEO_ORDERING_STORAGE_WORDS - idx)
            abort();
        return &ordering_tables[buffer][(size_t)(idx + displacement)];
    }
    XASSERT(0);
    abort();
}

void video_swap_buffer(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x80011A10u, "SLUS_005.10");
    idx = video_state.ot_buffer_idx;
    video_select_buffer(1u - idx);
}

void video_select_buffer(uint32 idx)
{
    uint32 *table;
    FUNCTION_MARKER(0x800119C0u, "SLUS_005.10");
    XASSERT(idx < 2u);
    if (idx >= 2u)
        abort();
    if (!ordering_tables_registered)
    {
        if (!gpu_register_packet_range(ordering_tables, sizeof(ordering_tables)))
            abort();
        ordering_tables_registered = 1;
    }
    table = ordering_tables[idx];
    video_state.ot_buffer_idx = idx;
    video_state.ordering = table;
    if (!ordering_copy_registered)
    {
        if (!gpu_register_packet_range(&ordering_copy, sizeof(ordering_copy)) || !gpu_register_packet_range((void *)gpu_dma_nop_terminator, sizeof(gpu_dma_nop_terminator)))
            abort();
        ordering_copy.tag = 0x04000000u | gpu_packet_link((uintptr)gpu_dma_nop_terminator);
        ordering_copy_registered = 1;
    }
    (void)ClearOTagR(table, VIDEO_ORDERING_ACTIVE_WORDS);
    table[0] = gpu_packet_link((uintptr)&ordering_copy);
    video_release_deferred(idx);
}

void video_draw_solid_rect(const PSX_RECT *rect, uint32 color)
{
    TILE packet;
    FUNCTION_MARKER(0x8001A0ACu, "SLUS_005.10");
    packet.tag = 0x03000000u;
    packet.rgbc.code = 0x60u;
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
    packet.tag = 0x03000000u;
    packet.rgbc.code = 64u;
    packet.p[0].x = (uint16)x0;
    packet.p[0].y = (uint16)y0;
    packet.p[1].x = (uint16)x1;
    packet.p[1].y = (uint16)y1;
    packet.rgbc.r = (uint8)color;
    packet.rgbc.g = (uint8)(color >> 8u);
    packet.rgbc.b = (uint8)(color >> 16u);
    DrawPrimNative(&packet, sizeof(packet));
}

void video_draw_border(const PSX_RECT *rect, uint32 color)
{
    FUNCTION_MARKER(0x80019F9Cu, "SLUS_005.10");
    LINE_F4 packet;
    uint32 a;
    uint32 b;
    uint32 x;
    uint32 y;
    uint32 height;
    packet.tag = 0x06000000;
    packet.rgbc.code = 0x4C;
    packet.pad = 0x55555555;
    packet.rgbc.r = color;
    packet.rgbc.g = color >> 8;
    packet.rgbc.b = color >> 16;
    packet.p[0].x = (uint16)rect->x;
    packet.p[0].y = (uint16)rect->y;
    a = (uint16)rect->x;
    b = (uint16)rect->w;
    packet.p[1].x = a + b - 1;
    packet.p[1].y = (uint16)rect->y;
    a = (uint16)rect->x;
    b = (uint16)rect->w;
    packet.p[2].x = a + b - 1;
    a = (uint16)rect->y;
    b = (uint16)rect->h;
    packet.p[2].y = a + b - 1;
    packet.p[3].x = (uint16)rect->x;
    a = (uint16)rect->y;
    b = (uint16)rect->h;
    packet.p[3].y = a + b - 1;
    DrawPrimNative(&packet, sizeof(packet));
    x = rect->x;
    y = rect->y;
    height = rect->h;
    video_draw_line(x, y, x, y + height - 1, color);
}
