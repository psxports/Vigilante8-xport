#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "road_surface.h"
#include "psx_gpu.h"

ROAD_SURFACE road_surface;

void scene_allocate_storage(uint32 material_count, uint32 junction_count)
{
    FUNCTION_MARKER(0x80041D40, "SLUS_005.10");
    road_surface.head = road_surface.tail = NULL;
    road_surface.material_count = material_count;
    road_surface.materials = calloc(material_count, sizeof(*road_surface.materials));
    if (material_count != 0u && road_surface.materials == NULL)
        game_fatal("Cannot allocate road materials");
    road_graph_allocate(junction_count);
}

ROAD_MATERIAL *road_surface_material(uint32 idx)
{
    if (idx >= road_surface.material_count)
        game_fatal("Invalid road material index");
    return &road_surface.materials[idx];
}

ROAD_STRIP *road_strip_create(uint32 count)
{
    ROAD_STRIP *strip;
    size_t pairs;
    FUNCTION_MARKER(0x0000243C, "LOAD.DLL");
    pairs = (size_t)count + 1u;
    if (pairs <= count || pairs > ((size_t)-1 - sizeof(*strip)) / (2u * sizeof(strip->v[0])))
        game_fatal("Road strip allocation overflow");
    strip = malloc(sizeof(*strip) + pairs * 2u * sizeof(strip->v[0]));
    if (strip == NULL)
        game_fatal("Cannot allocate road strip");
    strip->seg_count = count;
    return strip;
}

void scene_release_storage(void)
{
    ROAD_STRIP *strip, *next;
    uint32 idx;
    FUNCTION_MARKER(0x80041E80, "SLUS_005.10");
    strip = road_surface.head;
    while (strip != NULL)
    {
        next = strip->next;
        free(strip);
        strip = next;
    }
    road_surface.head = road_surface.tail = NULL;
    road_graph_release();
    for (idx = 0; idx < road_surface.material_count; ++idx)
    {
        ROAD_MATERIAL *material = &road_surface.materials[idx];
        if (material->tex.ready != 0)
        {
            if ((material->flags & 2u) != 0u)
            {
                gpu_packet_free(material->prims.gt);
                gpu_packet_free(material->subdiv_prims.gt);
            }
            else
            {
                gpu_packet_free(material->prims.ft);
                gpu_packet_free(material->subdiv_prims.ft);
            }
        }
    }
    free(road_surface.materials);
    road_surface.materials = NULL;
    road_surface.material_count = 0;
}

static void road_sample_vertex(const ROAD_STRIP *object, ROAD_VERTEX *v0)
{
    uint32 offset_x = v0->pos.x;
    uint32 origin_x = object->pos.x;
    uint32 offset_z = v0->pos.z;
    uint32 origin_z = object->pos.z;
    sint32 x = origin_x + (offset_x << 8);
    sint32 z = origin_z + (offset_z << 8);
    uint32 height = terrain_height_at(x, z);
    uint32 origin_y = object->pos.y;
    uint32 cell_x;
    uint32 cell_z;
    TERRAIN_ZONE *cell;
    uint32 material;
    v0->pos.y = (sint32)(height - origin_y) >> 8;
    cell_x = x / 65536;
    cell_z = z / 65536;
    cell = terrain_zone_at(cell_x, cell_z);
    material = cell->height_light[cell_x & 63][cell_z & 63];
    v0->shade = (material >> 11) << 2;
}

static uint32 road_strip_resample(ROAD_STRIP *strip)
{
    uint32 count, idx = 0;
    FUNCTION_MARKER(0x800420F4, "SLUS_005.10");
    count = strip->seg_count;
    if ((sint32)count < 0)
        return count;
    for (;;)
    {
        road_sample_vertex(strip, &strip->v[idx * 2u]);
        road_sample_vertex(strip, &strip->v[idx * 2u + 1u]);
        count = strip->seg_count;
        ++idx;
        if ((sint32)count < (sint32)idx)
            return 1;
    }
}

