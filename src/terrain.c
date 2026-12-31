#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vehicle.h"
#include "text.h"
#include "game.h"
#include "input.h"
#include "video.h"
#include "resource.h"
#include "model.h"
#include "psx.h"
#include "xport.h"
#include "xport_trace.h"
#include "object.h"
#include "asset_stream.h"
#include "terrain.h"
#include "psx_gpu.h"

TERRAIN_RENDER terrain_render;
TEXTURE terrain_tex;
uint16 terrain_mode;

static const UV terrain_uv_defaults[8][4] = {
    {{0x1F00}, {0x1F1F}, {0x0000}, {0x001F}},
    {{0x1F1F}, {0x1F00}, {0x001F}, {0x0000}},
    {{0x0000}, {0x1F00}, {0x001F}, {0x1F1F}},
    {{0x1F00}, {0x0000}, {0x1F1F}, {0x001F}},
    {{0x001F}, {0x0000}, {0x1F1F}, {0x1F00}},
    {{0x0000}, {0x001F}, {0x1F00}, {0x1F1F}},
    {{0x1F1F}, {0x001F}, {0x1F00}, {0x0000}},
    {{0x001F}, {0x1F1F}, {0x0000}, {0x1F00}},
};

UV terrain_uv_layout[8][4];

static TERRAIN_SURFACE terrain_surfaces[256];

void terrain_reset_surfaces(void)
{
    memset(terrain_surfaces, 0, sizeof(terrain_surfaces));
}

TERRAIN_SURFACE *terrain_surface(uint32 idx)
{
    XASSERT(idx < 256);
    return &terrain_surfaces[idx];
}

uint32 terrain_surface_corner_word(const TERRAIN_SURFACE *surface, uint32 corner)
{
    return surface->corner[corner].uv.uv | (uint32)surface->corner[corner].page << 16;
}

uint32 terrain_surface_callback_word(const TERRAIN_SURFACE *surface)
{
    uintptr begin = (uintptr)terrain_surfaces;
    uintptr address = (uintptr)surface;
    uintptr offset;
    XASSERT(address >= begin && address - begin < sizeof(terrain_surfaces));
    offset = address - begin;
    XASSERT(offset % sizeof(*terrain_surfaces) == 0);

    /* the timer observes this original numeric identity, never a host address */
    return 0x8008F020 + (uint32)(offset / sizeof(*terrain_surfaces)) * 32;
}

static struct
{
    TERRAIN_ZONE *zones[64];
    TERRAIN_ZONE *map[34 * 32];
} terrain;

TERRAIN_HD_SOURCE terrain_hd_source(void)
{
    return (TERRAIN_HD_SOURCE){terrain.zones, terrain.map, terrain_surfaces, terrain_mode};
}

void terrain_restore_uv_layout(void)
{
    memcpy(terrain_uv_layout, terrain_uv_defaults, sizeof(terrain_uv_layout));
}

void terrain_reset(void)
{
    uint32 idx;
    terrain_deform_reset();
    for (idx = 0; idx < 64; ++idx)
    {
        free(terrain.zones[idx]);
        terrain.zones[idx] = NULL;
    }
    memset(terrain.map, 0, sizeof(terrain.map));
    terrain_mode = 0;
}

void terrain_initialize(void)
{
    uint32 row, column, idx;
    uint16 mode = terrain_mode;
    terrain_reset();
    terrain_mode = mode;
    terrain.zones[0] = calloc(1, sizeof(*terrain.zones[0]));
    XASSERT(terrain.zones[0] != NULL);
    for (row = 0; row < 64; ++row)
    {
        for (column = 0; column < 64; ++column)
        {
            terrain.zones[0]->height_light[row][column] = 0x45FF;
        }
    }
    for (idx = 0; idx < 1088; ++idx)
    {
        terrain.map[idx] = terrain.zones[0];
    }
}

TERRAIN_ZONE *terrain_zone_at(uint32 x, uint32 z)
{
    sint32 idx = (sint32)(((x >> 6) << 7) + ((z >> 6) << 2)) / 4;
    TERRAIN_ZONE *zone;
    /* retain the original flat-map aliases and both default border rows */
    XASSERT(idx >= -32 && idx < 33 * 32);
    zone = terrain.map[idx + 32];
    XASSERT(zone != NULL);

    return zone;
}

uint32 terrain_load_zone(const uint8 *src, uint32 bytes)
{
    uint32 slot = 0, row, column, height, packed;
    TERRAIN_ZONE *zone;
    FUNCTION_MARKER(0x000057F0, "LOAD.DLL");
    XASSERT((src != NULL) && (bytes >= 64 * 64 * 4));
    while (slot < 64 && terrain.zones[slot] != NULL)
    {
        ++slot;
    }
    XASSERT(slot != 64);
    zone = calloc(1, sizeof(*zone));
    XASSERT(zone != NULL);
    terrain.zones[slot] = zone;
    for (row = 0; row < 64; ++row)
    {
        for (column = 0; column < 64; ++column)
        {
            packed = src[2] >> 3;
            height = src[0] << 8 | src[1];
            height -= 512;
            zone->height_light[row][column] = height | packed << 11;
            zone->material[row][column] = src[3];
            src += 4;
        }
    }
    return 0;
}

uint32 terrain_load_map(const uint8 *src, uint32 bytes)
{
    uint32 row, column, zone, lower, upper, old;
    FUNCTION_MARKER(0x000058F4, "LOAD.DLL");
    XASSERT((src != NULL) && (bytes >= 32 * 32 * 2));
    game_flow.level_bounds.z_min = 0x08000000;
    game_flow.level_bounds.x_min = 0x08000000;
    game_flow.level_bounds.z_max = 0;
    game_flow.level_bounds.x_max = 0;
    for (row = 0; row < 32; ++row)
    {
        for (column = 0; column < 32; ++column)
        {
            zone = src[0] << 8 | src[1];
            XASSERT((zone < 64) && (terrain.zones[zone] != NULL));
            src += 2;
            terrain.map[32 + row + column * 32] = terrain.zones[zone];
            if (zone != 0)
            {
                old = game_flow.level_bounds.x_min;
                lower = column << 22;
                if ((sint32)old < (sint32)lower)
                    lower = old;
                old = game_flow.level_bounds.x_max;
                upper = (column + 1) << 22;
                if ((sint32)upper < (sint32)old)
                    upper = old;
                game_flow.level_bounds.x_min = lower;
                old = game_flow.level_bounds.z_min;
                lower = row << 22;
                game_flow.level_bounds.x_max = upper;
                if ((sint32)old < (sint32)lower)
                    lower = old;
                old = game_flow.level_bounds.z_max;
                upper = (row + 1) << 22;
                game_flow.level_bounds.z_min = lower;
                if ((sint32)upper < (sint32)old)
                    upper = old;
                game_flow.level_bounds.z_max = upper;
            }
        }
    }
    return 0;
}

uint16 *terrain_height_cell(uint32 x, uint32 z)
{
    TERRAIN_ZONE *zone;
    FUNCTION_MARKER(0x80029CB4, "SLUS_005.10");
    zone = terrain_zone_at(x, z);
    return &zone->height_light[x & 63][z & 63];
}

static uint32 terrain_zone_height_val(const TERRAIN_ZONE *zone, uint32 x, uint32 z)
{
    return zone->height_light[x & 63][z & 63] & 0x7FF;
}

const TERRAIN_SURFACE *terrain_cell_surface(uint32 x, uint32 z)
{
    TERRAIN_ZONE *zone;
    FUNCTION_MARKER(0x80029C64, "SLUS_005.10");
    zone = terrain_zone_at(x, z);
    return terrain_surface(zone->material[x & 63][z & 63]);
}

uint32 terrain_height_val(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80029DA4, "SLUS_005.10");
    return *terrain_height_cell(x, z) & 0x7FF;
}

const TERRAIN_SURFACE *terrain_surface_at(uint32 x, uint32 z)
{
    TERRAIN_ZONE *cell;
    FUNCTION_MARKER(0x800255F4, "SLUS_005.10");
    cell = terrain_zone_at(x >> 16, z >> 16);
    return terrain_surface(cell->material[x >> 16 & 63][z >> 16 & 63]);
}

void terrain_apply_water_frame(const TERRAIN_SURFACE *frame)
{
    uint32 rec;
    for (rec = 0; rec < TERRAIN_WATER_SURFACES; ++rec)
    {
        terrain_surfaces[50 + rec] = frame[rec];
    }
}

TERRAIN_WATER_ANIMATION *terrain_build_water_frames(sint32 idx)
{
    TERRAIN_WATER_ANIMATION *recs;
    PSX_RECT rect;
    uint32 row;
    uint32 base_x;
    uint32 base_y;
    const TERRAIN_SURFACE *surface;
    uint32 i;
    /* original occurrences
     * HOOVRDAM.DLL:0x00000190
     * VALLYFRM.DLL:0x000000E8
     */
    recs = calloc(1, sizeof(*recs));
    XASSERT(recs != NULL);
#if USE_NET
    for (i = 0; i < TERRAIN_WATER_SURFACES; ++i)
    {
        memcpy(recs->original[i], terrain_surface((uint32)idx + i)->corner, sizeof(recs->original[i]));
    }
#endif
    tex_rects(&terrain_tex, &rect, NULL);
    row = idx / 16;
    base_x = (idx - (row << 4)) * terrain_mode + rect.x * 2;
    base_y = row * terrain_mode + rect.y;
    surface = terrain_surface(idx);
    for (i = 0; i < 32; ++i)
    {
        TERRAIN_SURFACE *target = &recs->frame[i / TERRAIN_WATER_SURFACES][i % TERRAIN_WATER_SURFACES];
        uint32 size = terrain_mode;
        uint32 x = base_x + (i / 4 * 2 + (i & 1)) * size / 2;
        uint32 y = base_y + (i & 2) * size / 4;
        uint32 uv = (x & 127) + (y << 8);
        uint32 page;
        uint32 edge;
        target->corner[2].uv.uv = uv;
        page = (y & 256) >> 4 | (sint32)(x + (x >> 31)) >> 7 & 15 | 128 | (y & 512) << 2;
        target->corner[3].page = page;
        target->corner[2].page = page;
        target->corner[1].page = page;
        target->corner[0].page = page;
        edge = (size >> 1) - 1;
        target->corner[0].uv.uv = uv + (edge << 8);
        target->corner[1].uv.uv = uv + (edge << 8) + edge;
        target->corner[3].uv.uv = uv + 65535 + (size >> 1);
        memcpy(target->properties, surface->properties, sizeof(target->properties));
    }
    return recs;
}

