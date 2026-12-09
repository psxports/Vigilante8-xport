#include <stdlib.h>
#include "game.h"
#include "road.h"
#include <string.h>
#include "road.h"
#include "psx_gpu.h"

ROAD_GRAPH road_graph;

void road_graph_allocate(uint32 count)
{
    road_graph.junction_count = count;
    road_graph.junctions = calloc(count, sizeof(*road_graph.junctions));
    XASSERT((count == 0) || (road_graph.junctions != NULL));
}

ROAD_JUNCTION *road_graph_junction(uint32 idx)
{
    XASSERT((idx < road_graph.junction_count) && (road_graph.junctions[idx] != NULL));
    return road_graph.junctions[idx];
}

static void road_junction_destroy(ROAD_JUNCTION *junction)
{
    uint32 idx = 0, owner;
    ROAD_CURVE *curve;
    ROAD_JUNCTION *other;
    FUNCTION_MARKER(0x80041DA0, "SLUS_005.10");
    while (idx < junction->curve_count)
    {
        curve = junction->curves[idx];
        owner = curve->endpoint[1] == junction;
        other = curve->endpoint[1 - owner];
        if (other == NULL)
            free(curve);
        else
            curve->endpoint[owner] = NULL;
        ++idx;
    }
    if (junction->model != NULL)
    {
        free(junction->vertices);
        model_destroy(junction->model);
    }
    free(junction->curves);
    free(junction);
}

void road_graph_release(void)
{
    uint32 idx = 0;
    while (idx < road_graph.junction_count)
    {
        road_junction_destroy(road_graph.junctions[idx]);
        ++idx;
    }
    free(road_graph.junctions);
    road_graph.junctions = NULL;
    road_graph.junction_count = 0;
}

static uint32 curve_truncate(uint32 val, sint32 divisor)
{
    return (sint32)val / divisor;
}

uint32 road_curve_evaluate(const ROAD_CURVE *curve, sint32 parameter, sint32 *pos, VECTOR *dir)
{
    const ROAD_JUNCTION *start;
    const ROAD_JUNCTION *end;
    uint32 start_tangent_x;
    uint32 end_tangent_x;
    uint32 start_x;
    uint32 end_x;
    uint32 start_z;
    uint32 end_z;
    uint32 start_tangent_z;
    uint32 end_tangent_z;
    uint32 parameter_word = parameter;
    uint32 cubic_x;
    uint32 cubic_z;
    uint32 quadratic_x;
    uint32 quadratic_z;
    uint32 linear_x;
    uint32 linear_z;
    uint32 result_x;
    uint32 result_z;
    uint32 result_y;
    uint32 derivative_z;
    FUNCTION_MARKER(0x80042390, "SLUS_005.10");
    start = curve->endpoint[0];
    end = curve->endpoint[1];
    start_tangent_x = curve->tangent[0][0];
    end_tangent_x = curve->tangent[1][0];
    start_x = start->pos.x;
    end_x = end->pos.x;
    cubic_x = curve_truncate((start_x - end_x) * 2 + (start_tangent_x - end_tangent_x) * 3, 16);
    cubic_x = curve_truncate(cubic_x * parameter_word, 4096);
    start_z = start->pos.z;
    end_z = end->pos.z;
    start_tangent_z = curve->tangent[0][1];
    end_tangent_z = curve->tangent[1][1];
    cubic_z = curve_truncate((start_z - end_z) * 2 + (start_tangent_z - end_tangent_z) * 3, 16);
    cubic_z = curve_truncate(cubic_z * parameter_word, 4096);
    quadratic_x = curve_truncate((end_x - start_x) * 3 - start_tangent_x * 6 + end_tangent_x * 3, 16);
    quadratic_z = curve_truncate((end_z - start_z) * 3 - start_tangent_z * 6 + end_tangent_z * 3, 16);
    linear_x = curve_truncate(start_tangent_x * 3, 16);
    linear_z = curve_truncate(start_tangent_z * 3, 16);
    result_x = curve_truncate((curve_truncate((cubic_x + quadratic_x) * parameter_word, 4096) + linear_x) * parameter_word, 256);
    start = curve->endpoint[0];
    pos[0] = result_x + start->pos.x;
    result_z = curve_truncate((curve_truncate((cubic_z + quadratic_z) * parameter_word, 4096) + linear_z) * parameter_word, 256);
    start = curve->endpoint[0];
    result_z += start->pos.z;
    pos[2] = result_z;
    if (((uint32)curve->flags & 8) != 0)
    {
        start = curve->endpoint[0];
        result_y = start->pos.y;
    }
    else if (((uint32)curve->flags & 1) != 0)
    {
        uint32 start_y;
        end = curve->endpoint[1];
        start = curve->endpoint[0];
        start_y = start->pos.y;
        result_y = start_y + curve_truncate(parameter_word * (end->pos.y - start_y), 4096);
    }
    else
    {
        result_y = terrain_height_at(pos[0], result_z);
    }
    pos[1] = result_y;
    dir->vx = curve_truncate(curve_truncate((cubic_x * 3 + quadratic_x * 2) * parameter_word, 4096) + linear_x, 256);
    derivative_z = curve_truncate(curve_truncate((cubic_z * 3 + quadratic_z * 2) * parameter_word, 4096) + linear_z, 256);
    dir->vz = derivative_z;
    return derivative_z;
}