void road_surface_resample_area(uint32 x, uint32 z, uint32 radius)
{
    ROAD_STRIP *strip = road_surface.head, *next;
    FUNCTION_MARKER(0x800422D8, "SLUS_005.10");
    while (strip != NULL)
    {
        uint32 delta_z = strip->pos.z, delta_x = strip->pos.x;
        uint32 extent;
        next = strip->next;
        delta_z -= z;
        if ((sint32)delta_z < 0)
            delta_z = -delta_z;
        delta_x -= x;
        if ((sint32)delta_x < 0)
            delta_x = -delta_x;
        if ((sint32)delta_z < (sint32)delta_x)
            delta_z = delta_x;
        extent = strip->radius;
        if ((sint32)delta_z < (sint32)(extent + radius))
            (void)road_strip_resample(strip);
        strip = next;
    }
}

static void road_project_vertex(const ROAD_VERTEX *v0)
{
    xport_gte_write_data(0, ((uint16)v0->pos.x) | ((uint32)(uint16)v0->pos.y << 16));
    xport_gte_write_data(1, ((uint16)v0->pos.z) | ((uint32)v0->shade << 16));
    xport_gte_execute(0x180001);
}

static void scene_store_midpoint(uint32 slot, sint32 x, sint32 y, sint32 z)
{
    x /= 2;
    y /= 2;
    z /= 2;
    xport_gte_write_data(slot * 2, (uint16)x | ((uint32)(uint16)y << 16));
    xport_gte_write_data(slot * 2 + 1, z);
}

static void scene_midpoint_fan(const ROAD_VERTEX *a, const ROAD_VERTEX *b, const ROAD_VERTEX *c)
{
    sint32 ax = a->pos.x, bx = b->pos.x;
    sint32 ay = a->pos.y, by = b->pos.y;
    sint32 az = a->pos.z, bz = b->pos.z;
    sint32 cx, cy, cz;
    scene_store_midpoint(1, ax + bx, ay + by, az + bz);
    cx = c->pos.x;
    cy = c->pos.y;
    cz = c->pos.z;
    scene_store_midpoint(2, ax + cx, ay + cy, az + cz);
}

static void scene_midpoint_center(const ROAD_VERTEX *b, const ROAD_VERTEX *c, const ROAD_VERTEX *d)
{
    sint32 bx = b->pos.x, dx = d->pos.x;
    sint32 by = b->pos.y, dy = d->pos.y;
    sint32 bz = b->pos.z, dz = d->pos.z;
    sint32 cx, cy, cz;
    scene_store_midpoint(0, bx + dx, by + dy, bz + dz);
    cx = c->pos.x;
    cy = c->pos.y;
    cz = c->pos.z;
    scene_store_midpoint(1, cx + dx, cy + dy, cz + dz);
    scene_store_midpoint(2, bx + cx, by + cy, bz + cz);
}

static void scene_mid_color(POLY_GT4 *pool, const ROAD_VERTEX *v0, const ROAD_VERTEX *v1, const uint8 (*corners)[2], uint32 count)
{
    uint32 val = (((sint16)v0->shade) + ((sint16)v1->shade)) / 2;
    uint32 color = ((val << 8) + val);
    uint32 i;
    color = ((color << 8) + val) | 0x3C000000;
    for (i = 0; i < count; ++i)
        pool[corners[i][0]].p[corners[i][1]].rgbc.rgbc = color;
}

