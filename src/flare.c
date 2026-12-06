#include <string.h>
#include <stdlib.h>

#include "game.h"
#include "flare.h"
#include "psx_gpu.h"

enum
{
    FLARE_BUFFER_COUNT = 2,
    FLARE_CAPACITY = 64
};

typedef struct FLARE_ENTRY
{
    TILE_1 marker;
    const MODEL_SOURCE_PRIM *src;
    POLY_FT4 *packets;
} FLARE_ENTRY;

typedef struct FLARE_QUEUE
{
    uint32 count;
    FLARE_ENTRY entries[FLARE_CAPACITY];
} FLARE_QUEUE;

static FLARE_QUEUE flare_queues[FLARE_BUFFER_COUNT];
static sint32 flare_registered;

static void flare_register(void)
{
    if (!flare_registered)
    {
        if (!gpu_register_packet_range(flare_queues, sizeof(flare_queues)))
            game_fatal("Cannot register flare markers");
        flare_registered = 1;
    }
}

void flare_initialize(void)
{
    uint32 buffer, idx;
    FUNCTION_MARKER(0x80029DECu, "SLUS_005.10");
    flare_register();
    for (buffer = 0; buffer < FLARE_BUFFER_COUNT; ++buffer)
        for (idx = 0; idx < FLARE_CAPACITY; ++idx)
        {
            TILE_1 *marker = &flare_queues[buffer].entries[idx].marker;
            ((uint8 *)&marker->tag)[3] = 2;
            marker->rgbc.code = 0x68;
            marker->rgbc.r = 255;
            marker->rgbc.g = 255;
            marker->rgbc.b = 255;
        }
}

void flare_discard(void)
{
    uint32 buffer;
    for (buffer = 0; buffer < FLARE_BUFFER_COUNT; ++buffer)
        flare_queues[buffer].count = 0;
}

void flare_enqueue(uint32 scr, uint32 *ordering, const MODEL_SOURCE_PRIM *src, POLY_FT4 *packets)
{
    uint32 buffer = video_state.ot_buffer_idx, old_head, tag;
    FLARE_QUEUE *queue;
    FLARE_ENTRY *entry;
    FUNCTION_MARKER(0x8002A1E8u, "SLUS_005.10");
    XASSERT(buffer < FLARE_BUFFER_COUNT);
    if (buffer >= FLARE_BUFFER_COUNT || ordering == NULL)
        game_fatal("Invalid flare queue input");
    queue = &flare_queues[buffer];
    if (queue->count >= FLARE_CAPACITY)
        return;
    flare_register();
    entry = &queue->entries[queue->count];
    ++queue->count;
    memcpy(&entry->marker.p[0], &scr, sizeof(scr));
    entry->src = src;
    entry->packets = packets;
    old_head = *ordering;
    *ordering = gpu_packet_link((uintptr)&entry->marker);
    tag = ((uint8 *)&entry->marker.tag)[3];
    entry->marker.tag = (tag << 24) | old_head;
}