static uint32 mul_low(uint32 a, uint32 b)
{
    return a * b;
}

static uint32 fixed16_truncate(uint32 val)
{
    if ((sint32)val < 0)
        val += 0xFFFF;
    return (sint32)val >> 16;
}

sint16 *terrain_triangle_n(uint32 x, uint32 z, sint16 *output)
{
    TERRAIN_ZONE *zone0, *zone1, *zone2;
    uint32 ix, iz, base, adjacent;
    FUNCTION_MARKER(0x80025648, "SLUS_005.10");
    ix = x >> 16;
    iz = z >> 16;
    if ((x & 0xFFFF) + (z & 0xFFFF) <= 0xFFFF)
    {
        zone0 = terrain_zone_at(ix, iz);
        zone1 = terrain_zone_at(ix + 1, iz);
        base = terrain_zone_height_val(zone0, ix, iz);
        adjacent = terrain_zone_height_val(zone1, ix + 1, iz);
        output[1] = -32;
        output[0] = (sint16)(adjacent - base);
        zone2 = terrain_zone_at(ix, iz + 1);
        output[2] = (sint16)(terrain_zone_height_val(zone2, ix, iz + 1) - base);
    }
    else
    {
        zone0 = terrain_zone_at(ix + 1, iz + 1);
        zone1 = terrain_zone_at(ix, iz + 1);
        base = terrain_zone_height_val(zone0, ix + 1, iz + 1);
        adjacent = terrain_zone_height_val(zone1, ix, iz + 1);
        output[1] = -32;
        output[0] = (sint16)(base - adjacent);
        zone2 = terrain_zone_at(ix + 1, iz);
        output[2] = (sint16)(base - terrain_zone_height_val(zone2, ix + 1, iz));
    }
    return output;
}

sint16 *terrain_smooth_n(sint32 x, sint32 z, sint16 *output)
{
    uint32 raw_x;
    uint32 raw_z;
    uint32 ix;
    uint32 iz;
    uint32 fx;
    uint32 fz;
    uint32 mx;
    uint32 mz;
    TERRAIN_ZONE *p00, *p10, *p01, *p20, *p11, *p21, *p02, *p12;
    uint32 h00, h10, h01, h20, h11, h21, h02, h12;
    uint32 dx0, dx1, dz0, dz1, val;
    FUNCTION_MARKER(0x80025800, "SLUS_005.10");
    raw_x = x - 0x8000u;
    raw_z = z - 0x8000u;
    ix = (sint32)((sint32)raw_x < 0 ? x + 0x7FFFu : raw_x) >> 16;
    fx = raw_x - (ix << 16);
    iz = (sint32)((sint32)raw_z < 0 ? z + 0x7FFFu : raw_z) >> 16;
    fz = raw_z - (iz << 16);
    p00 = terrain_zone_at(ix, iz);
    p10 = terrain_zone_at(ix + 1, iz);
    h00 = terrain_zone_height_val(p00, ix, iz);
    h10 = terrain_zone_height_val(p10, ix + 1, iz);
    p01 = terrain_zone_at(ix, iz + 1);
    h01 = terrain_zone_height_val(p01, ix, iz + 1);
    p20 = terrain_zone_at(ix + 2, iz);
    p11 = terrain_zone_at(ix + 1, iz + 1);
    mx = 0x10000 - fx;
    h20 = terrain_zone_height_val(p20, ix + 2, iz);
    p21 = terrain_zone_at(ix + 2, iz + 1);
    h11 = terrain_zone_height_val(p11, ix + 1, iz + 1);
    h21 = terrain_zone_height_val(p21, ix + 2, iz + 1);
    dx0 = fixed16_truncate(mul_low(h10 - h00, mx) + mul_low(h20 - h10, fx));
    dx1 = fixed16_truncate(mul_low(h11 - h01, mx) + mul_low(h21 - h11, fx));
    mz = 0x10000 - fz;
    val = fixed16_truncate(mul_low(dx0, mz) + mul_low(dx1, fz));
    output[0] = (sint16)val;
    output[1] = -32;
    p02 = terrain_zone_at(ix, iz + 2);
    h02 = terrain_zone_height_val(p02, ix, iz + 2);
    p12 = terrain_zone_at(ix + 1, iz + 2);
    h12 = terrain_zone_height_val(p12, ix + 1, iz + 2);
    dz0 = fixed16_truncate(mul_low(h01 - h00, mz) + mul_low(h02 - h01, fz));
    dz1 = fixed16_truncate(mul_low(h11 - h10, mz) + mul_low(h12 - h11, fz));
    output[2] = (sint16)fixed16_truncate(mul_low(dz0, mx) + mul_low(dz1, fx));
    return output;
}

uint32 terrain_height_at(uint32 x, uint32 z)
{
    uint32 xi = x >> 16, zi = z >> 16, xf = x & 65535, zf = z & 65535;
    TERRAIN_ZONE *zone0, *zone1, *zone2;
    sint32 height;
    sint32 hx;
    sint32 hz;
    FUNCTION_MARKER(0x80025400, "SLUS_005.10");
    if (xf + zf <= 65535)
    {
        zone0 = terrain_zone_at(xi, zi);
        zone1 = terrain_zone_at(xi + 1, zi);
        height = zone0->height_light[xi & 63][zi & 63] & 2047;
        hx = zone1->height_light[xi + 1 & 63][zi & 63] & 2047;
        zone2 = terrain_zone_at(xi, zi + 1);
        hz = zone2->height_light[xi & 63][zi + 1 & 63] & 2047;
    }
    else
    {
        zone0 = terrain_zone_at(xi + 1, zi + 1);
        zone1 = terrain_zone_at(xi, zi + 1);
        height = zone0->height_light[xi + 1 & 63][zi + 1 & 63] & 2047;
        hx = zone1->height_light[xi & 63][zi + 1 & 63] & 2047;
        zone2 = terrain_zone_at(xi + 1, zi);
        hz = zone2->height_light[xi + 1 & 63][zi & 63] & 2047;
        xf = 65536 - xf;
        zf = 65536 - zf;
    }
    return (sint32)(((uint32)height << 16) + xf * (hx - (uint32)height) + zf * (hz - (uint32)height)) / 32;
}

/* both ballistic callers use a two-cell radius */
static TERRAIN_DEFORMATION *deforms;

#if USE_NET
TERRAIN_DEFORMATION **terrain_deform_head(void)
{
    return &deforms;
}
#endif

static void terrain_deform_release(OBJECT *object)
{
    TERRAIN_DEFORMATION *deform = (TERRAIN_DEFORMATION *)object;
    *deform->back = deform->next;
    if (deform->next != NULL)
        deform->next->back = deform->back;
}

const OBJECT_TYPE terrain_deform_type = {sizeof(TERRAIN_DEFORMATION), terrain_deform_release};

void terrain_deform_reset(void)
{
    while (deforms != NULL)
    {
        OBJECT *object = &deforms->object;
        if ((object->flags & 1) != 0)
            object_cancel_schedule(object);
        object_dispose(object);
    }
}

static sint32 terrain_deform_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 x, z, radius, first_x, first_z;
    uint32 grid_x, grid_z, counter, val, active = 0;
    uint16 *cell;
    TERRAIN_DEFORMATION *deform = (TERRAIN_DEFORMATION *)object;
    FUNCTION_MARKER(0x80033C74, "SLUS_005.10");
    if (mode != 2)
        return 0;
    x = object->pos.x;
    radius = object->extent;
    z = object->pos.z;
    first_x = (x - radius + 65535) >> 16;
    first_z = (z - radius + 65535) >> 16;
    counter = 0;
    for (grid_x = first_x; grid_x <= (x + radius) >> 16; ++grid_x)
    {
        for (grid_z = first_z; grid_z <= (z + radius) >> 16; ++grid_z)
        {
            XASSERT(counter < TERRAIN_DEFORM_CELL_COUNT);
            val = deform->delta[counter++];
            if (val != 0)
            {
                val = deform->delta[counter - 1];
                deform->delta[counter - 1] = val - 1;
                cell = terrain_height_cell(grid_x, grid_z);
                val = *cell;
                active = 1;
                *cell = val - 1;
            }
        }
    }
    road_surface_resample_area(x, z, radius);
    if (active == 0)
    {
        object_dispose(object);
        return -1;
    }
    object_schedule(object, 60);
    return 0;
}

const OBJECT_HANDLER terrain_deform_handler = {terrain_deform_callback};