static void scene_subdiv_object(ROAD_MATERIAL *model, const ROAD_VERTEX *v0, uint32 *ordering_base, ROAD_PACKETS subdiv_base, uint32 quad)
{
    POLY_GT4 *poly_gt = NULL;
    POLY_FT4 *poly_ft = NULL;
    uint32 cursor, i, xy, depth, delta_b, delta_c, depths[4], head;
    uint32 *ordering;
    const ROAD_VERTEX *a = v0 - 3, *b = v0 - 2, *c = v0 - 1, *d = v0;
    uint32 color_count = quad ? 4 : 1;
    sint32 minimum, maximum, x;
    const uint8 ab[2][2] = {{1, 0}, {0, 1}}, ac[2][2] = {{2, 0}, {0, 2}};
    const uint8 cd[2][2] = {{3, 2}, {2, 3}}, bd[2][2] = {{3, 1}, {1, 3}};
    const uint8 bc[4][2] = {{3, 0}, {2, 1}, {1, 2}, {0, 3}};
    if ((sint32)xport_gte_read_data(17) <= 0 && (sint32)xport_gte_read_data(18) <= 0 && (sint32)xport_gte_read_data(19) <= 0)
        return;
    cursor = model->subdiv_cursor;
    if (!quad)
        subdiv_base.ft = model->subdiv_prims.ft;
    if (cursor >= model->subdiv_count)
        game_fatal("Invalid road subdivision cursor");
    if (quad)
        poly_gt = subdiv_base.gt + (size_t)cursor * 4u;
    else
        poly_ft = subdiv_base.ft + (size_t)cursor * 4u;
    for (i = 0; i < 3; ++i)
        if (quad)
            poly_gt[i].p[i].xy.xy = xport_gte_read_data(12 + i);
        else
            poly_ft[i].p[i].xy.xy = xport_gte_read_data(12 + i);
    minimum = maximum = (sint16)xport_gte_read_data(12);
    for (i = 1; i < 3; ++i)
    {
        xy = xport_gte_read_data(12 + i);
        x = (sint16)xy;
        if (x < minimum)
            minimum = x;
        if (x > maximum)
            maximum = x;
    }
    depth = xport_gte_read_data(17);
    delta_b = xport_gte_read_data(18) - depth;
    delta_c = xport_gte_read_data(19) - depth;
    depth = (depth << 2) + delta_b + delta_c;
    xport_gte_write_data(0, ((uint16)d->pos.x) | ((uint32)(uint16)d->pos.y << 16));
    xport_gte_write_data(1, ((uint16)d->pos.z) | ((uint32)d->shade << 16));
    scene_midpoint_fan(a, b, c);
    xport_gte_execute(0x280030);
    for (i = 0; i < color_count; ++i)
    {
        uint32 color = a[i].shade;
        RGBC *rgbc = quad ? &poly_gt[i].p[i].rgbc : &poly_ft[0].rgbc;
        rgbc->r = color;
        rgbc->g = color;
        rgbc->b = color;
    }
    x = (sint16)xport_gte_read_data(12);
    if ((minimum < x ? minimum : x) < 320 && (maximum > x ? maximum : x) >= 0)
    {
        if (quad)
            poly_gt[3].p[3].xy.xy = xport_gte_read_data(12);
        else
            poly_ft[3].p[3].xy.xy = xport_gte_read_data(12);
        xy = xport_gte_read_data(13);
        if (quad)
            poly_gt[1].p[0].xy.xy = xy;
        else
            poly_ft[1].p[0].xy.xy = xy;
        if (quad)
            poly_gt[0].p[1].xy.xy = xy;
        else
            poly_ft[0].p[1].xy.xy = xy;
        xy = xport_gte_read_data(14);
        if (quad)
            poly_gt[2].p[0].xy.xy = xy;
        else
            poly_ft[2].p[0].xy.xy = xy;
        if (quad)
            poly_gt[0].p[2].xy.xy = xy;
        else
            poly_ft[0].p[2].xy.xy = xy;
        depths[0] = depth;
        depths[1] = depth + (delta_b << 1);
        depths[2] = depth + (delta_c << 1);
        depths[3] = depth + (delta_b << 1) + (delta_c << 1);
        for (i = 0; i < 4; ++i)
        {
            ordering = video_ordering_slot(ordering_base, (sint32)depths[i] >> 5);
            head = *ordering;
            if (quad)
            {
                *ordering = gpu_packet_link((uintptr)&poly_gt[i]);
                poly_gt[i].tag = head | 0x0C000000;
            }
            else
            {
                *ordering = gpu_packet_link((uintptr)&poly_ft[i]);
                poly_ft[i].tag = head | 0x09000000;
            }
        }
        scene_midpoint_center(b, c, d);
        xport_gte_execute(0x280030);
        if (quad)
        {
            scene_mid_color(poly_gt, a, b, ab, 2);
            scene_mid_color(poly_gt, a, c, ac, 2);
            scene_mid_color(poly_gt, c, d, cd, 2);
            scene_mid_color(poly_gt, b, d, bd, 2);
            scene_mid_color(poly_gt, b, c, bc, 4);
        }
        else
        {
            xy = poly_ft[0].rgbc.rgbc;
            poly_ft[3].rgbc.rgbc = xy;
            poly_ft[2].rgbc.rgbc = xy;
            poly_ft[1].rgbc.rgbc = xy;
        }
        xy = xport_gte_read_data(12);
        if (quad)
            poly_gt[3].p[1].xy.xy = xy;
        else
            poly_ft[3].p[1].xy.xy = xy;
        if (quad)
            poly_gt[1].p[3].xy.xy = xy;
        else
            poly_ft[1].p[3].xy.xy = xy;
        xy = xport_gte_read_data(13);
        if (quad)
            poly_gt[3].p[2].xy.xy = xy;
        else
            poly_ft[3].p[2].xy.xy = xy;
        if (quad)
            poly_gt[2].p[3].xy.xy = xy;
        else
            poly_ft[2].p[3].xy.xy = xy;
        xy = xport_gte_read_data(14);
        if (quad)
            poly_gt[3].p[0].xy.xy = xy;
        else
            poly_ft[3].p[0].xy.xy = xy;
        if (quad)
            poly_gt[2].p[1].xy.xy = xy;
        else
            poly_ft[2].p[1].xy.xy = xy;
        if (quad)
            poly_gt[1].p[2].xy.xy = xy;
        else
            poly_ft[1].p[2].xy.xy = xy;
        if (quad)
            poly_gt[0].p[3].xy.xy = xy;
        else
            poly_ft[0].p[3].xy.xy = xy;
        cursor = model->subdiv_cursor;
        head = model->subdiv_count;
        ++cursor;
        model->subdiv_cursor = cursor == head ? 0 : cursor;
    }
    xport_gte_write_data(0, ((uint16)b->pos.x) | ((uint32)(uint16)b->pos.y << 16));
    xport_gte_write_data(1, ((uint16)b->pos.z) | ((uint32)b->shade << 16));
    xport_gte_write_data(2, ((uint16)c->pos.x) | ((uint32)(uint16)c->pos.y << 16));
    xport_gte_write_data(3, ((uint16)c->pos.z) | ((uint32)c->shade << 16));
    xport_gte_write_data(4, ((uint16)d->pos.x) | ((uint32)(uint16)d->pos.y << 16));
    xport_gte_write_data(5, ((uint16)d->pos.z) | ((uint32)d->shade << 16));
    xport_gte_execute(0x280030);
}