ROAD_CURVE *road_curve_next(ROAD_CURVE *curve, uint32 *dir)
{
    uint32 idx;
    ROAD_JUNCTION *sel;
    ROAD_CURVE **entry;
    sint32 i = 0;
    sint32 count;
    FUNCTION_MARKER(0x80042698, "SLUS_005.10");
    idx = *dir;
    XASSERT(idx < 2u);
    sel = curve->endpoint[idx];
    if (((sint16)sel->curve_count) <= 0)
        return 0;
    entry = sel->curves;
    for (;;)
    {
        ROAD_CURVE *candidate = *entry;
        if (candidate != curve)
        {
            if ((uint32)candidate->kind == (uint32)curve->kind)
            {
                uint32 reversed = candidate->endpoint[0] == sel;
                *dir = reversed;
                return *entry;
            }
        }
        count = (sint16)sel->curve_count;
        i = (uint32)i + 1;
        ++entry;
        if (i >= count)
            return 0;
    }
}

static uint32 curve_midpoint(uint32 left, uint32 right)
{
    return (sint32)(left + right) / 2;
}

static uint32 curve_endpoint_gap(const uint32 *control, uint32 axis, uint32 val)
{
    uint32 low = (sint32)control[6 + axis] < (sint32)control[axis] ? 6 : 0;
    uint32 upper_delta = val - control[6 - low + axis];
    uint32 lower_delta = val - control[low + axis];
    return ((sint32)upper_delta > 0 ? upper_delta : 0) - ((sint32)lower_delta < 0 ? lower_delta : 0);
}

