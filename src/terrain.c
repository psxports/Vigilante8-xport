#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vehicle.h"
#include "game_text.h"
#include "game_diagnostics.h"
#include "drive_controls.h"
#include "video_state.h"
#include "resource.h"
#include "ground_model.h"
#include "psx.h"
#include "xport.h"
#include "xport_trace.h"
#include "object_lifecycle.h"
#include "asset_stream.h"
#include "game.h"
#include "terrain.h"

TERRAIN_RENDER terrain_render;
TEXTURE terrain_tex;
uint16 terrain_mode;

static const UV terrain_uv_defaults[8][4] = {{{0x1F00}, {0x1F1F}, {0x0000}, {0x001F}}, {{0x1F1F}, {0x1F00}, {0x001F}, {0x0000}}, {{0x0000}, {0x1F00}, {0x001F}, {0x1F1F}}, {{0x1F00}, {0x0000}, {0x1F1F}, {0x001F}}, {{0x001F}, {0x0000}, {0x1F1F}, {0x1F00}}, {{0x0000}, {0x001F}, {0x1F00}, {0x1F1F}}, {{0x1F1F}, {0x001F}, {0x1F00}, {0x0000}}, {{0x001F}, {0x1F1F}, {0x0000}, {0x1F00}}};

UV terrain_uv_layout[8][4];

static TERRAIN_SURFACE terrain_surfaces[256];

void terrain_reset_surfaces(void)
{
    memset(terrain_surfaces, 0, sizeof(terrain_surfaces));
}

TERRAIN_SURFACE *terrain_surface(uint32 idx)
{
    XASSERT(idx < 256);
    if (idx >= 256)
        game_fatal("Terrain surface index outside owned table");
    return &terrain_surfaces[idx];
}

uint32 terrain_surface_corner_word(const TERRAIN_SURFACE *surface, uint32 corner)
{
    return surface->corner[corner].uv.uv | ((uint32)surface->corner[corner].page << 16);
}

uint32 terrain_surface_callback_word(const TERRAIN_SURFACE *surface)
{
    uintptr begin = (uintptr)terrain_surfaces;
    uintptr address = (uintptr)surface;
    uintptr offset;
    XASSERT(address >= begin && address - begin < sizeof(terrain_surfaces));
    if (address < begin || address - begin >= sizeof(terrain_surfaces))
        game_fatal("Surface callback outside owned table");
    offset = address - begin;
    XASSERT(offset % sizeof(*terrain_surfaces) == 0);
    if (offset % sizeof(*terrain_surfaces) != 0)
        game_fatal("Unaligned surface callback payload");
    /* the timer observes this original numeric identity, never a host address */
    return 0x8008F020u + (uint32)(offset / sizeof(*terrain_surfaces)) * 32u;
}

static struct
{
    TERRAIN_ZONE *zones[64];
    TERRAIN_ZONE *map[34 * 32];
} terrain;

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
    if (terrain.zones[0] == NULL)
        game_fatal("Cannot allocate default terrain zone");
    for (row = 0; row < 64; ++row)
        for (column = 0; column < 64; ++column)
            terrain.zones[0]->height_light[row][column] = 0x45FF;
    for (idx = 0; idx < 34u * 32u; ++idx)
        terrain.map[idx] = terrain.zones[0];
}

TERRAIN_ZONE *terrain_zone_at(uint32 x, uint32 z)
{
    sint32 offset = ((x >> 6) << 7) + ((z >> 6) << 2);
    sint32 idx = offset / 4;
    TERRAIN_ZONE *zone;
    /* retain the original flat-map aliases and both default border rows */
    XASSERT(idx >= -32 && idx < 33 * 32);
    if (idx < -32 || idx >= 33 * 32)
        game_fatal("Terrain query outside owned map");
    zone = terrain.map[idx + 32];
    XASSERT(zone != NULL);
    if (zone == NULL)
        game_fatal("Terrain map is not initialized");
    return zone;
}