void terrain_deform(uint32 x, uint32 z, sint32 intensity)
{
    uint32 first_x, last_x, first_z, last_z, grid_x, grid_z;

    TERRAIN_DEFORMATION *deform;
    const uint32 radius = TERRAIN_DEFORM_RADIUS;
    uint32 counter, val, radius_sq, row_sq, distance_sq;
    uint32 numerator, amount;
    uint16 *cell;
    sint32 scale;
    FUNCTION_MARKER(0x80033DB4, "SLUS_005.10");
    first_x = (sint32)(x - radius + 65535) / 65536;
    last_x = (sint32)(x + radius) / 65536;
    first_z = (sint32)(z - radius + 65535) / 65536;
    last_z = (sint32)(z + radius) / 65536;

    deform = (TERRAIN_DEFORMATION *)object_allocate(&terrain_deform_type);
    deform->next = deforms;
    deform->back = &deforms;
    if (deforms != NULL)
        deforms->back = &deform->next;
    deforms = deform;
    deform->object.pos.x = x;
    deform->object.pos.z = z;
    deform->object.handler = &terrain_deform_handler;
    val = (sint32)radius >> 8;
    radius_sq = val * val;
    counter = 0;
    deform->object.extent = radius;
    scale = intensity / 2048;
    for (grid_x = first_x; grid_x <= last_x; ++grid_x)
    {
        if (first_z > last_z)
            continue;
        val = (sint32)((grid_x << 16) - x) >> 8;
        row_sq = val * val;
        for (grid_z = first_z; grid_z <= last_z; ++grid_z)
        {
            XASSERT(counter < TERRAIN_DEFORM_CELL_COUNT);
            if ((sint16)terrain_cell_surface(grid_x, grid_z)->properties[3] != 0)
            {
                deform->delta[counter] = 0;
            }
            else
            {
                val = (sint32)((grid_z << 16) - z) >> 8;
                distance_sq = row_sq + val * val;
                if ((sint32)radius_sq < (sint32)distance_sq)
                {
                    deform->delta[counter] = 0;
                }
                else
                {
                    numerator = (radius_sq - distance_sq) * scale;
                    if (radius_sq == 0)
                        amount = (sint32)numerator < 0 ? 1 : 0xFFFFFFFF;
                    else if (radius_sq == 0xFFFFFFFF && numerator == 0x80000000)
                        amount = numerator;
                    else
                        amount = (sint32)numerator / (sint32)radius_sq;
                    cell = terrain_height_cell(grid_x, grid_z);
                    val = *cell;
                    *cell = val + amount & 2047;
                    deform->delta[counter] = amount;
                }
            }
            ++counter;
        }
    }
    road_surface_resample_area(x, z, radius);
    object_schedule(&deform->object, 60);
}

static uint32 *terrain_ordering;

enum
{
    TERRAIN_FAR_PAGE_COUNT = 1152,
    TERRAIN_FAR_CELL_RESERVE = 4
};

typedef struct TERRAIN_FAR_PACKETS
{
    POLY_G3 *page, *cursor, *end;
    uint32 completed;
} TERRAIN_FAR_PACKETS;

static TERRAIN_FAR_PACKETS terrain_far_packets;

static void terrain_draw_visible(void);

static POLY_G3 *terrain_far_reserve(void)
{
    uint32 idx;
    if (terrain_far_packets.page == NULL || terrain_far_packets.end - terrain_far_packets.cursor < TERRAIN_FAR_CELL_RESERVE)
    {
        if (terrain_far_packets.page != NULL)
            terrain_far_packets.completed += terrain_far_packets.cursor - terrain_far_packets.page;
        terrain_far_packets.page = (POLY_G3 *)gpu_packet_alloc(TERRAIN_FAR_PAGE_COUNT * sizeof(POLY_G3));
        XASSERT(terrain_far_packets.page != NULL);
        memset(terrain_far_packets.page, 0, TERRAIN_FAR_PAGE_COUNT * sizeof(POLY_G3));
        for (idx = 0; idx < TERRAIN_FAR_PAGE_COUNT; ++idx)
        {
            terrain_far_packets.page[idx].tag = 0x06000000;
            terrain_far_packets.page[idx].p[0].rgbc.code = 0x30;
        }
        terrain_far_packets.cursor = terrain_far_packets.page;
        terrain_far_packets.end = terrain_far_packets.page + TERRAIN_FAR_PAGE_COUNT;
        video_defer_packets(terrain_far_packets.page);
    }
    return terrain_far_packets.cursor;
}

enum
{
    TERRAIN_NEAR_PAGE_COUNT = 1024,
    TERRAIN_NEAR_CELL_RESERVE = 2
};

typedef struct TERRAIN_NEAR_PACKETS
{
    POLY_GT3 *page, *cursor, *end;
    uint32 completed;
} TERRAIN_NEAR_PACKETS;

static TERRAIN_NEAR_PACKETS terrain_near_packets;

static POLY_GT3 *terrain_near_reserve(void)
{
    uint32 idx;
    if (terrain_near_packets.page == NULL || terrain_near_packets.end - terrain_near_packets.cursor < TERRAIN_NEAR_CELL_RESERVE)
    {
        if (terrain_near_packets.page != NULL)
            terrain_near_packets.completed += terrain_near_packets.cursor - terrain_near_packets.page;
        terrain_near_packets.page = (POLY_GT3 *)gpu_packet_alloc(TERRAIN_NEAR_PAGE_COUNT * sizeof(POLY_GT3));
        XASSERT(terrain_near_packets.page != NULL);
        memset(terrain_near_packets.page, 0, TERRAIN_NEAR_PAGE_COUNT * sizeof(POLY_GT3));
        for (idx = 0; idx < TERRAIN_NEAR_PAGE_COUNT; ++idx)
        {
            terrain_near_packets.page[idx].tag = 0x09000000;
            terrain_near_packets.page[idx].p[0].rgbc.code = 0x34;
            terrain_near_packets.page[idx].p[1].rgbc.code = 0x34;
            terrain_near_packets.page[idx].p[2].rgbc.code = 0x34;
        }
        terrain_near_packets.cursor = terrain_near_packets.page;
        terrain_near_packets.end = terrain_near_packets.page + TERRAIN_NEAR_PAGE_COUNT;
        video_defer_packets(terrain_near_packets.page);
    }
    return terrain_near_packets.cursor;
}

enum
{
    TERRAIN_QUAD_PAGE_COUNT = 16,
    TERRAIN_QUAD_CELL_RESERVE = 1
};

typedef struct TERRAIN_QUAD_PACKETS
{
    POLY_GT4 *page, *cursor, *end;
    uint32 completed;
} TERRAIN_QUAD_PACKETS;

static TERRAIN_QUAD_PACKETS terrain_quad_packets;

static POLY_GT4 *terrain_quad_reserve(void)
{
    uint32 idx;
    if (terrain_quad_packets.page == NULL || terrain_quad_packets.end - terrain_quad_packets.cursor < TERRAIN_QUAD_CELL_RESERVE)
    {
        if (terrain_quad_packets.page != NULL)
            terrain_quad_packets.completed += terrain_quad_packets.cursor - terrain_quad_packets.page;
        terrain_quad_packets.page = (POLY_GT4 *)gpu_packet_alloc(TERRAIN_QUAD_PAGE_COUNT * sizeof(POLY_GT4));
        XASSERT(terrain_quad_packets.page != NULL);
        memset(terrain_quad_packets.page, 0, TERRAIN_QUAD_PAGE_COUNT * sizeof(POLY_GT4));
        for (idx = 0; idx < TERRAIN_QUAD_PAGE_COUNT; ++idx)
        {
            terrain_quad_packets.page[idx].tag = 0x0C000000;
            terrain_quad_packets.page[idx].p[0].rgbc.code = 0x3C;
        }
        terrain_quad_packets.cursor = terrain_quad_packets.page;
        terrain_quad_packets.end = terrain_quad_packets.page + TERRAIN_QUAD_PAGE_COUNT;
        video_defer_packets(terrain_quad_packets.page);
    }
    return terrain_quad_packets.cursor;
}

void terrain_draw(void)
{
    FUNCTION_MARKER(0x800290B4, "SLUS_005.10");
    terrain_draw_visible();
}

static void terrain_gte_vertex(uint32 slot, const SVECTOR *v0)
{
    xport_gte_write_data(slot * 2, ((uint16)v0->vx) | (uint32)(uint16)v0->vy << 16);
    xport_gte_write_data(slot * 2 + 1, (uint16)v0->vz);
}

static uint32 terrain_triangle_depth(void)
{
    uint32 depth0 = xport_gte_read_data(16), depth1 = xport_gte_read_data(17);
    uint32 depth2 = xport_gte_read_data(18);
    if ((sint32)depth1 < (sint32)depth0)
        depth1 = depth0;
    return (sint32)depth2 < (sint32)depth1 ? depth1 : depth2;
}

static void terrain_triangle_xy(POINT_CT *points)
{
    points[0].xy.xy = xport_gte_read_data(12);
    points[1].xy.xy = xport_gte_read_data(13);
    points[2].xy.xy = xport_gte_read_data(14);
}

static void terrain_triangle_link(POLY_GT3 *prim, uint32 depth, uint32 pal_shift)
{
    uint32 pal = terrain_render.fog_clut, head;
    uint32 *ordering = terrain_ordering;
    ordering = video_ordering_slot(ordering, depth >> 3);
    prim->p[0].attr = pal + pal_shift;
    head = *ordering;
    *ordering = gpu_packet_link((uintptr)prim);
    prim->tag = head | 0x09000000;
    prim->p[0].rgbc.rgbc = xport_gte_read_data(20);
    prim->p[1].rgbc.rgbc = xport_gte_read_data(21);
    prim->p[2].rgbc.rgbc = xport_gte_read_data(22);
}