uint32 road_curve_nearest_parameter(const ROAD_CURVE *curve, const sint32 *pos, sint32 *subcurve)
{
    uint32 control[8];
    uint32 left[8];
    uint32 right[8];
    const ROAD_JUNCTION *point;
    uint32 lower = 0;
    uint32 upper = 4096;
    uint32 refine_i;
    uint32 axis;
    uint32 i;
    FUNCTION_MARKER(0x80042724, "SLUS_005.10");
    point = curve->endpoint[0];
    control[0] = point->pos.x;
    point = curve->endpoint[0];
    control[1] = point->pos.z;
    point = curve->endpoint[0];
    control[2] = point->pos.x + curve->tangent[0][0];
    point = curve->endpoint[0];
    control[3] = point->pos.z + curve->tangent[0][1];
    point = curve->endpoint[1];
    control[4] = point->pos.x + curve->tangent[1][0];
    point = curve->endpoint[1];
    control[5] = point->pos.z + curve->tangent[1][1];
    point = curve->endpoint[1];
    control[6] = point->pos.x;
    point = curve->endpoint[1];
    control[7] = point->pos.z;
    for (refine_i = 0; refine_i < 8; ++refine_i)
    {
        uint32 query_x;
        uint32 query_z;
        sint32 left_gap;
        sint32 right_gap;
        uint32 middle_parameter = (lower + upper) / 2;
        for (axis = 0; axis < 2; ++axis)
        {
            uint32 middle = curve_midpoint(control[2 + axis], control[4 + axis]);
            uint32 center;
            left[axis] = control[axis];
            left[2 + axis] = curve_midpoint(control[axis], control[2 + axis]);
            left[4 + axis] = curve_midpoint(left[2 + axis], middle);
            right[6 + axis] = control[6 + axis];
            right[4 + axis] = curve_midpoint(control[4 + axis], control[6 + axis]);
            right[2 + axis] = curve_midpoint(right[4 + axis], middle);
            center = curve_midpoint(left[4 + axis], right[2 + axis]);
            left[6 + axis] = center;
            right[axis] = center;
        }
        query_x = pos[0];
        query_z = pos[2];
        left_gap = curve_endpoint_gap(left, 0, query_x) + curve_endpoint_gap(left, 1, query_z);
        right_gap = curve_endpoint_gap(right, 0, query_x) + curve_endpoint_gap(right, 1, query_z);
        if (left_gap < right_gap)
        {
            memcpy(control, left, sizeof(control));
            upper = middle_parameter;
        }
        else
        {
            for (i = 0; i < 8; ++i)
            {
                control[i] = right[i];
            }
            lower = middle_parameter;
        }
    }
    for (i = 0; i < 8; ++i)
    {
        subcurve[i] = control[i];
    }
    return (lower + upper) / 2;
}

ROAD_CURVE *road_curve_nearest(const sint32 *pos, sint32 type)
{
    sint32 outer_count;
    sint32 outer_idx = 0;
    ROAD_JUNCTION **table;
    sint32 best_gap = 0x7FFFFFFF;
    ROAD_CURVE *best_curve = NULL;
    FUNCTION_MARKER(0x80042CDC, "SLUS_005.10");
    if ((sint32)road_graph.junction_count <= 0)
        return 0;
    table = road_graph.junctions;
    for (;;)
    {
        ROAD_JUNCTION *point = *table;
        sint32 count = (sint16)point->curve_count;
        ROAD_CURVE **entry = point->curves;
        uint32 idx;
        for (idx = 0; (sint32)idx < count; ++idx, ++entry)
        {
            ROAD_CURVE *curve = *entry;
            if (curve->endpoint[0] == point && (type == -1 || curve->kind == (uint32)type))
            {
                ROAD_JUNCTION *end = curve->endpoint[1];
                uint32 low_x = end->pos.x < point->pos.x;
                uint32 low_z = end->pos.z < point->pos.z;
                uint32 delta;
                uint32 positive_x;
                uint32 negative_x;
                uint32 positive_z;
                sint32 gap;
                delta = pos[0] - curve->endpoint[1 - low_x]->pos.x;
                positive_x = (sint32)delta > 0 ? delta : 0;
                delta = pos[0] - curve->endpoint[low_x]->pos.x;
                negative_x = (sint32)delta < 0 ? delta : 0;
                delta = pos[2] - curve->endpoint[1 - low_z]->pos.z;
                positive_z = (sint32)delta > 0 ? delta : 0;
                delta = pos[2] - curve->endpoint[low_z]->pos.z;
                gap = positive_x - negative_x + (positive_z - ((sint32)delta < 0 ? delta : 0));
                if (gap < best_gap)
                {
                    best_gap = gap;
                    best_curve = curve;
                }
            }
        }
        outer_count = road_graph.junction_count;
        outer_idx = (uint32)outer_idx + 1;
        ++table;
        if (outer_idx >= outer_count)
            return best_curve;
    }
}