static void flare_draw_packets(FLARE_ENTRY *effect, uint32 *ordering)
{
    POLY_FT4 *packet, *next_packet, *first_packet, *prev_packet = NULL;
    const MODEL_SOURCE_PRIM *desc;
    uint32 sq, color, component, background, channel, brightness;
    uint32 high_u, low_u, high_v, low_v, idx, count, old_ordering;
    uint32 negative_x_width, y_height, negative_y_width, x_height, x_width, y_width;
    sint32 center_x;
    sint32 center_y;
    sint32 delta_x;
    sint32 delta_y;
    sint32 distance;
    uint32 n_x = 4096;
    uint32 n_y = 0;
    sint32 factor, x, y, half_width, half_height;
    FUNCTION_MARKER(0x80029E48u, "SLUS_005.10");
    packet = effect->packets;
    center_x = (sint32)xport_gte_read_control(24) >> 16;
    center_y = (sint32)xport_gte_read_control(25) >> 16;
    delta_x = effect->marker.p[0].x - center_x;
    sq = (uint32)delta_x * delta_x;
    delta_y = effect->marker.p[0].y - center_y;
    sq += (uint32)delta_y * delta_y;
    /* projected screen and native viewport producers keep the input nonnegative */
    XASSERT(sq <= 606007298u);
    if (sq > 606007298u)
        game_fatal("Invalid flare distance domain");
    distance = SquareRoot0(sq);
    if (distance < 64)
    {
        desc = effect->src;
        if ((desc->color.rgbc & 0xFFFFFF) != 0)
        {
            brightness = 64 - distance;
            color = 0;
            for (channel = 3; channel != 0; --channel)
            {
                component = ((const uint8 *)&desc->color)[channel - 1];
                component = (brightness * component) >> 6;
                background = ((scene_flash_color >> (8u * (channel - 1u))) & 255u);
                component += background;
                if (component >= 255)
                    component = 255;
                color |= component << (8 * (channel - 1));
            }
            scene_flash_color = color;
        }
    }
    if (distance != 0)
    {
        n_x = (delta_x * 4096 + distance / 2) / distance;
        n_y = (delta_y * 4096 + distance / 2) / distance;
    }
    desc = effect->src;
    count = desc->argument.run_count;
    idx = 0;
    if (count == 0)
        return;
    if (count != 0)
    {
        do
        {
            factor = (sint16)((const MODEL_SOURCE_RUN_ENTRY *)(desc + 1))[idx].parameter;
            x = center_x + delta_x * factor / 4096;
            y = center_y + delta_y * factor / 4096;
            high_u = packet->p[1].uv.u;
            low_u = packet->p[0].uv.u;
            high_v = packet->p[2].uv.v;
            half_width = (sint32)(high_u - low_u) / 2;
            low_v = packet->p[0].uv.v;
            half_height = (sint32)(high_v - low_v) / 2;
            negative_x_width = (-n_x) * half_width;
            y_height = n_y * half_height;
            negative_y_width = (-n_y) * half_width;
            x_height = n_x * half_height;
            x_width = n_x * half_width;
            y_width = n_y * half_width;
            next_packet = packet + 1;
            packet->tag = 0x09000000;
            packet->p[0].xy.x = x + (sint32)(negative_x_width + y_height) / 4096;
            packet->p[0].xy.y = y + (sint32)(negative_y_width - x_height) / 4096;
            packet->p[1].xy.x = x + (sint32)(x_width + y_height) / 4096;
            packet->p[1].xy.y = y + (sint32)(y_width - x_height) / 4096;
            packet->p[2].xy.x = x + (sint32)(negative_x_width - y_height) / 4096;
            packet->p[2].xy.y = y + (sint32)(negative_y_width + x_height) / 4096;
            packet->p[3].xy.x = x + (sint32)(x_width - y_height) / 4096;
            packet->p[3].xy.y = y + (sint32)(y_width + x_height) / 4096;
            desc = effect->src;
            count = desc->argument.run_count;
            ++idx;
            if (prev_packet != NULL)
                prev_packet->tag = 0x09000000u | gpu_packet_link((uintptr)packet);
            prev_packet = packet;
            packet = next_packet;
        } while (idx < count);
    }
    first_packet = effect->packets;
    old_ordering = *ordering;
    *ordering = gpu_packet_link((uintptr)first_packet);
    packet[-1].tag = old_ordering | 0x09000000;
}

void flare_flush(sint32 x, sint32 y, uint32 *ordering)
{
    uint32 buffer = video_state.ot_buffer_idx, idx = 0, pix[2];
    FLARE_QUEUE *queue;
    FLARE_ENTRY *effect;
    uint16 pixel;
    PSX_RECT rect;
    FUNCTION_MARKER(0x8002A25Cu, "SLUS_005.10");
    XASSERT(buffer < FLARE_BUFFER_COUNT);
    if (buffer >= FLARE_BUFFER_COUNT || ordering == NULL)
        game_fatal("Invalid flare flush input");
    queue = &flare_queues[1u - buffer];
    rect.w = 1;
    rect.h = 1;
    effect = queue->entries;
    if (queue->count > 0)
        do
        {
            rect.x = effect->marker.p[0].x + (uint32)x;
            rect.y = effect->marker.p[0].y + (uint32)y;
            StoreImage(&rect, pix);
            memcpy(&pixel, pix, sizeof(pixel));
            if (pixel == 0x7FFF)
                flare_draw_packets(effect, ordering);
            ++idx;
            ++effect;
        } while (idx < queue->count);
    queue->count = 0;
}