static void terrain_clip_point(SVECTOR *output, const SVECTOR *v0, const SVECTOR *v1, POINT_CT *output_point, const POINT_CT *point0, const POINT_CT *point1, uint32 factor)
{
    FUNCTION_MARKER(0x80025B20, "SLUS_005.10");
    LoadAverageShort12((SVECTOR *)v0, (SVECTOR *)v1, 4096 - factor, factor, output);
    LoadAverageByte((uint8 *)&point0->uv, (uint8 *)&point1->uv, 4096 - factor, factor, (uint8 *)&output_point->uv);
    LoadAverageCol((uint8 *)&point0->rgbc, (uint8 *)&point1->rgbc, 4096 - factor, factor, (uint8 *)&output_point->rgbc);
}

static uint32 terrain_clip_factor(uint32 depth0, uint32 depth1)
{
    return (uint32)((sint64)(sint32)((144 - depth0) << 12) / (sint32)(depth1 - depth0));
}

static void terrain_clip_copy(POINT_CT *output, const POINT_CT *input)
{
    output->uv.uv = input->uv.uv;
    output->rgbc.rgbc = input->rgbc.rgbc;
}

static void terrain_clip_triangle(POLY_GT3 *prim, const SVECTOR *a, const SVECTOR *b, const SVECTOR *c, uint32 winding)
{
    SVECTOR q[4];
    POLY_GT4 *quad = NULL;
    uint32 da = xport_gte_read_data(17), db = xport_gte_read_data(18);
    uint32 dc = xport_gte_read_data(19);
    POINT_CT *output = prim->p;
    uint32 *output_tag = &prim->tag;
    uint32 depth, head, is_quad = 0;
    uint32 *ordering;
    FUNCTION_MARKER(0x80025BC0, "SLUS_005.10");
    prim->p[0].rgbc.rgbc = xport_gte_read_data(20);
    prim->p[1].rgbc.rgbc = xport_gte_read_data(21);
    prim->p[2].rgbc.rgbc = xport_gte_read_data(22);
    const sint32 db_signed = db;
    const sint32 dc_signed = dc;
    if ((sint32)da < 144)
    {
        if (db_signed < 144)
        {
            if (dc_signed < 144)
                return;
            q[2] = *c;
            terrain_clip_point(q, a, c, &prim->p[0], &prim->p[0], &prim->p[2], terrain_clip_factor(da, dc));
            terrain_clip_point(q + 1, b, c, &prim->p[1], &prim->p[1], &prim->p[2], terrain_clip_factor(db, dc));
        }
        else if (dc_signed < 144)
        {
            q[1] = *b;
            terrain_clip_point(q, a, b, &prim->p[0], &prim->p[0], &prim->p[1], terrain_clip_factor(da, db));
            terrain_clip_point(q + 2, c, b, &prim->p[2], &prim->p[2], &prim->p[1], terrain_clip_factor(dc, db));
        }
        else
        {
            is_quad = 1;
            quad = terrain_quad_reserve();
            q[3] = *c;
            terrain_clip_copy(&quad->p[3], &prim->p[2]);
            terrain_clip_point(q + 2, a, c, &quad->p[2], &prim->p[0], &prim->p[2], terrain_clip_factor(da, dc));
            terrain_clip_point(q, a, b, &quad->p[0], &prim->p[0], &prim->p[1], terrain_clip_factor(da, db));
            q[1] = *b;
            terrain_clip_copy(&quad->p[1], &prim->p[1]);
        }
    }
    else if (db_signed < 144)
    {
        if (dc_signed < 144)
        {
            q[0] = *a;
            terrain_clip_point(q + 1, b, a, &prim->p[1], &prim->p[1], &prim->p[0], terrain_clip_factor(db, da));
            terrain_clip_point(q + 2, c, a, &prim->p[2], &prim->p[2], &prim->p[0], terrain_clip_factor(dc, da));
        }
        else
        {
            is_quad = 1;
            quad = terrain_quad_reserve();
            terrain_clip_point(q + 3, c, b, &quad->p[3], &prim->p[2], &prim->p[1], terrain_clip_factor(dc, db));
            terrain_clip_point(q + 1, b, a, &quad->p[1], &prim->p[1], &prim->p[0], terrain_clip_factor(db, da));
            q[0] = *a;
            terrain_clip_copy(&quad->p[0], &prim->p[0]);
            q[2] = *c;
            terrain_clip_copy(&quad->p[2], &prim->p[2]);
        }
    }
    else
    {
        is_quad = 1;
        quad = terrain_quad_reserve();
        terrain_clip_point(q + 3, b, c, &quad->p[3], &prim->p[1], &prim->p[2], terrain_clip_factor(db, dc));
        terrain_clip_point(q + 2, c, a, &quad->p[2], &prim->p[2], &prim->p[0], terrain_clip_factor(dc, da));
        q[0] = *a;
        terrain_clip_copy(&quad->p[0], &prim->p[0]);
        q[1] = *b;
        terrain_clip_copy(&quad->p[1], &prim->p[1]);
    }
    terrain_gte_vertex(0, q);
    terrain_gte_vertex(1, q + 1);
    terrain_gte_vertex(2, q + 2);
    xport_gte_execute(0x280030);
    if (is_quad)
    {
        output = quad->p;
        output_tag = &quad->tag;
        quad->p[0].rgbc.code = 0x3C;
        quad->p[1].attr = prim->p[1].attr;
    }
    if ((xport_gte_read_flag() & 0x7F85E000) != 0)
        return;
    xport_gte_execute(0x1400006);
    if ((sint32)(xport_gte_read_data(24) ^ winding) <= 0)
        return;
    depth = terrain_triangle_depth();
    terrain_triangle_xy(output);
    if (is_quad)
    {
        terrain_gte_vertex(0, q + 3);
        xport_gte_execute(0x180001);
    }
    output[0].attr = terrain_render.fog_clut;
    if (is_quad)
        output[3].xy.xy = xport_gte_read_data(14);
    depth = (sint32)depth / 8;
    ordering = video_ordering_slot(terrain_ordering, depth);
    head = *ordering;
    *ordering = gpu_packet_link((uintptr)output_tag);
    *output_tag = head | (is_quad ? 0x0C000000 : 0x09000000);
    if (is_quad)
        ++terrain_quad_packets.cursor;
}

static void terrain_split_near(const SVECTOR *vertices, const uint32 *heights, const TERRAIN_SURFACE *material, uint32 alternate)
{
    POLY_GT3 *prim;
    uint32 depth;
    uint32 pal_shift;
    uint32 uv0;
    const uint32 corner_idx[4] = {alternate ? 0 : 1, alternate ? 1 : 3, alternate ? 2 : 0, alternate ? 3 : 2};
    terrain_gte_vertex(0, vertices + corner_idx[0]);
    terrain_gte_vertex(1, vertices + corner_idx[1]);
    terrain_gte_vertex(2, vertices + corner_idx[2]);
    xport_gte_execute(0x280030);
    prim = terrain_near_reserve();
    uv0 = material->corner[corner_idx[0]].uv.uv;
    terrain_near_packets.cursor = prim + 2;
    prim->p[0].uv.uv = uv0;
    prim->p[1].uv_attr = terrain_surface_corner_word(material, corner_idx[1]);
    prim->p[2].uv.uv = material->corner[corner_idx[2]].uv.uv;
    if ((sint32)xport_gte_read_flag() >= 0)
    {
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) < 0)
        {
            depth = terrain_triangle_depth();
            pal_shift = (xport_gte_read_data(8) >> 8) << 6;
            terrain_triangle_xy(prim->p);
            xport_gte_write_data(0, (heights[corner_idx[0]] >> 11) << 7);
            xport_gte_write_data(2, (heights[corner_idx[1]] >> 11) << 7);
            xport_gte_write_data(4, (heights[corner_idx[2]] >> 11) << 7);
            xport_gte_execute(0x118043F);
            terrain_triangle_link(prim, depth, pal_shift);
            terrain_gte_vertex(0, vertices + corner_idx[3]);
            xport_gte_execute(0x180001);
            ++prim;
            prim->p[0].uv.uv = material->corner[corner_idx[1]].uv.uv;
            prim->p[1].uv_attr = terrain_surface_corner_word(material, corner_idx[2]);
            prim->p[2].uv.uv = material->corner[corner_idx[3]].uv.uv;
            if ((sint32)xport_gte_read_flag() >= 0)
            {
                xport_gte_execute(0x1400006);
                if ((sint32)xport_gte_read_data(24) > 0)
                {
                    depth = terrain_triangle_depth();
                    terrain_triangle_xy(prim->p);
                    xport_gte_write_data(0, (heights[corner_idx[3]] >> 11) << 7);
                    xport_gte_execute(0x108041B);
                    terrain_triangle_link(prim, depth, pal_shift);
                    return;
                }
            }
            if ((xport_gte_read_flag() & 0x20000) == 0)
                return;
            xport_gte_write_data(0, (heights[corner_idx[3]] >> 11) << 7);
            xport_gte_execute(0x108041B);
            terrain_clip_triangle(prim, vertices + corner_idx[1], vertices + corner_idx[2], vertices + corner_idx[3], 0);
            return;
        }
    }
    if ((xport_gte_read_flag() & 0x20000) != 0)
    {
        xport_gte_write_data(0, (heights[corner_idx[0]] >> 11) << 7);
        xport_gte_write_data(2, (heights[corner_idx[1]] >> 11) << 7);
        xport_gte_write_data(4, (heights[corner_idx[2]] >> 11) << 7);
        xport_gte_execute(0x118043F);
        terrain_clip_triangle(prim, vertices + corner_idx[0], vertices + corner_idx[1], vertices + corner_idx[2], 0xFFFFFFFF);
        terrain_gte_vertex(0, vertices + corner_idx[1]);
        terrain_gte_vertex(1, vertices + corner_idx[2]);
        terrain_gte_vertex(2, vertices + corner_idx[3]);
        xport_gte_execute(0x280030);
    }
    else
    {
        terrain_gte_vertex(0, vertices + corner_idx[3]);
        xport_gte_execute(0x180001);
    }
    ++prim;
    prim->p[0].uv.uv = material->corner[corner_idx[1]].uv.uv;
    prim->p[1].uv_attr = terrain_surface_corner_word(material, corner_idx[2]);
    prim->p[2].uv.uv = material->corner[corner_idx[3]].uv.uv;
    xport_gte_write_data(0, (heights[corner_idx[1]] >> 11) << 7);
    xport_gte_write_data(2, (heights[corner_idx[2]] >> 11) << 7);
    xport_gte_write_data(4, (heights[corner_idx[3]] >> 11) << 7);
    if ((sint32)xport_gte_read_flag() >= 0)
    {
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) > 0)
        {
            depth = terrain_triangle_depth();
            pal_shift = (xport_gte_read_data(8) >> 8) << 6;
            terrain_triangle_xy(prim->p);
            xport_gte_execute(0x118043F);
            terrain_triangle_link(prim, depth, pal_shift);
            return;
        }
    }
    if ((xport_gte_read_flag() & 0x20000) == 0)
        return;
    xport_gte_execute(0x118043F);
    terrain_clip_triangle(prim, vertices + corner_idx[1], vertices + corner_idx[2], vertices + corner_idx[3], 0);
}

