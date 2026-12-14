#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "scene.h"
#include "xport_trace.h"
#include "game.h"
#include "psx_gpu.h"
#include "text.h"
#include "psx.h"
#include "psx_spu.h"
#include "xport.h"
#include "asset_stream.h"
#include "hd.h"

LEVEL_COLORS level_colors;
SVECTOR level_sun_dir;

MATRIX level_color_matrix = {
    {{4096, 0, 0}, {4096, 0, 0}, {3072, 0, 0}},
    {0,            0,            0           }
};

const MATRIX level_light_matrix = {
    {{4096, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {0,            0,         0        }
};

LIGHTING_STATE lighting;

void lighting_clear_color(void)
{
    FUNCTION_MARKER(0x8001D3D8, "SLUS_005.10");
    memset(&lighting.color, 0, sizeof(lighting.color));
}

void lighting_set(uint32 light, const sint16 *vector, uint32 color)
{
    FUNCTION_MARKER(0x8001D404, "SLUS_005.10");
    uint32 idx;
    XASSERT(light < 3);
    for (idx = 0; idx < 3; ++idx)
    {
        lighting.world.m[light][idx] = vector[idx];
    }
    lighting.color.m[0][light] = (color & 255) << 4;
    lighting.color.m[1][light] = color >> 4 & 0xFF0;
    lighting.color.m[2][light] = color >> 12 & 0xFF0;
}

BACKGROUND_PACKETS background_packets;
TEXTURE background_tex;
uint32 scene_flash_color;

SVECTOR background_vertices[2][3] = {
    {{-2048, -1472, 0, 0}, {2048, -1472, 0, 0}, {6144, -1472, 0, 0}},
    {{-2048, 0, 0, 0},     {2048, 0, 0, 0},     {6144, 0, 0, 0}    },
};

static sint32 scene_divide_product(uint32 left, uint32 right, sint32 divisor)
{
    return (sint32)((sint64)(sint32)(left * right) / divisor);
}

static void scene_background_link(uint32 *tag)
{
    uint32 *ordering = video_state.ordering + 4095;
    uint32 head = *ordering;
    *ordering = gpu_packet_link((uintptr)tag);
    *tag = *tag & 0xFF000000 | head;
}

void scene_draw_background(void)
{
    MATRIX matrix, inverse = {0};
    POLY_F4 *horizon;
    POLY_FT4 *backdrop;
    uint32 idx, i, vertex_word;
    uint32 pitch_word, width, height;
    sint32 yaw, pitch, angle;
    uint32 center_x;
    uint32 center_y;
    sint32 dir_x;
    sint32 dir_z;
    uint32 edge_offset0;
    uint32 edge_offset1;
    FUNCTION_MARKER(0x80029750, "SLUS_005.10");
    idx = video_state.ot_buffer_idx;
    memcpy(&matrix, &camera_view.background_pose, sizeof(matrix));
    horizon = background_packets.horizon[idx];
    backdrop = background_packets.backdrop[idx];
    yaw = matrix_get_yaw(&matrix);
    RotMatrixY(-yaw, &matrix);
    angle = matrix_get_pitch(&matrix);
    pitch_word = angle;
    if ((angle < 0 ? -angle : angle) > 1024)
        pitch_word = 2048 - pitch_word;
    pitch = -((sint16)pitch_word);
    RotMatrixX(pitch, &matrix);
    matrix.t[0] = (yaw & 0xFFF) * 5 & 0xFFF;
    matrix.t[1] = pitch * 5;
    matrix.t[2] = -3328;
    matrix_inverse(&matrix, &inverse);
    matrix_load(&inverse);
    for (i = 0; i < 6; ++i)
    {
        memcpy(&vertex_word, (const uint8 *)background_vertices[0] + i * 4, sizeof(vertex_word));
        xport_gte_write_data(i, vertex_word);
    }
    xport_gte_execute(0x280030);
    scene_background_link(&backdrop[0].tag);
    backdrop[0].p[0].xy.xy = xport_gte_read_data(12);
    backdrop[0].p[1].xy.xy = xport_gte_read_data(13);
    backdrop[1].p[1].xy.xy = xport_gte_read_data(14);
    backdrop[1].p[0].xy.xy = xport_gte_read_data(13);
    for (i = 0; i < 6; ++i)
    {
        memcpy(&vertex_word, (const uint8 *)background_vertices[1] + i * 4, sizeof(vertex_word));
        xport_gte_write_data(i, vertex_word);
    }
    xport_gte_execute(0x280030);
    scene_background_link(&backdrop[1].tag);
    backdrop[0].p[2].xy.xy = xport_gte_read_data(12);
    backdrop[0].p[3].xy.xy = xport_gte_read_data(13);
    backdrop[1].p[3].xy.xy = xport_gte_read_data(14);
    backdrop[1].p[2].xy.xy = xport_gte_read_data(13);
    dir_x = inverse.m[0][0];
    center_x = (backdrop[0].p[1].xy.x + backdrop[0].p[3].xy.x) / 2;
    center_y = (backdrop[0].p[1].xy.y + backdrop[0].p[3].xy.y) / 2;
    dir_z = inverse.m[1][0];
    if (dir_x >= 2897 || dir_x < -2896)
    {
        edge_offset0 = scene_divide_product(0 - center_x, dir_z, dir_x);
        edge_offset1 = scene_divide_product(camera_view.width - center_x, dir_z, dir_x);
        height = (uint16)camera_view.height;
        width = (uint16)camera_view.width;
        horizon[0].p[3].y = (sint16)(dir_x >= 2897 ? 0 : height);
        horizon[0].p[2].y = (sint16)(dir_x >= 2897 ? 0 : height);
        horizon[1].p[3].y = (sint16)(dir_x >= 2897 ? height : 0);
        horizon[1].p[2].y = (sint16)(dir_x >= 2897 ? height : 0);
        horizon[0].p[2].x = (sint16)0;
        horizon[0].p[0].x = (sint16)0;
        horizon[1].p[2].x = (sint16)0;
        horizon[1].p[0].x = (sint16)0;
        horizon[0].p[3].x = (sint16)width;
        horizon[0].p[1].x = (sint16)width;
        horizon[1].p[3].x = (sint16)width;
        horizon[1].p[1].x = (sint16)width;
        horizon[1].p[0].y = (sint16)(center_y + edge_offset0);
        horizon[0].p[0].y = (sint16)(center_y + edge_offset0);
        horizon[1].p[1].y = (sint16)(center_y + edge_offset1);
        horizon[0].p[1].y = (sint16)(center_y + edge_offset1);
    }
    else
    {
        edge_offset0 = scene_divide_product(0 - center_y, dir_x, dir_z);
        edge_offset1 = scene_divide_product(camera_view.height - center_y, dir_x, dir_z);
        width = (uint16)camera_view.width;
        height = (uint16)camera_view.height;
        horizon[0].p[3].x = (sint16)(dir_z > 0 ? width : 0);
        horizon[0].p[2].x = (sint16)(dir_z > 0 ? width : 0);
        horizon[1].p[3].x = (sint16)(dir_z > 0 ? 0 : width);
        horizon[1].p[2].x = (sint16)(dir_z > 0 ? 0 : width);
        horizon[0].p[2].y = (sint16)0;
        horizon[0].p[0].y = (sint16)0;
        horizon[1].p[2].y = (sint16)0;
        horizon[1].p[0].y = (sint16)0;
        horizon[0].p[3].y = (sint16)height;
        horizon[0].p[1].y = (sint16)height;
        horizon[1].p[3].y = (sint16)height;
        horizon[1].p[1].y = (sint16)height;
        horizon[1].p[0].x = (sint16)(center_x + edge_offset0);
        horizon[0].p[0].x = (sint16)(center_x + edge_offset0);
        horizon[1].p[1].x = (sint16)(center_x + edge_offset1);
        horizon[0].p[1].x = (sint16)(center_x + edge_offset1);
    }
    scene_background_link(&horizon[0].tag);
}

void scene_initialize_flash(void)
{
    uint32 *packet = background_packets.flash;
    DR_MODE *mode = (DR_MODE *)packet;
    TILE *tile = (TILE *)(packet + 2);
    setlen(mode, 1);
    mode->code[0] = 0xE1000220;
    setlen(tile, 3);
    tile->rgbc.code = 0x62;
    tile->p[0].x = 0;
    tile->w = 320;
    tile->h = 240;
    MargePrimNative(packet, (uint32 *)tile);
}

void scene_link_flash(uint32 *ordering)
{
    TILE *tile = (TILE *)(background_packets.flash + 2);
    if (scene_flash_color != 0)
    {
        tile->rgbc.rgbc = tile->rgbc.rgbc & 0xFF000000 | scene_flash_color;
        AddPrim(ordering, background_packets.flash);
    }
    scene_flash_color = 0;
}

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
            XASSERT(0 && "Cannot register flare markers");
        flare_registered = 1;
    }
}