static void road_strip_draw_prims(const ROAD_STRIP *object)
{
    ROAD_MATERIAL *model;
    uint32 pal, quad;
    POLY_GT4 *poly_gt = NULL;
    POLY_FT4 *poly_ft = NULL;
    uint32 *ordering_base;
    const ROAD_VERTEX *v;
    uint32 seg_idx = 0, head, i, color;
    uint32 *ordering;
    uint32 cursor, capacity, count;
    ROAD_PACKETS prim_base, subdiv_base = {.ft = NULL};
    uint32 color_count;
    sint32 threshold;
    FUNCTION_MARKER(0x80040E5C, "SLUS_005.10");
    model = object->material;
    ordering_base = video_state.ordering + 16;
    pal = model->tex.clut;
    threshold = model->near_depth;
    road_project_vertex(&object->v[0]);
    road_project_vertex(&object->v[1]);
    cursor = model->prim_cursor;
    count = object->seg_count;
    capacity = model->prim_count;
    if ((sint32)(cursor + count) >= (sint32)capacity)
        model->prim_cursor = 0;
    quad = (model->flags & 2) != 0;
    color_count = quad ? 4 : 1;
    cursor = model->prim_cursor;
    prim_base = model->prims;
    count = object->seg_count;
    if (quad)
        subdiv_base = model->subdiv_prims;
    if (object->seg_count > capacity)
        game_fatal("Road packet capacity exceeded");
    if (quad)
        poly_gt = prim_base.gt + cursor;
    else
        poly_ft = prim_base.ft + cursor;
    while ((sint32)seg_idx < (sint32)count)
    {
        v = &object->v[(size_t)seg_idx * 2u + 3u];
        road_project_vertex(v - 1);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) >= 0)
        {
            road_project_vertex(v);
        }
        else if ((sint32)xport_gte_read_data(18) < threshold)
        {
            scene_subdiv_object(model, v, ordering_base, subdiv_base, quad);
        }
        else if ((sint32)xport_gte_read_flag() >= 0)
        {
            if (quad)
            {
                poly_gt->p[0].xy.xy = xport_gte_read_data(12);
                poly_gt->p[1].xy.xy = xport_gte_read_data(13);
                poly_gt->p[2].xy.xy = xport_gte_read_data(14);
            }
            else
            {
                poly_ft->p[0].xy.xy = xport_gte_read_data(12);
                poly_ft->p[1].xy.xy = xport_gte_read_data(13);
                poly_ft->p[2].xy.xy = xport_gte_read_data(14);
            }
            road_project_vertex(v);
            for (i = 0; i < color_count; ++i)
            {
                RGBC *rgbc;
                color = (v - 3 + i)->shade;
                rgbc = quad ? &poly_gt->p[i].rgbc : &poly_ft->rgbc;
                rgbc->r = color;
                rgbc->g = color;
                rgbc->b = color;
            }
            if (quad)
                poly_gt->p[3].xy.xy = xport_gte_read_data(14);
            else
                poly_ft->p[3].xy.xy = xport_gte_read_data(14);
            xport_gte_execute(0x168002E);
            if (quad)
                poly_gt->p[0].attr = pal + ((xport_gte_read_data(8) >> 8) << 6);
            else
                poly_ft->p[0].attr = pal + ((xport_gte_read_data(8) >> 8) << 6);
            ordering = video_ordering_slot(ordering_base, xport_gte_read_data(7) >> 1);
            head = *ordering;
            if (quad)
            {
                *ordering = gpu_packet_link((uintptr)poly_gt);
                poly_gt->tag = head | 0x0C000000;
                ++poly_gt;
            }
            else
            {
                *ordering = gpu_packet_link((uintptr)poly_ft);
                poly_ft->tag = head | 0x09000000;
                ++poly_ft;
            }
            model->prim_cursor = model->prim_cursor + 1;
        }
        count = object->seg_count;
        ++seg_idx;
    }
}