static POLY_G3 *terrain_far_link(POLY_G3 *prim)
{
    uint32 depth, head;
    uint32 *ordering;
    prim->p[0].rgbc.rgbc = xport_gte_read_data(20);
    prim->p[1].rgbc.rgbc = xport_gte_read_data(21);
    prim->p[2].rgbc.rgbc = xport_gte_read_data(22);
    xport_gte_execute(0x158002D);
    depth = xport_gte_read_data(7);
    ordering = video_ordering_slot(terrain_ordering, depth >> 1);
    head = *ordering;
    *ordering = gpu_packet_link((uintptr)prim);
    prim->tag = head | 0x06000000;
    return prim + 1;
}

static void terrain_far_plain(const SVECTOR *vertices, const uint32 *heights, POLY_G3 *prim)
{
    uint32 i;
    const uint32 order[3] = {2, 0, 3};
    for (i = 0; i < 3; ++i)
    {
        terrain_gte_vertex(0, vertices + order[i]);
        xport_gte_execute(0x180001);
        prim->p[i].xy.xy = xport_gte_read_data(14);
        xport_gte_write_data(9, (heights[order[i]] >> 11) << 7);
        xport_gte_execute(0x1280414);
    }
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
        prim = terrain_far_link(prim);
    terrain_gte_vertex(0, vertices + 1);
    xport_gte_execute(0x180001);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        xport_gte_write_data(9, (heights[1] >> 11) << 7);
        xport_gte_execute(0x1280414);
        prim->p[0].xy.xy = xport_gte_read_data(12);
        prim->p[1].xy.xy = xport_gte_read_data(13);
        prim->p[2].xy.xy = xport_gte_read_data(14);
        prim = terrain_far_link(prim);
    }
    terrain_far_packets.cursor = prim;
}

static void terrain_far_left(const SVECTOR *vertices, const uint32 *heights, uint32 x, uint32 z, uint32 step, POLY_G3 *prim, uint32 origin_x, uint32 origin_y, uint32 origin_z)
{
    SVECTOR middle;
    TERRAIN_ZONE *block;
    uint32 mz = z + (step >> 1), height, i, depth, head;
    uint32 *ordering;
    const SVECTOR *initial[3] = {vertices, vertices + 1, &middle};
    uint32 light[3];
    block = terrain_zone_at(x, mz);
    height = block->height_light[x & 63][mz & 63];
    middle.vx = vertices[0].vx;
    middle.vy = (sint16)(origin_y + ((height & 0x7FF) << 3));
    middle.vz = (sint16)(origin_z + ((step << 8) >> 1));
    light[0] = heights[0];
    light[1] = heights[1];
    light[2] = height;
    for (i = 0; i < 3; ++i)
    {
        terrain_gte_vertex(0, initial[i]);
        xport_gte_execute(0x180001);
        prim->p[i].xy.xy = xport_gte_read_data(14);
        xport_gte_write_data(9, (light[i] >> 11) << 7);
        xport_gte_execute(0x1280414);
    }
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
        prim = terrain_far_link(prim);
    terrain_gte_vertex(0, vertices + 3);
    xport_gte_execute(0x180001);
    xport_gte_read_data(7);
    xport_gte_write_data(9, (heights[3] >> 11) << 7);
    xport_gte_execute(0x1280414);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        prim->p[0].xy.xy = xport_gte_read_data(12);
        prim->p[1].xy.xy = xport_gte_read_data(13);
        prim->p[2].xy.xy = xport_gte_read_data(14);
        prim = terrain_far_link(prim);
    }
    terrain_gte_vertex(0, vertices + 2);
    xport_gte_execute(0x180001);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        xport_gte_write_data(9, (heights[2] >> 11) << 7);
        xport_gte_execute(0x1280414);
        ordering = video_ordering_slot(terrain_ordering, depth >> 1);
        head = *ordering;
        *ordering = gpu_packet_link((uintptr)prim);
        prim->tag = head | 0x06000000;
        prim->p[0].xy.xy = xport_gte_read_data(12);
        prim->p[1].xy.xy = xport_gte_read_data(13);
        prim->p[2].xy.xy = xport_gte_read_data(14);
        prim->p[0].rgbc.rgbc = xport_gte_read_data(20);
        prim->p[1].rgbc.rgbc = xport_gte_read_data(21);
        prim->p[2].rgbc.rgbc = xport_gte_read_data(22);
        ++prim;
    }
    terrain_far_packets.cursor = prim;
}

static uint32 terrain_height(uint32 x, uint32 z)
{
    TERRAIN_ZONE *block = terrain_zone_at(x, z);
    return block->height_light[x & 63][z & 63];
}

static void terrain_far_light(uint32 height)
{
    xport_gte_write_data(9, (height >> 11) << 7);
    xport_gte_execute(0x1280414);
}

static void terrain_far_xy(POLY_G3 *prim)
{
    prim->p[0].xy.xy = xport_gte_read_data(12);
    prim->p[1].xy.xy = xport_gte_read_data(13);
    prim->p[2].xy.xy = xport_gte_read_data(14);
}

static void terrain_far_left_bottom(const SVECTOR *vertices, const uint32 *heights, uint32 x, uint32 z, uint32 step, POLY_G3 *prim, uint32 origin_x, uint32 origin_y, uint32 origin_z)
{
    SVECTOR left, bottom;
    uint32 half = step >> 1, left_height, bottom_height, depth, head;
    uint32 *ordering;
    left_height = terrain_height(x, z + half);
    left.vx = vertices[0].vx;
    left.vz = (sint16)(origin_z + ((step << 8) >> 1));
    left.vy = (sint16)(origin_y + ((left_height & 0x7FF) << 3));
    terrain_gte_vertex(0, vertices);
    xport_gte_execute(0x180001);
    prim->p[0].xy.xy = xport_gte_read_data(14);
    terrain_far_light(heights[0]);
    terrain_gte_vertex(0, &left);
    xport_gte_execute(0x180001);
    prim->p[1].xy.xy = xport_gte_read_data(14);
    terrain_far_light(left_height);
    terrain_gte_vertex(0, vertices + 1);
    xport_gte_execute(0x180001);
    prim->p[2].xy.xy = xport_gte_read_data(14);
    terrain_far_light(heights[1]);
    bottom_height = terrain_height(x + half, z + step);
    bottom.vx = (sint16)(origin_x + ((step << 8) >> 1));
    bottom.vz = vertices[2].vz;
    bottom.vy = (sint16)(origin_y + ((bottom_height & 0x7FF) << 3));
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
        prim = terrain_far_link(prim);
    terrain_gte_vertex(0, &bottom);
    xport_gte_execute(0x180001);
    xport_gte_read_data(7);
    terrain_far_light(bottom_height);
    prim[2].p[0].rgbc.rgbc = xport_gte_read_data(20);
    prim[2].p[0].xy.xy = xport_gte_read_data(12);
    prim[2].p[1].rgbc.rgbc = xport_gte_read_data(22);
    prim[2].p[1].xy.xy = xport_gte_read_data(14);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        terrain_far_xy(prim);
        terrain_far_link(prim);
    }
    terrain_gte_vertex(0, vertices + 3);
    xport_gte_execute(0x180001);
    xport_gte_read_data(7);
    terrain_far_light(heights[3]);
    ++prim;
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        terrain_far_xy(prim);
        terrain_far_link(prim);
    }
    terrain_gte_vertex(0, vertices + 2);
    xport_gte_execute(0x180001);
    prim[1].p[2].xy.xy = xport_gte_read_data(14);
    xport_gte_write_data(12, prim[1].p[0].xy.xy);
    xport_gte_write_data(13, prim[1].p[1].xy.xy);
    ++prim;
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        terrain_far_light(heights[2]);
        ordering = video_ordering_slot(terrain_ordering, depth >> 1);
        head = *ordering;
        *ordering = gpu_packet_link((uintptr)prim);
        prim->tag = head | 0x06000000;
        prim->p[2].rgbc.rgbc = xport_gte_read_data(22);
        ++prim;
    }
    terrain_far_packets.cursor = prim;
}