void flare_initialize(void)
{
    uint32 buffer, idx;
    FUNCTION_MARKER(0x80029DEC, "SLUS_005.10");
    flare_register();
    for (buffer = 0; buffer < FLARE_BUFFER_COUNT; ++buffer)
    {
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
}

void flare_discard(void)
{
    uint32 buffer;
    for (buffer = 0; buffer < FLARE_BUFFER_COUNT; ++buffer)
    {
        flare_queues[buffer].count = 0;
    }
}

void flare_enqueue(uint32 scr, uint32 *ordering, const MODEL_SOURCE_PRIM *src, POLY_FT4 *packets)
{
    uint32 buffer = video_state.ot_buffer_idx, old_head, tag;
    FLARE_QUEUE *queue;
    FLARE_ENTRY *entry;
    FUNCTION_MARKER(0x8002A1E8, "SLUS_005.10");
    XASSERT(buffer < FLARE_BUFFER_COUNT);
    XASSERT((buffer < FLARE_BUFFER_COUNT) && (ordering != NULL));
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
    entry->marker.tag = tag << 24 | old_head;
}

static void flare_draw_packets(FLARE_ENTRY *effect, uint32 *ordering)
{
    POLY_FT4 *packet, *next_packet, *first_packet, *prev_packet = NULL;
    const MODEL_SOURCE_PRIM *desc;
    uint32 sq, color, component, channel;
    uint32 idx, count, old_ordering;
    uint32 negative_x_width, y_height, negative_y_width, x_height, x_width, y_width;
    sint32 center_x;
    sint32 center_y;
    sint32 delta_x;
    sint32 delta_y;
    sint32 distance;
    uint32 n_x = 4096;
    uint32 n_y = 0;
    sint32 factor, x, y, half_width, half_height;
    FUNCTION_MARKER(0x80029E48, "SLUS_005.10");
    packet = effect->packets;
    center_x = (sint32)xport_gte_read_control(24) >> 16;
    center_y = (sint32)xport_gte_read_control(25) >> 16;
    delta_x = effect->marker.p[0].x - center_x;
    sq = (uint32)delta_x * delta_x;
    delta_y = effect->marker.p[0].y - center_y;
    sq += (uint32)delta_y * delta_y;
    /* projected screen and native viewport producers keep the input nonnegative */
    XASSERT(sq <= 606007298u);
    distance = SquareRoot0(sq);
    if (distance < 64)
    {
        desc = effect->src;
        if ((desc->color.rgbc & 0xFFFFFF) != 0)
        {
            color = 0;
            for (channel = 3; channel != 0; --channel)
            {
                component = ((const uint8 *)&desc->color)[channel - 1];
                component = ((uint32)(64 - distance) * component) >> 6;
                component += scene_flash_color >> (8 * (channel - 1)) & 255;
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
            half_width = (sint32)(packet->p[1].uv.u - (uint32)packet->p[0].uv.u) / 2;
            half_height = (sint32)(packet->p[2].uv.v - (uint32)packet->p[0].uv.v) / 2;
            negative_x_width = (0 - n_x) * half_width;
            y_height = n_y * half_height;
            negative_y_width = (0 - n_y) * half_width;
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
                prev_packet->tag = 0x09000000 | gpu_packet_link((uintptr)packet);
            prev_packet = packet;
            packet = next_packet;
        } while (idx < count);
    }
    first_packet = effect->packets;
    old_ordering = *ordering;
    *ordering = gpu_packet_link((uintptr)first_packet);
    packet[-1].tag = old_ordering | 0x09000000;
}

typedef struct SCENE_FLARE_COPY
{
    sint16 x, y;
    uint32 count, flash;
    uint32 *storage;
    GpuRenderList *commands;
} SCENE_FLARE_COPY;

struct SCENE_FLARES
{
    uint32 count, flash;
    GpuRasterState raster;
    SCENE_FLARE_COPY entries[FLARE_CAPACITY];
};

void flare_snapshot_free(SCENE_FLARES *snapshot)
{
    if (snapshot == NULL)
        return;
    for (uint32 i = 0; i < snapshot->count; ++i)
    {
        gpu_packet_free(snapshot->entries[i].storage);
        gpu_render_list_free(snapshot->entries[i].commands);
    }
    free(snapshot);
}

static SCENE_FLARES *flare_snapshot_create(const FLARE_QUEUE *queue)
{
    SCENE_FLARES *snapshot = calloc(1, sizeof(*snapshot));
    PsxGteContext context;
    uint32 flash = scene_flash_color;
    if (snapshot == NULL)
        return NULL;
    psx_gte_save_context(&context);
    for (uint32 i = 0; i < queue->count; ++i)
    {
        FLARE_ENTRY effect = queue->entries[i];
        SCENE_FLARE_COPY *copy = &snapshot->entries[snapshot->count++];
        copy->x = effect.marker.p[0].x;
        copy->y = effect.marker.p[0].y;
        copy->count = effect.src->argument.run_count;
        copy->storage = gpu_packet_alloc(sizeof(uint32) + copy->count * sizeof(POLY_FT4));
        if (copy->storage == NULL)
        {
            flare_snapshot_free(snapshot);
            snapshot = NULL;
            break;
        }
        copy->storage[0] = 0xFFFFFF;
        memcpy(copy->storage + 1, effect.packets, copy->count * sizeof(POLY_FT4));
        effect.packets = (POLY_FT4 *)(copy->storage + 1);
        scene_flash_color = 0;
        flare_draw_packets(&effect, copy->storage);
        copy->flash = scene_flash_color;
    }
    scene_flash_color = flash;
    psx_gte_restore_context(&context);
    return snapshot;
}

SCENE_FLARES *flare_snapshot_copy(const SCENE_FLARES *source, const GpuRasterState *raster)
{
    SCENE_FLARES *snapshot;
    GpuRasterState saved;
    sint32 valid = 1;
    if (source == NULL || raster == NULL)
        return NULL;
    snapshot = calloc(1, sizeof(*snapshot));
    if (snapshot == NULL)
        return NULL;
    snapshot->raster = *raster;
    gpu_export_raster(&saved);
    for (uint32 i = 0; i < source->count; ++i)
    {
        SCENE_FLARE_COPY *copy = &snapshot->entries[snapshot->count++];
        const SCENE_FLARE_COPY *input = &source->entries[i];
        copy->x = input->x;
        copy->y = input->y;
        copy->flash = input->flash;
        copy->commands = gpu_render_list_create();
        if (copy->commands == NULL || !gpu_restore_raster(raster) || !gpu_render_list_suspend(copy->commands))
        {
            valid = 0;
            break;
        }
        for (uint32 j = 0; j < input->count; ++j)
        {
            DrawPrimNative((POLY_FT4 *)(input->storage + 1) + j, sizeof(POLY_FT4));
        }
        if (!gpu_render_list_end(copy->commands))
        {
            valid = 0;
            break;
        }
    }
    if (!gpu_restore_raster(&saved))
        valid = 0;
    if (!valid)
    {
        flare_snapshot_free(snapshot);
        return NULL;
    }
    return snapshot;
}

sint32 flare_snapshot_draw(SCENE_FLARES *snapshot)
{
    uint8 visible[FLARE_CAPACITY] = {0};
    if (snapshot == NULL)
        return 1;
    snapshot->flash = 0;
    for (uint32 i = 0; i < snapshot->count; ++i)
    {
        SCENE_FLARE_COPY *copy = &snapshot->entries[i];
        sint32 x = copy->x + snapshot->raster.offset[0];
        sint32 y = copy->y + snapshot->raster.offset[1];
        uint32 pixel = 0;
        PSX_RECT rect = {(sint16)x, (sint16)y, 1, 1};
        if (x < (sint32)snapshot->raster.area[0] || x > (sint32)snapshot->raster.area[2] || y < (sint32)snapshot->raster.area[1] || y > (sint32)snapshot->raster.area[3])
            continue;
        StoreImage(&rect, &pixel);
        visible[i] = (pixel & 65535) == 0x7FFF;
    }
    /* probe every marker before ghosts can overwrite another marker */
    for (uint32 i = 0; i < snapshot->count; ++i)
    {
        SCENE_FLARE_COPY *copy = &snapshot->entries[i];
        if (!visible[i])
            continue;
        if (!gpu_render_list_replay(copy->commands))
            return 0;
        for (uint32 channel = 0; channel < 24; channel += 8)
        {
            uint32 value = (snapshot->flash >> channel & 255) + (copy->flash >> channel & 255);
            snapshot->flash = snapshot->flash & ~(255u << channel) | (value < 255 ? value : 255) << channel;
        }
    }
    return 1;
}

sint32 flare_snapshot_flash(const SCENE_FLARES *snapshot)
{
    GpuRasterState saved;
    DR_MODE mode = {0};
    TILE tile = {0};
    sint32 valid;
    if (snapshot == NULL || snapshot->flash == 0)
        return 1;
    gpu_export_raster(&saved);
    if (!gpu_restore_raster(&snapshot->raster))
        return 0;
    mode.tag = 1u << 24;
    mode.code[0] = 0xE1000220;
    tile.tag = 3u << 24;
    tile.rgbc.rgbc = 0x62000000 | snapshot->flash;
    tile.w = 320;
    tile.h = 240;
    DrawPrimNative(&mode, sizeof(mode));
    DrawPrimNative(&tile, sizeof(tile));
    valid = gpu_restore_raster(&saved);
    return valid;
}

void flare_flush(sint32 x, sint32 y, uint32 *ordering)
{
    uint32 buffer = video_state.ot_buffer_idx, idx = 0, pix[2];
    FLARE_QUEUE *queue;
    FLARE_ENTRY *effect;
    uint16 pixel;
    PSX_RECT rect;
    FUNCTION_MARKER(0x8002A25C, "SLUS_005.10");
    XASSERT(buffer < FLARE_BUFFER_COUNT);
    XASSERT((buffer < FLARE_BUFFER_COUNT) && (ordering != NULL));
    queue = &flare_queues[1 - buffer];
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
            if (pixel == 0x7FFF && !hd_game_active())
                flare_draw_packets(effect, ordering);
            ++idx;
            ++effect;
        } while (idx < queue->count);
    if (hd_game_active())
    {
        SCENE_FLARES *snapshot = flare_snapshot_create(&flare_queues[buffer]);
        XASSERT(snapshot != NULL);
        hd_game_flares(snapshot);
    }
    queue->count = 0;
}

static void scene_draw_static_objects(void);

static void scene_draw_objects(void)
{
    FUNCTION_MARKER(0x800215D0, "SLUS_005.10");
    object_list_draw(&object_active);
    scene_draw_static_objects();
}

static void scene_draw_static_objects(void)
{
    SVECTOR left, right;
    uint32 width = camera_view.width, distance = (uint16)camera_view.proj;
    sint32 minimum, maximum;
    sint32 base_z;
    sint32 min_x;
    sint32 max_x;
    sint32 min_z;
    OBJECT_TREE *root;
    FUNCTION_MARKER(0x80021460, "SLUS_005.10");
    left.vx = (sint16)((sint32)(0 - width) / 2);
    left.vy = 0;
    left.vz = (sint16)distance;
    right.vx = (sint16)((sint32)width / 2);
    right.vy = 0;
    right.vz = (sint16)distance;
    VectorNormalSS(&left, &left);
    VectorNormalSS(&right, &right);
    SetRotMatrix(&camera_view.pose);
    matrix_rotate_short_dir(&left, &left);
    matrix_rotate_short_dir(&right, &right);
    root = object_tree;
    minimum = left.vx < right.vx ? left.vx : right.vx;
    maximum = left.vx > right.vx ? left.vx : right.vx;
    min_x = camera_view.pose.t[0] + ((uint32)(minimum < 0 ? minimum : 0) << 10);
    max_x = camera_view.pose.t[0] + ((uint32)(maximum > 0 ? maximum : 0) << 10);
    base_z = camera_view.pose.t[2];
    minimum = left.vz < right.vz ? left.vz : right.vz;
    maximum = left.vz > right.vz ? left.vz : right.vz;
    min_z = base_z + ((uint32)(minimum < 0 ? minimum : 0) << 10);
    object_tree_draw_bounds(root, min_x, max_x, min_z, base_z + ((uint32)(maximum > 0 ? maximum : 0) << 10));
}

void scene_draw(void)
{
    OBJECT *object;
    const OBJECT_HANDLER *callback;
    FUNCTION_MARKER(0x80021600, "SLUS_005.10");
    terrain_draw();
    model_draw_prepare();
    road_surface_draw();
    scene_draw_objects();
    scene_draw_background();
    object = level_objects.controller;
    callback = level_objects.handler;
    object_event(callback, object, 16, NULL);
    object = level_objects.sun_lens_flare;
    if (object != 0)
        scene_draw_directional_model(object, &level_sun_dir, video_state.ordering + 1023);
}

uint32 scene_init(uint32 mode)
{
    uint32 idx;
    FUNCTION_MARKER(0x800251FC, "SLUS_005.10");
    terrain_mode = mode;
    background_tex.ready = 0;
    terrain_initialize();
    for (idx = 0; idx < 2; ++idx)
    {
        POLY_F4 *poly = background_packets.horizon[idx];
        setPolyF4(&poly[0]);
        setPolyF4(&poly[1]);
        MargePrimNative(&poly[0].tag, &poly[1].tag);
    }
    return 0;
}