ROAD_SURFACE road_surface;

void scene_allocate_storage(uint32 material_count, uint32 junction_count)
{
    FUNCTION_MARKER(0x80041D40, "SLUS_005.10");
    road_surface.head = road_surface.tail = NULL;
    road_surface.material_count = material_count;
    road_surface.materials = calloc(material_count, sizeof(*road_surface.materials));
    XASSERT((material_count == 0) || (road_surface.materials != NULL));
    road_graph_allocate(junction_count);
}

ROAD_MATERIAL *road_surface_material(uint32 idx)
{
    XASSERT(idx < road_surface.material_count);
    return &road_surface.materials[idx];
}

ROAD_STRIP *road_strip_create(uint32 count)
{
    ROAD_STRIP *strip;
    size_t pairs;
    FUNCTION_MARKER(0x0000243C, "LOAD.DLL");
    pairs = (size_t)count + 1u;
    XASSERT((pairs > count) && (pairs <= ((size_t)-1 - sizeof(*strip)) / (2u * sizeof(strip->v[0]))));
    strip = malloc(sizeof(*strip) + pairs * 2 * sizeof(strip->v[0]));
    XASSERT(strip != NULL);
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
            if ((material->flags & 2) != 0)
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
    sint32 x = object->pos.x + ((uint32)v0->pos.x << 8);
    sint32 z = object->pos.z + ((uint32)v0->pos.z << 8);
    uint32 height = terrain_height_at(x, z);
    uint32 cell_x;
    uint32 cell_z;
    TERRAIN_ZONE *cell;
    v0->pos.y = (sint32)(height - object->pos.y) >> 8;
    cell_x = x / 65536;
    cell_z = z / 65536;
    cell = terrain_zone_at(cell_x, cell_z);
    v0->shade = ((uint32)cell->height_light[cell_x & 63][cell_z & 63] >> 11) << 2;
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
        road_sample_vertex(strip, &strip->v[idx * 2]);
        road_sample_vertex(strip, &strip->v[idx * 2 + 1]);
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
        next = strip->next;
        delta_z -= z;
        if ((sint32)delta_z < 0)
            delta_z = 0 - delta_z;
        delta_x -= x;
        if ((sint32)delta_x < 0)
            delta_x = 0 - delta_x;
        if ((sint32)delta_z < (sint32)delta_x)
            delta_z = delta_x;
        if ((sint32)delta_z < (sint32)(strip->radius + radius))
            road_strip_resample(strip);
        strip = next;
    }
}

static void road_project_vertex(const ROAD_VERTEX *v0)
{
    xport_gte_write_data(0, ((uint16)v0->pos.x) | (uint32)(uint16)v0->pos.y << 16);
    xport_gte_write_data(1, ((uint16)v0->pos.z) | (uint32)v0->shade << 16);
    xport_gte_execute(0x180001);
}

static void scene_store_midpoint(uint32 slot, sint32 x, sint32 y, sint32 z)
{
    x /= 2;
    y /= 2;
    z /= 2;
    xport_gte_write_data(slot * 2, (uint16)x | (uint32)(uint16)y << 16);
    xport_gte_write_data(slot * 2 + 1, z);
}