static void terrain_far_left_top(const SVECTOR *vertices, const uint32 *heights, uint32 x, uint32 z, uint32 step, POLY_G3 *prim, uint32 origin_x, uint32 origin_y, uint32 origin_z)
{
    SVECTOR left, top;
    uint32 half = step >> 1, left_height, top_height, depth, head;
    uint32 *ordering;
    left_height = terrain_height(x, z + half);
    left.vx = vertices[0].vx;
    left.vz = (sint16)(origin_z + ((step << 8) >> 1));
    left.vy = (sint16)(origin_y + ((left_height & 0x7FF) << 3));
    terrain_gte_vertex(0, vertices + 2);
    xport_gte_execute(0x180001);
    prim->p[0].xy.xy = xport_gte_read_data(14);
    terrain_far_light(heights[2]);
    terrain_gte_vertex(0, &left);
    xport_gte_execute(0x180001);
    prim->p[1].xy.xy = xport_gte_read_data(14);
    terrain_far_light(left_height);
    terrain_gte_vertex(0, vertices + 3);
    xport_gte_execute(0x180001);
    prim->p[2].xy.xy = xport_gte_read_data(14);
    terrain_far_light(heights[3]);
    top_height = terrain_height(x + half, z);
    top.vx = (sint16)(origin_x + ((step << 8) >> 1));
    top.vz = vertices[0].vz;
    top.vy = (sint16)(origin_y + ((top_height & 0x7FF) << 3));
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
        prim = terrain_far_link(prim);
    terrain_gte_vertex(0, &top);
    xport_gte_execute(0x180001);
    xport_gte_read_data(7);
    terrain_far_light(top_height);
    prim[2].p[0].rgbc.rgbc = xport_gte_read_data(20);
    prim[2].p[0].xy.xy = xport_gte_read_data(12);
    prim[2].p[1].rgbc.rgbc = xport_gte_read_data(22);
    prim[2].p[1].xy.xy = xport_gte_read_data(14);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        terrain_far_xy(prim);
        terrain_far_link(prim);
    }
    terrain_gte_vertex(0, vertices + 1);
    xport_gte_execute(0x180001);
    xport_gte_read_data(7);
    terrain_far_light(heights[1]);
    ++prim;
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        terrain_far_xy(prim);
        terrain_far_link(prim);
    }
    terrain_gte_vertex(0, vertices);
    xport_gte_execute(0x180001);
    prim[1].p[2].xy.xy = xport_gte_read_data(14);
    xport_gte_write_data(12, prim[1].p[0].xy.xy);
    xport_gte_write_data(13, prim[1].p[1].xy.xy);
    ++prim;
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        terrain_far_light(heights[0]);
        ordering = video_ordering_slot(terrain_ordering, depth >> 1);
        head = *ordering;
        *ordering = gpu_packet_link((uintptr)prim);
        prim->tag = head | 0x06000000;
        prim->p[2].rgbc.rgbc = xport_gte_read_data(22);
        ++prim;
    }
    terrain_far_packets.cursor = prim;
}

static void terrain_far_top(const SVECTOR *vertices, const uint32 *heights, uint32 x, uint32 z, uint32 step, POLY_G3 *prim, uint32 origin_x, uint32 origin_y, uint32 origin_z)
{
    SVECTOR middle;
    uint32 height = terrain_height(x + (step >> 1), z);
    uint32 i, depth, head;
    uint32 *ordering;
    const SVECTOR *initial[3] = {vertices, vertices + 2, &middle};
    uint32 lights[3] = {heights[0], heights[2], height};
    middle.vx = (sint16)(origin_x + ((step << 8) >> 1));
    middle.vy = (sint16)(origin_y + ((height & 0x7FF) << 3));
    middle.vz = vertices[0].vz;
    for (i = 0; i < 3; ++i)
    {
        terrain_gte_vertex(0, initial[i]);
        xport_gte_execute(0x180001);
        prim->p[i].xy.xy = xport_gte_read_data(14);
        terrain_far_light(lights[i]);
    }
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
        prim = terrain_far_link(prim);
    terrain_gte_vertex(0, vertices + 3);
    xport_gte_execute(0x180001);
    xport_gte_read_data(7);
    terrain_far_light(heights[3]);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        terrain_far_xy(prim);
        prim = terrain_far_link(prim);
    }
    terrain_gte_vertex(0, vertices + 1);
    xport_gte_execute(0x180001);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        terrain_far_light(heights[1]);
        ordering = video_ordering_slot(terrain_ordering, depth >> 1);
        head = *ordering;
        *ordering = gpu_packet_link((uintptr)prim);
        prim->tag = head | 0x06000000;
        terrain_far_xy(prim);
        prim->p[0].rgbc.rgbc = xport_gte_read_data(20);
        prim->p[1].rgbc.rgbc = xport_gte_read_data(21);
        prim->p[2].rgbc.rgbc = xport_gte_read_data(22);
        ++prim;
    }
    terrain_far_packets.cursor = prim;
}

static void terrain_far_bottom(const SVECTOR *vertices, const uint32 *heights, uint32 x, uint32 z, uint32 step, POLY_G3 *prim, uint32 origin_x, uint32 origin_y, uint32 origin_z)
{
    SVECTOR middle;
    uint32 height = terrain_height(x + (step >> 1), z + step);
    uint32 i, depth, head;
    uint32 *ordering;
    const SVECTOR *initial[3] = {vertices + 2, vertices, &middle};
    uint32 lights[3] = {heights[2], heights[0], height};
    middle.vx = (sint16)(origin_x + ((step << 8) >> 1));
    middle.vy = (sint16)(origin_y + ((height & 0x7FF) << 3));
    middle.vz = vertices[2].vz;
    for (i = 0; i < 3; ++i)
    {
        terrain_gte_vertex(0, initial[i]);
        xport_gte_execute(0x180001);
        prim->p[i].xy.xy = xport_gte_read_data(14);
        terrain_far_light(lights[i]);
    }
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
        prim = terrain_far_link(prim);
    terrain_gte_vertex(0, vertices + 1);
    xport_gte_execute(0x180001);
    xport_gte_read_data(7);
    terrain_far_light(heights[1]);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        terrain_far_xy(prim);
        prim = terrain_far_link(prim);
    }
    terrain_gte_vertex(0, vertices + 3);
    xport_gte_execute(0x180001);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        terrain_far_light(heights[3]);
        ordering = video_ordering_slot(terrain_ordering, depth >> 1);
        head = *ordering;
        *ordering = gpu_packet_link((uintptr)prim);
        prim->tag = head | 0x06000000;
        terrain_far_xy(prim);
        prim->p[0].rgbc.rgbc = xport_gte_read_data(20);
        prim->p[1].rgbc.rgbc = xport_gte_read_data(21);
        prim->p[2].rgbc.rgbc = xport_gte_read_data(22);
        ++prim;
    }
    terrain_far_packets.cursor = prim;
}