uint32 terrain_load_zone(const uint8 *src, uint32 bytes)
{
    uint32 slot = 0, row, column, height, packed;
    TERRAIN_ZONE *zone;
    FUNCTION_MARKER(0x000057F0, "LOAD.DLL");
    if (src == NULL || bytes < 64u * 64u * 4u)
        game_fatal("Truncated terrain zone");
    while (slot < 64 && terrain.zones[slot] != NULL)
        ++slot;
    if (slot == 64)
        game_fatal("Terrain zone capacity exceeded");
    zone = calloc(1, sizeof(*zone));
    if (zone == NULL)
        game_fatal("Cannot allocate terrain zone");
    terrain.zones[slot] = zone;
    for (row = 0; row < 64; ++row)
    {
        for (column = 0; column < 64; ++column)
        {
            packed = src[2] >> 3;
            height = (src[0] << 8) | src[1];
            height -= 512;
            zone->height_light[row][column] = height | (packed << 11);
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
    if (src == NULL || bytes < 32u * 32u * 2u)
        game_fatal("Truncated terrain map");
    game_flow.level_bounds.z_min = 0x08000000;
    game_flow.level_bounds.x_min = 0x08000000;
    game_flow.level_bounds.z_max = 0;
    game_flow.level_bounds.x_max = 0;
    for (row = 0; row < 32; ++row)
    {
        for (column = 0; column < 32; ++column)
        {
            zone = (src[0] << 8) | src[1];
            if (zone >= 64 || terrain.zones[zone] == NULL)
                game_fatal("Terrain map references unloaded zone");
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
    uint32 kind;
    FUNCTION_MARKER(0x80029C64, "SLUS_005.10");
    zone = terrain_zone_at(x, z);
    kind = zone->material[x & 63][z & 63];
    return terrain_surface(kind);
}

uint32 terrain_height_val(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80029DA4, "SLUS_005.10");
    return *terrain_height_cell(x, z) & 0x7FF;
}

const TERRAIN_SURFACE *terrain_surface_at(uint32 x, uint32 z)
{
    TERRAIN_ZONE *cell;
    FUNCTION_MARKER(0x800255F4u, "SLUS_005.10");
    cell = terrain_zone_at(x >> 16, z >> 16);
    return terrain_surface(cell->material[(x >> 16) & 63u][(z >> 16) & 63u]);
}

void terrain_apply_water_frame(const TERRAIN_SURFACE *frame)
{
    uint32 rec;
    for (rec = 0; rec < TERRAIN_WATER_SURFACES; ++rec)
        terrain_surfaces[50 + rec] = frame[rec];
}

TERRAIN_WATER_ANIMATION *terrain_build_water_frames(sint32 idx)
{
    TERRAIN_WATER_ANIMATION *recs;
    PSX_RECT rect;
    uint32 row;
    uint32 stride;
    uint32 remainder;
    uint32 base_x;
    uint32 base_y;
    const TERRAIN_SURFACE *surface;
    uint32 i;
    /* original occurrences
     * HOOVRDAM.DLL:0x00000190
     * VALLYFRM.DLL:0x000000E8
     */
    recs = calloc(1, sizeof(*recs));
    if (recs == NULL)
        game_fatal("Cannot allocate water animation");
    tex_rects(&terrain_tex, &rect, NULL);
    row = idx / 16;
    stride = terrain_mode;
    remainder = idx - (row << 4);
    base_x = remainder * stride + rect.x * 2;
    base_y = row * stride + rect.y;
    surface = terrain_surface(idx);
    for (i = 0; i < 32; ++i)
    {
        TERRAIN_SURFACE *target = &recs->frame[i / TERRAIN_WATER_SURFACES][i % TERRAIN_WATER_SURFACES];
        uint32 size = terrain_mode;
        uint32 x = base_x + (((i / 4) * 2 + (i & 1)) * size) / 2;
        uint32 y = base_y + ((i & 2) * size) / 4;
        uint32 uv = (x & 127) + (y << 8);
        uint32 page;
        uint32 edge;
        target->corner[2].uv.uv = uv;
        page = ((y & 256) >> 4) | (((sint32)(x + (x >> 31)) >> 7) & 15) | 128 | ((y & 512) << 2);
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
    return (uint32)(((sint32)a) * (sint64)(sint32)b);
}

static uint32 fixed16_truncate(uint32 val)
{
    if ((sint32)val < 0)
        val += 0xFFFFu;
    return ((sint32)val >> 16);
}

sint16 *terrain_triangle_n(uint32 x, uint32 z, sint16 *output)
{
    TERRAIN_ZONE *zone0, *zone1, *zone2;
    uint32 ix, iz, base, adjacent;
    FUNCTION_MARKER(0x80025648u, "SLUS_005.10");
    ix = x >> 16;
    iz = z >> 16;
    if ((x & 0xFFFFu) + (z & 0xFFFFu) <= 0xFFFFu)
    {
        zone0 = terrain_zone_at(ix, iz);
        zone1 = terrain_zone_at(ix + 1u, iz);
        base = terrain_zone_height_val(zone0, ix, iz);
        adjacent = terrain_zone_height_val(zone1, ix + 1u, iz);
        output[1] = -32;
        output[0] = (sint16)(adjacent - base);
        zone2 = terrain_zone_at(ix, iz + 1u);
        output[2] = (sint16)(terrain_zone_height_val(zone2, ix, iz + 1u) - base);
    }
    else
    {
        zone0 = terrain_zone_at(ix + 1u, iz + 1u);
        zone1 = terrain_zone_at(ix, iz + 1u);
        base = terrain_zone_height_val(zone0, ix + 1u, iz + 1u);
        adjacent = terrain_zone_height_val(zone1, ix, iz + 1u);
        output[1] = -32;
        output[0] = (sint16)(base - adjacent);
        zone2 = terrain_zone_at(ix + 1u, iz);
        output[2] = (sint16)(base - terrain_zone_height_val(zone2, ix + 1u, iz));
    }
    return output;
}

sint16 *terrain_smooth_n(sint32 x, sint32 z, sint16 *output)
{
    uint32 raw_x;
    uint32 raw_z;
    sint32 corrected;
    uint32 ix;
    uint32 iz;
    uint32 fx;
    uint32 fz;
    uint32 mx;
    uint32 mz;
    TERRAIN_ZONE *p00, *p10, *p01, *p20, *p11, *p21, *p02, *p12;
    uint32 h00, h10, h01, h20, h11, h21, h02, h12;
    uint32 dx0, dx1, dz0, dz1, val;
    FUNCTION_MARKER(0x80025800u, "SLUS_005.10");
    raw_x = x - 0x8000u;
    raw_z = z - 0x8000u;
    corrected = (sint32)raw_x < 0 ? x + 0x7FFFu : raw_x;
    ix = (corrected >> 16);
    fx = raw_x - (ix << 16);
    corrected = (sint32)raw_z < 0 ? z + 0x7FFFu : raw_z;
    iz = (corrected >> 16);
    fz = raw_z - (iz << 16);
    p00 = terrain_zone_at(ix, iz);
    p10 = terrain_zone_at(ix + 1u, iz);
    h00 = terrain_zone_height_val(p00, ix, iz);
    h10 = terrain_zone_height_val(p10, ix + 1u, iz);
    p01 = terrain_zone_at(ix, iz + 1u);
    h01 = terrain_zone_height_val(p01, ix, iz + 1u);
    p20 = terrain_zone_at(ix + 2u, iz);
    p11 = terrain_zone_at(ix + 1u, iz + 1u);
    mx = 0x10000u - fx;
    h20 = terrain_zone_height_val(p20, ix + 2u, iz);
    p21 = terrain_zone_at(ix + 2u, iz + 1u);
    h11 = terrain_zone_height_val(p11, ix + 1u, iz + 1u);
    h21 = terrain_zone_height_val(p21, ix + 2u, iz + 1u);
    dx0 = fixed16_truncate(mul_low(h10 - h00, mx) + mul_low(h20 - h10, fx));
    dx1 = fixed16_truncate(mul_low(h11 - h01, mx) + mul_low(h21 - h11, fx));
    mz = 0x10000u - fz;
    val = fixed16_truncate(mul_low(dx0, mz) + mul_low(dx1, fz));
    output[0] = (sint16)val;
    output[1] = -32;
    p02 = terrain_zone_at(ix, iz + 2u);
    h02 = terrain_zone_height_val(p02, ix, iz + 2u);
    p12 = terrain_zone_at(ix + 1u, iz + 2u);
    h12 = terrain_zone_height_val(p12, ix + 1u, iz + 2u);
    dz0 = fixed16_truncate(mul_low(h01 - h00, mz) + mul_low(h02 - h01, fz));
    dz1 = fixed16_truncate(mul_low(h11 - h10, mz) + mul_low(h12 - h11, fz));
    output[2] = (sint16)fixed16_truncate(mul_low(dz0, mx) + mul_low(dz1, fx));
    return output;
}

uint32 terrain_height_at(uint32 x, uint32 z)
{
    uint32 xi = x >> 16, zi = z >> 16, xf = x & 65535u, zf = z & 65535u;
    TERRAIN_ZONE *zone0, *zone1, *zone2;
    uint32 height;
    uint32 hx;
    uint32 hz;
    sint32 accumulator;
    FUNCTION_MARKER(0x80025400u, "SLUS_005.10");
    if (xf + zf <= 65535u)
    {
        zone0 = terrain_zone_at(xi, zi);
        zone1 = terrain_zone_at(xi + 1u, zi);
        height = zone0->height_light[xi & 63u][zi & 63u] & 2047u;
        hx = zone1->height_light[(xi + 1u) & 63u][zi & 63u] & 2047u;
        zone2 = terrain_zone_at(xi, zi + 1u);
        hz = zone2->height_light[xi & 63u][(zi + 1u) & 63u] & 2047u;
    }
    else
    {
        zone0 = terrain_zone_at(xi + 1u, zi + 1u);
        zone1 = terrain_zone_at(xi, zi + 1u);
        height = zone0->height_light[(xi + 1u) & 63u][(zi + 1u) & 63u] & 2047u;
        hx = zone1->height_light[xi & 63u][(zi + 1u) & 63u] & 2047u;
        zone2 = terrain_zone_at(xi + 1u, zi);
        hz = zone2->height_light[(xi + 1u) & 63u][zi & 63u] & 2047u;
        xf = 65536u - xf;
        zf = 65536u - zf;
    }
    accumulator = (height << 16) + xf * (hx - height) + zf * (hz - height);
    return (accumulator / 32);
}