static void scene_midpoint_fan(const ROAD_VERTEX *a, const ROAD_VERTEX *b, const ROAD_VERTEX *c)
{
    sint32 ax = a->pos.x, bx = b->pos.x;
    sint32 ay = a->pos.y, by = b->pos.y;
    sint32 az = a->pos.z, bz = b->pos.z;
    scene_store_midpoint(1, ax + bx, ay + by, az + bz);
    scene_store_midpoint(2, ax + c->pos.x, ay + c->pos.y, az + c->pos.z);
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
    uint32 color = (val << 8) + val;
    uint32 i;
    color = (color << 8) + val | 0x3C000000;
    for (i = 0; i < count; ++i)
    {
        pool[corners[i][0]].p[corners[i][1]].rgbc.rgbc = color;
    }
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
    const uint8 ab[2][2] =
        {
            {1, 0},
            {0, 1},
    },
                ac[2][2] = {
                    {2, 0},
                    {0, 2},
                };
    const uint8 cd[2][2] =
        {
            {3, 2},
            {2, 3},
    },
                bd[2][2] = {
                    {3, 1},
                    {1, 3},
                };
    const uint8 bc[4][2] = {
        {3, 0},
        {2, 1},
        {1, 2},
        {0, 3},
    };
    if ((sint32)xport_gte_read_data(17) <= 0 && (sint32)xport_gte_read_data(18) <= 0 && (sint32)xport_gte_read_data(19) <= 0)
        return;
    cursor = model->subdiv_cursor;
    if (!quad)
        subdiv_base.ft = model->subdiv_prims.ft;
    XASSERT(cursor < model->subdiv_count);
    if (quad)
        poly_gt = subdiv_base.gt + (size_t)cursor * 4u;
    else
        poly_ft = subdiv_base.ft + (size_t)cursor * 4u;
    for (i = 0; i < 3; ++i)
    {
        if (quad)
            poly_gt[i].p[i].xy.xy = xport_gte_read_data(12 + i);
        else
            poly_ft[i].p[i].xy.xy = xport_gte_read_data(12 + i);
    }
    minimum = maximum = (sint16)xport_gte_read_data(12);
    for (i = 1; i < 3; ++i)
    {
        x = (sint16)xport_gte_read_data(12 + i);
        if (x < minimum)
            minimum = x;
        if (x > maximum)
            maximum = x;
    }
    depth = xport_gte_read_data(17);
    delta_b = xport_gte_read_data(18) - depth;
    delta_c = xport_gte_read_data(19) - depth;
    depth = (depth << 2) + delta_b + delta_c;
    xport_gte_write_data(0, ((uint16)d->pos.x) | (uint32)(uint16)d->pos.y << 16);
    xport_gte_write_data(1, ((uint16)d->pos.z) | (uint32)d->shade << 16);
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
            ordering = video_ordering_try_slot(ordering_base, (sint32)depths[i] >> 5);
            if (ordering == NULL)
                continue;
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
    xport_gte_write_data(0, ((uint16)b->pos.x) | (uint32)(uint16)b->pos.y << 16);
    xport_gte_write_data(1, ((uint16)b->pos.z) | (uint32)b->shade << 16);
    xport_gte_write_data(2, ((uint16)c->pos.x) | (uint32)(uint16)c->pos.y << 16);
    xport_gte_write_data(3, ((uint16)c->pos.z) | (uint32)c->shade << 16);
    xport_gte_write_data(4, ((uint16)d->pos.x) | (uint32)(uint16)d->pos.y << 16);
    xport_gte_write_data(5, ((uint16)d->pos.z) | (uint32)d->shade << 16);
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
    capacity = model->prim_count;
    if ((sint32)(model->prim_cursor + object->seg_count) >= (sint32)capacity)
        model->prim_cursor = 0;
    quad = (model->flags & 2) != 0;
    color_count = quad ? 4 : 1;
    cursor = model->prim_cursor;
    prim_base = model->prims;
    count = object->seg_count;
    if (quad)
        subdiv_base = model->subdiv_prims;
    XASSERT(object->seg_count <= capacity);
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
            model->prim_cursor += 1;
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
    uint32 i;
    sint32 count, y, z;
    ROAD_JUNCTION *junction;
    FUNCTION_MARKER(0x80041FD4, "SLUS_005.10");
    object = road_surface.head;
    while (object != NULL)
    {
        next = object->next;
        pos = object->pos.v;
        if (visibility_test(pos, object->radius) != 0)
        {
            matrix_transform_long(&camera_view.view, pos, output.v);
            if (output.z <= 0x1FFFFF)
            {
                SetRotMatrix(&camera_view.view);
                y = output.y;
                z = output.z;
                xport_gte_write_control(5, output.x >> 8);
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