static void terrain_draw_cell(uint32 detail, sint32 x, sint32 z, uint32 flags)
{
    uint32 step, camera_x, camera_y, camera_z, next_x, next_z;
    TERRAIN_ZONE *block, *adjacent_x, *adjacent_z, *diagonal;
    uint32 heights[4], offset_x, offset_z;
    const TERRAIN_SURFACE *material;
    POLY_G3 *prim;
    SVECTOR vertices[4];
    FUNCTION_MARKER(0x8002623C, "SLUS_005.10");
    step = 1u << (detail & 31);
    camera_x = terrain_render.camera_offset.u.x;
    camera_z = terrain_render.camera_offset.u.z;
    block = terrain_zone_at(x, z);
    next_x = x + step;
    adjacent_x = terrain_zone_at(next_x, z);
    heights[0] = block->height_light[x & 63u][z & 63u];
    next_z = z + step;
    heights[1] = adjacent_x->height_light[next_x & 63][z & 63u];
    diagonal = terrain_zone_at(next_x, next_z);
    adjacent_z = terrain_zone_at(x, next_z);
    heights[3] = diagonal->height_light[next_x & 63][next_z & 63];
    heights[2] = adjacent_z->height_light[x & 63u][next_z & 63];
    offset_x = ((uint32)x << 8) + camera_x;
    offset_z = ((uint32)z << 8) + camera_z;
    camera_y = terrain_render.camera_offset.u.y;
    vertices[0].vx = vertices[2].vx = (sint16)offset_x;
    vertices[1].vx = vertices[3].vx = (sint16)(offset_x + (step << 8));
    vertices[0].vz = vertices[1].vz = (sint16)offset_z;
    vertices[2].vz = vertices[3].vz = (sint16)(offset_z + (step << 8));
    vertices[0].vy = (sint16)(camera_y + ((heights[0] & 0x7FF) << 3));
    vertices[1].vy = (sint16)(camera_y + ((heights[1] & 0x7FF) << 3));
    vertices[2].vy = (sint16)(camera_y + ((heights[2] & 0x7FF) << 3));
    vertices[3].vy = (sint16)(camera_y + ((heights[3] & 0x7FF) << 3));
    if (detail == 0)
    {
        block = terrain_zone_at(x, z);
        material = terrain_surface(block->material[x & 63u][z & 63u]);
        if (material->corner[0].page == 0)
            return;
        xport_gte_write_data(6, 0x34808080);
        terrain_split_near(vertices, heights, material, material->alternate == 0);
        return;
    }
    prim = terrain_far_reserve();
    xport_gte_write_data(6, level_colors.fog.rgbc);
    if (flags == 3 || flags == 7 || flags > 10)
    {
        terrain_far_packets.cursor = prim;
        return;
    }
    if (flags == 0)
    {
        terrain_far_plain(vertices, heights, prim);
        return;
    }
    if (flags == 1)
    {
        terrain_far_left(vertices, heights, x, z, step, prim, offset_x, camera_y, offset_z);
        return;
    }
    if (flags == 2)
    {
        SVECTOR middle;
        uint32 height, depth, head;
        uint32 *ordering;
        height = terrain_height(next_x, z + (step >> 1));
        middle.vx = (sint16)(offset_x + (step << 8));
        middle.vy = (sint16)(camera_y + ((height & 0x7FF) << 3));
        middle.vz = (sint16)(offset_z + ((step << 8) >> 1));
        terrain_gte_vertex(0, vertices + 1);
        xport_gte_execute(0x180001);
        prim->p[0].xy.xy = xport_gte_read_data(14);
        terrain_far_light(heights[1]);
        terrain_gte_vertex(0, vertices);
        xport_gte_execute(0x180001);
        prim->p[1].xy.xy = xport_gte_read_data(14);
        terrain_far_light(heights[0]);
        terrain_gte_vertex(0, &middle);
        xport_gte_execute(0x180001);
        prim->p[2].xy.xy = xport_gte_read_data(14);
        terrain_far_light(height);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) > 0)
            prim = terrain_far_link(prim);
        terrain_gte_vertex(0, vertices + 2);
        xport_gte_execute(0x180001);
        xport_gte_read_data(7);
        terrain_far_light(heights[2]);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) < 0)
        {
            terrain_far_xy(prim);
            prim = terrain_far_link(prim);
        }
        terrain_gte_vertex(0, vertices + 3);
        xport_gte_execute(0x180001);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) > 0)
        {
            xport_gte_execute(0x158002D);
            depth = xport_gte_read_data(7);
            terrain_far_light(heights[3]);
            ordering = video_ordering_slot(terrain_ordering, depth >> 1);
            head = *ordering;
            *ordering = gpu_packet_link((uintptr)prim);
            prim->tag = head | 0x06000000;
            terrain_far_xy(prim);
            prim->p[0].rgbc.rgbc = xport_gte_read_data(20);
            prim->p[1].rgbc.rgbc = xport_gte_read_data(21);
            prim->p[2].rgbc.rgbc = xport_gte_read_data(22);
            ++prim;
        }
        terrain_far_packets.cursor = prim;
        return;
    }
    if (flags == 6 || flags == 10)
    {
        SVECTOR right, middle;
        uint32 top = flags == 10;
        const uint32 corner_idx[4] = {top ? 3 : 1, top ? 2 : 0, top ? 0 : 2, top ? 1 : 3};
        uint32 right_height, middle_height, depth, head;
        uint32 *ordering;
        sint32 facing;
        right_height = terrain_height(next_x, z + (step >> 1));
        right.vx = (sint16)(offset_x + (step << 8));
        right.vy = (sint16)(camera_y + ((right_height & 0x7FF) << 3));
        right.vz = (sint16)(offset_z + ((step << 8) >> 1));
        terrain_gte_vertex(0, vertices + corner_idx[0]);
        xport_gte_execute(0x180001);
        prim->p[0].xy.xy = xport_gte_read_data(14);
        terrain_far_light(heights[corner_idx[0]]);
        terrain_gte_vertex(0, &right);
        xport_gte_execute(0x180001);
        prim->p[1].xy.xy = xport_gte_read_data(14);
        terrain_far_light(right_height);
        terrain_gte_vertex(0, vertices + corner_idx[1]);
        xport_gte_execute(0x180001);
        prim->p[2].xy.xy = xport_gte_read_data(14);
        terrain_far_light(heights[corner_idx[1]]);
        middle_height = terrain_height(x + (step >> 1), top ? (uint32)z : next_z);
        middle.vx = (sint16)(offset_x + ((step << 8) >> 1));
        middle.vy = (sint16)(camera_y + ((middle_height & 0x7FF) << 3));
        middle.vz = (sint16)(top ? offset_z : offset_z + (step << 8));
        xport_gte_execute(0x1400006);
        facing = xport_gte_read_data(24);
        if (top ? facing > 0 : facing < 0)
            prim = terrain_far_link(prim);
        terrain_gte_vertex(0, &middle);
        xport_gte_execute(0x180001);
        xport_gte_read_data(7);
        terrain_far_light(middle_height);
        prim[2].p[0].rgbc.rgbc = xport_gte_read_data(20);
        prim[2].p[0].xy.xy = xport_gte_read_data(12);
        prim[2].p[1].rgbc.rgbc = xport_gte_read_data(22);
        prim[2].p[1].xy.xy = xport_gte_read_data(14);
        xport_gte_execute(0x1400006);
        facing = xport_gte_read_data(24);
        if (top ? facing < 0 : facing > 0)
        {
            terrain_far_xy(prim);
            terrain_far_link(prim);
        }
        terrain_gte_vertex(0, vertices + corner_idx[2]);
        xport_gte_execute(0x180001);
        xport_gte_read_data(7);
        terrain_far_light(heights[corner_idx[2]]);
        ++prim;
        xport_gte_execute(0x1400006);
        facing = xport_gte_read_data(24);
        if (top ? facing > 0 : facing < 0)
        {
            terrain_far_xy(prim);
            terrain_far_link(prim);
        }
        terrain_gte_vertex(0, vertices + corner_idx[3]);
        xport_gte_execute(0x180001);
        prim[1].p[2].xy.xy = xport_gte_read_data(14);
        xport_gte_write_data(12, prim[1].p[0].xy.xy);
        xport_gte_write_data(13, prim[1].p[1].xy.xy);
        ++prim;
        xport_gte_execute(0x1400006);
        facing = xport_gte_read_data(24);
        if (top ? facing < 0 : facing > 0)
        {
            xport_gte_execute(0x158002D);
            depth = xport_gte_read_data(7);
            terrain_far_light(heights[corner_idx[3]]);
            ordering = video_ordering_slot(terrain_ordering, depth >> 1);
            head = *ordering;
            *ordering = gpu_packet_link((uintptr)prim);
            prim->tag = head | 0x06000000;
            prim->p[2].rgbc.rgbc = xport_gte_read_data(22);
            ++prim;
        }
        terrain_far_packets.cursor = prim;
        return;
    }
    if (flags == 5)
    {
        terrain_far_left_bottom(vertices, heights, x, z, step, prim, offset_x, camera_y, offset_z);
        return;
    }
    if (flags == 4)
    {
        terrain_far_bottom(vertices, heights, x, z, step, prim, offset_x, camera_y, offset_z);
        return;
    }
    if (flags == 8)
    {
        terrain_far_top(vertices, heights, x, z, step, prim, offset_x, camera_y, offset_z);
        return;
    }
    if (flags == 9)
    {
        terrain_far_left_top(vertices, heights, x, z, step, prim, offset_x, camera_y, offset_z);
        return;
    }
}

static void terrain_draw_row(uint32 detail, sint32 start, sint32 end, sint32 row, uint32 flags)
{
    uint32 step = 1u << (detail & 31);
    FUNCTION_MARKER(0x800288FC, "SLUS_005.10");
    if ((flags & 2) != 0)
    {
        sint32 last = end - step;
        terrain_draw_row(detail, start, last, row, flags & ~2);
        if (start < end)
            terrain_draw_cell(detail, last, row, flags);
    }
    else
    {
        while (start < end)
        {
            terrain_draw_cell(detail, start, row, flags);
            start += step;
            flags &= ~1;
        }
    }
}

static sint32 terrain_scan_align(uint32 fixed, uint32 mask)
{
    return (sint32)fixed >> 16 & mask;
}