static void road_strip_draw(const ROAD_STRIP *object)
{
    FUNCTION_MARKER(0x80040E38, "SLUS_005.10");
    road_strip_draw_prims(object);
}

void road_surface_draw(void)
{
    VECTOR3 output;
    ROAD_STRIP *object, *next;
    const sint32 *pos;
    uint32 i, bound;
    sint32 count, x, y, z;
    ROAD_JUNCTION *junction;
    FUNCTION_MARKER(0x80041FD4, "SLUS_005.10");
    object = road_surface.head;
    while (object != NULL)
    {
        next = object->next;
        bound = object->radius;
        pos = object->pos.v;
        if (visibility_test(pos, bound) != 0)
        {
            (void)matrix_transform_long(&camera_view.view, pos, output.v);
            if (output.v[2] <= 0x1FFFFF)
            {
                SetRotMatrix(&camera_view.view);
                x = output.v[0];
                y = output.v[1];
                z = output.v[2];
                xport_gte_write_control(5, x >> 8);
                xport_gte_write_control(6, y >> 8);
                xport_gte_write_control(7, z >> 8);
                road_strip_draw(object);
            }
        }
        object = next;
    }
    count = road_graph.junction_count;
    i = 0;
    while ((sint32)i < count)
    {
        junction = road_graph.junctions[i];
        if (junction->model != NULL)
            scene_draw_point_model(junction);
        count = road_graph.junction_count;
        ++i;
    }
}