static void terrain_scan_visible(uint32 detail, const sint16 *bounds)
{
    uint32 step = 1u << (detail & 31), mask = 0 - step;
    uint32 edge_mask = detail == 2 ? mask : mask << 1;
    uint32 left = 0, right = 0, prev_left, prev_right;
    uint32 left_x = 0, right_x = 0, left_delta = 0, right_delta = 0;
    sint32 row = 0x7FFFFFFF, limit = 0x80000001;
    sint32 left_rows = 0, right_rows = 0, inner_min, inner_max;
    uint32 orientation, i;
    FUNCTION_MARKER(0x800289D8, "SLUS_005.10");
    inner_min = bounds[1] < bounds[3] ? bounds[1] : bounds[3];
    inner_max = bounds[1] > bounds[3] ? bounds[1] : bounds[3];
    orientation = ((bounds[3] < bounds[1]) ? 2 : 0) | (bounds[2] < bounds[0]);
    for (i = 0; i < 4; ++i)
    {
        sint32 z = bounds[i * 2 + 1];
        if (z < row)
        {
            row = z;
            left = i;
        }
        if (limit < z)
            limit = z;
    }
    right = left;
    prev_left = prev_right = (uint32)bounds[left * 2] << 16;
    if (detail != 0 && bounds[1] == bounds[3])
        limit -= step;
    while (row < limit)
    {
        sint32 start, end, col0, col1;
        uint32 flags = 0, fixed;
        if (left_rows <= 0)
        {
            do
            {
                left_x = (uint32)bounds[left * 2] << 16;
                left = left + 1 & 3;
                left_rows = (sint32)(bounds[left * 2 + 1] - (uint32)row) >> (detail + (detail != 2 && left == 3) & 31);
            } while (left_rows <= 0);
            fixed = ((uint32)bounds[left * 2] << 16) - left_x;
            left_delta = (sint32)fixed / left_rows;
        }
        if (right_rows <= 0)
        {
            do
            {
                right_x = (uint32)bounds[right * 2] << 16;
                right = right + 3 & 3;
                right_rows = (sint32)(bounds[right * 2 + 1] - (uint32)row) >> (detail + (detail != 2 && right == 2) & 31);
            } while (right_rows <= 0);
            fixed = ((uint32)bounds[right * 2] << 16) - right_x;
            right_delta = (sint32)fixed / right_rows;
        }
        if (detail == 0 || row < inner_min || inner_max < row)
        {
            start = terrain_scan_align(left_x, left == 3 ? edge_mask : mask);
            end = terrain_scan_align(right_x, right == 2 ? edge_mask : mask);
        }
        else if (orientation == 0)
        {
            uint32 next = left_x + left_delta;
            fixed = (sint32)right_x < (sint32)next ? right_x : next;
            col0 = terrain_scan_align(left_x, mask);
            col1 = terrain_scan_align(fixed, mask);
            terrain_draw_row(detail, col0, col1, row, 5);
            start = terrain_scan_align(next, mask);
            end = terrain_scan_align(right_x, right == 2 ? edge_mask : mask);
            flags = col0 >= col1;
        }
        else if (orientation == 1)
        {
            fixed = (sint32)right_x < (sint32)prev_left ? right_x : prev_left;
            col0 = terrain_scan_align(left_x, mask);
            col1 = terrain_scan_align(fixed, mask);
            terrain_draw_row(detail, col0, col1, row, 9);
            start = terrain_scan_align(left_x - left_delta, mask);
            end = terrain_scan_align(right_x, right == 2 ? edge_mask : mask);
            flags = col0 >= col1;
        }
        else if (orientation == 2)
        {
            fixed = right_x + right_delta;
            if ((sint32)fixed < (sint32)left_x)
                fixed = left_x;
            col0 = terrain_scan_align(fixed, mask);
            col1 = terrain_scan_align(right_x, mask);
            terrain_draw_row(detail, col0, col1, row, 6);
            start = terrain_scan_align(left_x, left == 3 ? edge_mask : mask);
            fixed = right_x + right_delta;
            if ((sint32)fixed < (sint32)left_x)
                fixed = left_x;
            end = terrain_scan_align(fixed, mask);
            flags = col0 < col1 ? 0 : 2;
        }
        else
        {
            fixed = (sint32)prev_right < (sint32)left_x ? left_x : prev_right;
            col0 = terrain_scan_align(fixed, mask);
            col1 = terrain_scan_align(right_x, mask);
            terrain_draw_row(detail, col0, col1, row, 10);
            start = terrain_scan_align(left_x, left == 3 ? edge_mask : mask);
            fixed = right_x - right_delta;
            if ((sint32)fixed < (sint32)left_x)
                fixed = left_x;
            end = terrain_scan_align(fixed, mask);
            flags = col0 < col1 ? 0 : 2;
        }
        terrain_draw_row(detail, start, end, row, flags);
        prev_left = left_x;
        prev_right = right_x;
        if (detail == 2 || left != 3 || (row & step) != 0)
        {
            left_x += left_delta;
            --left_rows;
        }
        if (detail == 2 || right != 2 || (row & step) != 0)
        {
            right_x += right_delta;
            --right_rows;
        }
        row += step;
    }
    /* Caller S4=2 and camera-state S7=0..3 align to zero for an empty scan */
    if (detail != 0 && bounds[1] == bounds[3])
        terrain_draw_row(detail, terrain_scan_align(left_x, mask), terrain_scan_align(right_x, mask), row, 4);
}

static sint32 terrain_truncate_shift(uint32 val, uint32 shift)
{
    if ((sint32)val < 0)
        val += (1u << shift) - 1;
    return (sint32)val >> shift;
}

static sint16 terrain_project_extent(sint16 val, sint32 proj)
{
    sint32 numerator = val * 80;
    if (proj == 0)
        return (sint16)(numerator < 0 ? 1 : -1);
    return (sint16)(numerator / proj);
}

static void terrain_draw_visible(void)
{
    uint32 far_size, near_size, quad_size;
    SVECTOR left, right;
    sint16 bounds[8];
    uint32 camera_x;
    uint32 camera_z;
    sint32 extent;
    sint32 shift;
    sint32 detail;
    sint32 proj;
    sint32 count;
    uint32 dimension, camera_ty, camera_tz;
    FUNCTION_MARKER(0x800290D8, "SLUS_005.10");
    camera_x = terrain_truncate_shift(camera_view.pose.t[0], 16);
    camera_z = terrain_truncate_shift(camera_view.pose.t[2], 16);
    dimension = camera_view.width;
    if (camera_view.pose.m[1][1] > 0)
        extent = terrain_truncate_shift(dimension, 1) + 16;
    else
        extent = terrain_truncate_shift(0 - dimension, 1) - 16;
    right.vx = (sint16)extent;
    left.vx = (sint16)-extent;
    dimension = camera_view.height;
    if (camera_view.pose.m[1][0] >= 0)
        dimension = 0 - dimension;
    dimension = (dimension + (dimension >> 31)) >> 1;
    right.vy = (sint16)dimension;
    left.vy = (sint16)(0 - dimension);
    left.vz = right.vz = ((uint16)camera_view.proj);
    left.pad = right.pad = 0;
    SetRotMatrix(&camera_view.pose);
    matrix_rotate_short_dir(&left, &left);
    matrix_rotate_short_dir(&right, &right);
    proj = camera_view.proj;
    left.vx = terrain_project_extent(left.vx, proj);
    left.vz = terrain_project_extent(left.vz, proj);
    right.vx = terrain_project_extent(right.vx, proj);
    right.vz = terrain_project_extent(right.vz, proj);
    camera_ty = camera_view.pose.t[1];
    terrain_render.camera_offset.u.x = terrain_truncate_shift(0 - ((uint32)camera_view.pose.t[0]), 8);
    camera_tz = camera_view.pose.t[2];
    terrain_render.camera_offset.u.y = terrain_truncate_shift(0 - camera_ty, 8);
    terrain_render.camera_offset.u.z = terrain_truncate_shift(0 - camera_tz, 8);
    SetRotMatrix(&camera_view.view);
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 0);
    SetColorMatrix(&level_color_matrix);
    /* the SDK only reads this immutable matrix */
    SetLightMatrix((MATRIX *)&level_light_matrix);
    SetBackColor(level_colors.ambient.r, level_colors.ambient.g, level_colors.ambient.b);
    SetFarColor(level_colors.horizon[1].r, level_colors.horizon[1].g, level_colors.horizon[1].b);
    terrain_ordering = video_state.ordering + 64;
    memset(&terrain_far_packets, 0, sizeof(terrain_far_packets));
    memset(&terrain_near_packets, 0, sizeof(terrain_near_packets));
    memset(&terrain_quad_packets, 0, sizeof(terrain_quad_packets));
    bounds[0] = (sint16)(camera_x + (right.vz > 0 ? 2 : 0xFFFFFFFF));
    bounds[1] = (sint16)(camera_z + (right.vx < 0 ? 2 : 0xFFFFFFFF));
    bounds[2] = (sint16)(camera_x + (left.vz < 0 ? 2 : 0xFFFFFFFF));
    bounds[3] = (sint16)(camera_z + (left.vx > 0 ? 2 : 0xFFFFFFFF));
    bounds[4] = (sint16)(camera_x + (left.vx >> 2) + (left.vz < 0 ? 2 : 0) & 0xFFFE);
    bounds[5] = (sint16)(camera_z + (left.vz >> 2) + (left.vx > 0 ? 2 : 0) & 0xFFFE);
    bounds[6] = (sint16)(camera_x + (right.vx >> 2) + (right.vz > 0 ? 2 : 0) & 0xFFFE);
    bounds[7] = (sint16)(camera_z + (right.vz >> 2) + (right.vx < 0 ? 2 : 0) & 0xFFFE);
    SetFogNearFar(1280, 4096, camera_view.proj);
    terrain_scan_visible(0, bounds);
    SetFogNearFar(10240, 20480, camera_view.proj);
    shift = 1;
    for (detail = 1; detail < 3; ++detail, --shift)
    {
        uint32 mask = -(2 << detail), inc = 1 << (detail + 1);
        bounds[2] = bounds[4];
        bounds[3] = bounds[5];
        bounds[0] = bounds[6];
        bounds[1] = bounds[7];
        bounds[4] = (sint16)(camera_x + (left.vx >> shift) + (left.vz < 0 ? inc : 0) & mask);
        bounds[5] = (sint16)(camera_z + (left.vz >> shift) + (left.vx > 0 ? inc : 0) & mask);
        bounds[6] = (sint16)(camera_x + (right.vx >> shift) + (right.vz > 0 ? inc : 0) & mask);
        bounds[7] = (sint16)(camera_z + (right.vz >> shift) + (right.vx < 0 ? inc : 0) & mask);
        terrain_scan_visible(detail, bounds);
    }
    far_size = terrain_far_packets.completed;
    if (terrain_far_packets.page != NULL)
        far_size += terrain_far_packets.cursor - terrain_far_packets.page;
    far_size *= 28;
    near_size = terrain_near_packets.completed;
    if (terrain_near_packets.page != NULL)
        near_size += terrain_near_packets.cursor - terrain_near_packets.page;
    near_size *= 40;
    quad_size = terrain_quad_packets.completed;
    if (terrain_quad_packets.page != NULL)
        quad_size += terrain_quad_packets.cursor - terrain_quad_packets.page;
    quad_size *= 52;
    count = (sint32)(far_size * 0xB6DB6DB7) >> 2;
    if (terrain_render.peak_g3 < count)
        terrain_render.peak_g3 = count;
    count = (sint32)(near_size * 0xCCCCCCCD) >> 3;
    if (terrain_render.peak_gt3 < count)
        terrain_render.peak_gt3 = count;
    count = (sint32)(quad_size * 0xC4EC4EC5) >> 2;
    if (terrain_render.peak_gt4 < count)
        terrain_render.peak_gt4 = count;
    memset(&terrain_near_packets, 0, sizeof(terrain_near_packets));
    memset(&terrain_quad_packets, 0, sizeof(terrain_quad_packets));
    memset(&terrain_far_packets, 0, sizeof(terrain_far_packets));
}
