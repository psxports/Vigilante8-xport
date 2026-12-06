#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell_resources.h"
#include "movie.h"
#include "psx_gpu.h"
#include "xport_trace.h"
#include "ski_resort.h"
#include "object_lifecycle.h"
#include "game.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "asset_stream.h"
#include "bitmap.h"
#include "level_objects.h"

static const VECTOR3_SHORT level_load_light_dir = {.v = {0, 4096, 0}};

LEVEL_OBJECTS level_objects;
const OBJECT_TYPE level_light_type = {sizeof(LEVEL_LIGHT), NULL};

typedef struct LEVEL_RECORD
{
    const uint8 *data;
    uint32 bytes;
} LEVEL_RECORD;

/* object chunks use big-endian fields and may contain unaligned words */
static uint32 level_load_fallback_tex(const uint8 *src, uint32 bytes);

typedef void (*LEVEL_MODEL_COLOR_CALLBACK)(RGBC *color, const MODEL_SOURCE_PRIM *prim, const SVECTOR *v0, const SVECTOR *n);

static const uint8 *level_rec_take(LEVEL_RECORD *rec, uint32 bytes)
{
    const uint8 *data = rec->data;
    if (data == NULL || bytes > rec->bytes)
        game_fatal("Invalid level object record span");
    rec->data += bytes;
    rec->bytes -= bytes;
    return data;
}

static uint16 level_rec_u16(LEVEL_RECORD *rec)
{
    uint16 val;
    memcpy(&val, level_rec_take(rec, sizeof(val)), sizeof(val));
    return (val >> 8) | (val << 8);
}

static uint32 level_rec_u32(LEVEL_RECORD *rec)
{
    uint32 val;
    memcpy(&val, level_rec_take(rec, sizeof(val)), sizeof(val));
    return (val >> 24) | ((val >> 8) & 0xFF00u) | ((val << 8) & 0xFF0000u) | (val << 24);
}

static const uint8 load_arena_names[][19] = {
    "Secret Base", "Sand Factory", "Oil Fields", "Aircraft Graveyard", "Ghost Town", "Hoover Dam", "Valley Farms", "Casino City", "Canyonlands", "Ski Resort",
};

uint32 vehicle_set_health(VEHICLE *object, uint32 val)
{
    uint32 idx;
    OBJECT *part;
    FUNCTION_MARKER(0x8002E604u, "SLUS_005.10");
    object->rigid.object.attributes = val;
    object->rigid.object.health = val;
    for (idx = 0u; idx < 3u; ++idx)
    {
        part = object->nodes[VEHICLE_NODE_BODY_0 + idx];
        if (part != NULL)
            part->health = val;
    }
    return 0u;
}

OBJECT *object_src_find_nearest(const sint32 *pos)
{
    OBJECT_NODE *cur = object_srcs.head.next, *next = cur->next;
    OBJECT *object;
    VECTOR3 src_pos, dst_pos;
    uint32 best = 0xFFFFFFFFu, distance;
    OBJECT *result = NULL;
    FUNCTION_MARKER(0x80021DB0u, "SLUS_005.10");
    while (next != 0u)
    {
        object = cur->object;
        if (((uint16)object->id - 1u) < 31u)
        {
            memcpy(src_pos.v, pos, sizeof(src_pos.v));
            dst_pos = object->pos;
            distance = vector_distance(&src_pos, &dst_pos);
            if (distance < best)
            {
                best = distance;
                result = object;
            }
        }
        cur = next;
        next = cur->next;
    }
    return result;
}

VEHICLE *vehicle_spawn_campaign(const CAMPAIGN_SPAWN *spawn)
{
    OBJECT *src;
    VEHICLE *object;
    uint32 tag, flags, selector;
    sint32 identifier, kind;
    FUNCTION_MARKER(0x80021F30, "SLUS_005.10");
    identifier = spawn->id;
    if (identifier != 0)
        src = object_list_get_id_first(&object_srcs, identifier);
    else
        src = object_src_find_nearest(level_objects.player[PLAYER_SLOT_0]->rigid.object.transform.t);
    if (src == 0)
        return 0;
    src->health = spawn->health;
    kind = spawn->kind;
    if (kind < 0)
    {
        selector = ~(uint32)kind;
        XASSERT(selector < sizeof(match_state.cars));
        if (selector >= sizeof(match_state.cars))
            game_fatal("Invalid campaign vehicle selector");
        kind = (sint8)match_state.cars[selector];
    }
    object = vehicle_spawn_src(src, kind);
    tag = spawn->flags;
    flags = object->rigid.object.flags;
    object->rigid.object.flags = flags | (tag << 24);
    return object;
}

VEHICLE *vehicle_spawn_by_id(sint32 identifier)
{
    OBJECT *src;
    uint32 idx;
    sint32 kind;
    FUNCTION_MARKER(0x80021FD8, "SLUS_005.10");
    src = object_list_get_id_first(&object_srcs, identifier);
    if (src == 0)
        return 0;
    idx = identifier < 0 ? ~(uint32)identifier : identifier + 1u;
    kind = (sint8)match_state.cars[idx];
    return vehicle_spawn_src(src, kind);
}

static ROAD_STRIP *level_create_curve_surface(const ROAD_CURVE *rec);
static void level_prepare_road_material(ROAD_MATERIAL *terrain);

static uint32 build_road_surfaces(void)
{
    FUNCTION_MARKER(0x000051C8u, "LOAD.DLL");
    uint32 grp = 0u, count, idx, terrain_idx, result;
    ROAD_MATERIAL *terrain;
    sint32 rec_count;
    ROAD_JUNCTION *object;
    ROAD_CURVE *rec;
    count = road_graph.junction_count;
    while ((sint32)grp < (sint32)count)
    {
        object = road_graph.junctions[grp];
        rec_count = (sint16)object->curve_count;
        idx = 0u;
        while ((sint32)idx < rec_count)
        {
            rec = object->curves[idx];
            if (rec->endpoint[0] == object)
            {
                terrain_idx = rec->terrain_idx;
                terrain = road_surface_material(terrain_idx);
                if (terrain->tex.ready != 0u)
                    (void)level_create_curve_surface(rec);
            }
            rec_count = (sint16)object->curve_count;
            ++idx;
        }
        count = road_graph.junction_count;
        ++grp;
    }
    idx = 0u;
    count = road_surface.material_count;
    result = count;
    while ((sint32)idx < (sint32)count)
    {
        terrain = road_surface_material(idx);
        if (terrain->tex.ready != 0u)
            (void)level_prepare_road_material(terrain);
        count = road_surface.material_count;
        ++idx;
        result = ((sint32)idx < (sint32)count);
    }
    return result;
}

static void load_release_object(OBJECT *object)
{
    MODEL *model = object->lod_model;
    if (model != NULL)
        (void)model_destroy(model);
    if ((object->flags & 8u) != 0u)
        (void)ground_model_destroy(object->attachment.ground);
    object_free_active_tree(object);
}

static uint32 load_sign_bits(uint32 val)
{
    uint32 count = 0u, bits = (val & 0x80000000u) != 0u ? ~val : val;
    while (count < 32u && (bits & 0x80000000u) == 0u)
    {
        bits <<= 1u;
        ++count;
    }
    return count;
}

static sint32 load_divide(sint32 numerator, sint32 denominator)
{
    if (denominator == 0)
        return numerator < 0 ? 1 : -1;
    if ((uint32)numerator == 0x80000000u && denominator == -1)
        return numerator;
    return numerator / denominator;
}

static uint32 load_road_lerp(uint32 left, uint32 right, uint32 fraction)
{
    sint64 val = (sint64)(sint32)left * (65536u - fraction) + (sint64)(sint32)right * fraction;
    return (uint32)__divdi3PSX(val, 65536u);
}

static void trim_road_endpoint(uint32 *points, uint32 endpoint, sint32 displacement)
{
    FUNCTION_MARKER(0x000039BCu, "LOAD.DLL");
    uint32 left[12], right[12], middle[3], lower = 0u, upper = 65536u;
    uint32 fraction = 32768u, origin;
    uint64 distance, threshold = ((sint64)displacement * displacement);
    sint32 dx, dz;
    do
    {
        middle[0] = load_road_lerp(points[3], points[6], fraction);
        middle[2] = load_road_lerp(points[5], points[8], fraction);
        memcpy(left, points, 3u * sizeof(uint32));
        memcpy(right + 9u, points + 9u, 3u * sizeof(uint32));
        left[3] = load_road_lerp(points[0], points[3], fraction);
        left[4] = 0u;
        left[5] = load_road_lerp(points[2], points[5], fraction);
        left[6] = load_road_lerp(left[3], middle[0], fraction);
        left[7] = 0u;
        left[8] = load_road_lerp(left[5], middle[2], fraction);
        right[6] = load_road_lerp(points[6], points[9], fraction);
        right[7] = 0u;
        right[8] = load_road_lerp(points[8], points[11], fraction);
        right[3] = load_road_lerp(middle[0], right[6], fraction);
        right[4] = 0u;
        right[5] = load_road_lerp(middle[2], right[8], fraction);
        right[0] = load_road_lerp(left[6], right[3], fraction);
        right[1] = load_road_lerp(points[1], points[10], fraction);
        right[2] = load_road_lerp(left[8], right[5], fraction);
        memcpy(left + 9u, right, 3u * sizeof(uint32));
        origin = endpoint == 0u ? 0u : 9u;
        dx = (left[9] - points[origin]);
        dz = (left[11] - points[origin + 2u]);
        distance = ((sint64)dx * dx) + (uint64)((sint64)dz * dz);
        if (endpoint != 0u ? (sint64)distance <= (sint64)threshold : (sint64)distance > (sint64)threshold)
            upper = fraction;
        else
            lower = fraction;
        fraction = (lower + upper) / 2u;
    } while ((sint32)(upper - lower) >= 2);
    memcpy(points, endpoint != 0u ? left : right, 12u * sizeof(uint32));
}

static void level_prepare_road_material(ROAD_MATERIAL *terrain)
{
    union
    {
        POLY_GT4 gt;
        POLY_FT4 ft;
    } template_packet = {0};

    union
    {
        POLY_GT4 gt[4];
        POLY_FT4 ft[4];
    } quadrants;

    ROAD_PACKETS subdiv_prims;
    uint32 step_units, width_units, flags, stride, count, idx, part, result;
    uint32 width, height, uv, top, right, x0, x1, xm, y0, y1, ym;
    uint32 gouraud;
    FUNCTION_MARKER(0x0000246Cu, "LOAD.DLL");
    step_units = ((sint32)terrain->step >> 8u);
    width_units = ((sint32)terrain->width >> 8u);
    result = SquareRoot0((step_units * step_units + width_units * width_units));
    flags = terrain->flags;
    terrain->fade_depth = result - 128u;
    terrain->subdiv_cursor = 0u;
    terrain->prim_cursor = 0u;
    gouraud = (flags & 2u) != 0u;
    stride = gouraud ? sizeof(POLY_GT4) : sizeof(POLY_FT4);
    if (terrain->prim_count > 0xFFFFFFFFu / stride || terrain->subdiv_count > 0xFFFFFFFFu / (stride * 4u))
        game_fatal("Road packet allocation overflow");
    if (gouraud)
        terrain->prims.gt = gpu_packet_alloc(terrain->prim_count * stride);
    else
        terrain->prims.ft = gpu_packet_alloc(terrain->prim_count * stride);
    count = terrain->subdiv_count;
    if (gouraud)
        subdiv_prims.gt = gpu_packet_alloc(count * stride * 4u);
    else
        subdiv_prims.ft = gpu_packet_alloc(count * stride * 4u);
    if (gouraud ? ((terrain->prim_count != 0u && terrain->prims.gt == NULL) || (count != 0u && subdiv_prims.gt == NULL)) : ((terrain->prim_count != 0u && terrain->prims.ft == NULL) || (count != 0u && subdiv_prims.ft == NULL)))
        game_fatal("Cannot allocate road packets");
    terrain->subdiv_prims = subdiv_prims;
    if (gouraud)
    {
        setPolyGT4(&template_packet.gt);
        if ((terrain->flags & 256u) != 0u)
            setSemiTrans(&template_packet.gt, 1);
        template_packet.gt.p[0].attr = terrain->tex.clut;
        template_packet.gt.p[1].attr = terrain->tex.page;
    }
    else
    {
        setPolyFT4(&template_packet.ft);
        if ((terrain->flags & 256u) != 0u)
            setSemiTrans(&template_packet.ft, 1);
        template_packet.ft.p[0].attr = terrain->tex.clut;
        template_packet.ft.p[1].attr = terrain->tex.page;
    }
    height = terrain->tex.height;
    uv = terrain->tex.uv.uv;
    width = terrain->tex.width;
    top = uv + ((height - 1u) << 8u);
    right = uv + width - 1u;
    if (gouraud)
    {
        template_packet.gt.p[0].uv.uv = top;
        template_packet.gt.p[1].uv.uv = right + ((height - 1u) << 8u);
        template_packet.gt.p[2].uv.uv = uv;
        template_packet.gt.p[3].uv.uv = right;
    }
    else
    {
        template_packet.ft.p[0].uv.uv = top;
        template_packet.ft.p[1].uv.uv = right + ((height - 1u) << 8u);
        template_packet.ft.p[2].uv.uv = uv;
        template_packet.ft.p[3].uv.uv = right;
    }
    count = terrain->prim_count;
    idx = 0u;
    while ((sint32)idx < (sint32)count)
    {
        if (gouraud)
            terrain->prims.gt[idx] = template_packet.gt;
        else
            terrain->prims.ft[idx] = template_packet.ft;
        count = terrain->prim_count;
        ++idx;
    }
    if (gouraud)
    {
        x0 = template_packet.gt.p[0].uv.u;
        x1 = template_packet.gt.p[1].uv.u;
        y0 = template_packet.gt.p[0].uv.v;
        y1 = template_packet.gt.p[2].uv.v;
    }
    else
    {
        x0 = template_packet.ft.p[0].uv.u;
        x1 = template_packet.ft.p[1].uv.u;
        y0 = template_packet.ft.p[0].uv.v;
        y1 = template_packet.ft.p[2].uv.v;
    }
    xm = (x0 + x1) / 2u;
    ym = (y0 + y1) / 2u;
    for (part = 0u; part < 4u; ++part)
    {
        if (gouraud)
        {
            POLY_GT4 *poly = &quadrants.gt[part];
            *poly = template_packet.gt;
            poly->p[2].uv.u = (part & 1u) != 0u ? xm : x0;
            poly->p[0].uv.u = poly->p[2].uv.u;
            poly->p[3].uv.u = (part & 1u) != 0u ? x1 : xm;
            poly->p[1].uv.u = poly->p[3].uv.u;
            poly->p[1].uv.v = (part & 2u) != 0u ? ym : y0;
            poly->p[0].uv.v = poly->p[1].uv.v;
            poly->p[3].uv.v = (part & 2u) != 0u ? y1 : ym;
            poly->p[2].uv.v = poly->p[3].uv.v;
        }
        else
        {
            POLY_FT4 *poly = &quadrants.ft[part];
            *poly = template_packet.ft;
            poly->p[2].uv.u = (part & 1u) != 0u ? xm : x0;
            poly->p[0].uv.u = poly->p[2].uv.u;
            poly->p[3].uv.u = (part & 1u) != 0u ? x1 : xm;
            poly->p[1].uv.u = poly->p[3].uv.u;
            poly->p[1].uv.v = (part & 2u) != 0u ? ym : y0;
            poly->p[0].uv.v = poly->p[1].uv.v;
            poly->p[3].uv.v = (part & 2u) != 0u ? y1 : ym;
            poly->p[2].uv.v = poly->p[3].uv.v;
        }
    }
    count = terrain->subdiv_count;
    result = count;
    idx = 0u;
    while ((sint32)idx < (sint32)count)
    {
        if (gouraud)
        {
            POLY_GT4 *poly = subdiv_prims.gt + idx * 4u;
            memcpy(poly, quadrants.gt, sizeof(quadrants.gt));
            for (part = 0u; part < 3u; ++part)
                poly[part].tag = (poly[part].tag & 0xFF000000u) | gpu_packet_link((uintptr)&poly[part + 1u]);
        }
        else
        {
            POLY_FT4 *poly = terrain->subdiv_prims.ft + idx * 4u;
            memcpy(poly, quadrants.ft, sizeof(quadrants.ft));
            for (part = 0u; part < 3u; ++part)
                poly[part].tag = (poly[part].tag & 0xFF000000u) | gpu_packet_link((uintptr)&poly[part + 1u]);
        }
        count = terrain->subdiv_count;
        ++idx;
        result = ((sint32)idx < (sint32)count);
    }
    (void)result;
}

static uint32 road_points_span(const uint32 *points)
{
    FUNCTION_MARKER(0x00002B30u, "LOAD.DLL");
    sint32 min_x = points[0], max_x = min_x;
    sint32 min_z = points[2], max_z = min_z;
    uint32 idx, x, z;
    for (idx = 1u; idx < 3u; ++idx)
    {
        if ((sint32)points[idx * 3u] < min_x)
            min_x = points[idx * 3u];
        if ((sint32)points[idx * 3u] > max_x)
            max_x = points[idx * 3u];
        if ((sint32)points[idx * 3u + 2u] < min_z)
            min_z = points[idx * 3u + 2u];
        if ((sint32)points[idx * 3u + 2u] > max_z)
            max_z = points[idx * 3u + 2u];
    }
    x = max_x - (uint32)min_x;
    z = max_z - (uint32)min_z;
    return (sint32)z < (sint32)x ? x : z;
}

static uint32 load_road_half(uint32 left, uint32 right)
{
    uint32 sum = left + right;
    sum += sum >> 31u;
    return ((sint32)sum >> 1u);
}

static uint32 load_road_truncate(uint32 val, uint32 shift)
{
    if ((sint32)val < 0)
        val += (1u << shift) - 1u;
    return ((sint32)val >> shift);
}

static void road_derivative(const uint32 coefficient[2][3], uint32 parameter, uint32 sq, uint32 *derivative)
{
    uint32 axis;
    for (axis = 0; axis < 2; ++axis)
    {
        uint32 val = load_road_truncate(3 * coefficient[axis][0] * sq + 2 * coefficient[axis][1] * parameter, 12);
        derivative[axis] = load_road_truncate(val + coefficient[axis][2], 8);
    }
}

static uint32 road_vertex_color(uint32 x, uint32 z)
{
    uint32 ix = load_road_truncate(x, 16);
    uint32 iz = load_road_truncate(z, 16);
    TERRAIN_ZONE *tile = terrain_zone_at(ix, iz);
    return (tile->height_light[ix & 63][iz & 63] >> 11) << 2;
}

static uint32 road_n_color(const sint16 *n)
{
    VECTOR3_SHORT light;
    sint32 lighting;
    uint32 color;
    light.v[0] = level_sun_dir.vx;
    light.v[1] = level_sun_dir.vy;
    light.v[2] = level_sun_dir.vz;
    lighting = vector_dot_short(n, light.v);
    if (lighting < 0)
        lighting = 0;
    color = (lighting >> 17) + 32;
    return color < 128 ? color : 128;
}

static ROAD_STRIP *level_create_road_strip(const uint32 *points, ROAD_MATERIAL *terrain, uint32 flags)
{
    uint32 coefficient[2][3], axis, offset, parameter = 0, count = 0;
    uint32 sq, derivative[2], len, cube, base[2], center[2], edge[2][2];
    ROAD_STRIP *mesh;
    uint32 sample, side, width, radius_sq, radius = 0, height = 0;
    ROAD_VERTEX vertex;
    VECTOR3_SHORT n;
    SVECTOR dir;
    FUNCTION_MARKER(0x00002BD4, "LOAD.DLL");
    for (axis = 0; axis < 2; ++axis)
    {
        offset = axis * 2;
        coefficient[axis][0] = load_road_truncate(3 * points[offset + 3] - points[offset] - 3 * points[offset + 6] + points[offset + 9], 4);
        coefficient[axis][1] = load_road_truncate(3 * points[offset] - 6 * points[offset + 3] + 3 * points[offset + 6], 4);
        coefficient[axis][2] = load_road_truncate(3 * points[offset + 3] - 3 * points[offset], 4);
    }
    base[0] = points[0];
    base[1] = points[2];
    if ((flags & 1) != 0)
    {
        terrain_smooth_n(points[0], points[1], n.v);
        dir.vx = n.v[0];
        dir.vy = n.v[1];
        dir.vz = n.v[2];
        dir.pad = 0;
        VectorNormalSS(&dir, &dir);
        n.v[0] = dir.vx;
        n.v[1] = dir.vy;
        n.v[2] = dir.vz;
    }
    do
    {
        sq = load_road_truncate(parameter * parameter, 12);
        road_derivative(coefficient, parameter, sq, derivative);
        len = SquareRoot0(derivative[0] * derivative[0] + derivative[1] * derivative[1]);
        parameter += load_divide(terrain->step, len);
        ++count;
    } while ((sint32)parameter < 4096);
    terrain->prim_count = terrain->prim_count + count * 2;
    mesh = road_strip_create(count);
    mesh->pos.x = load_road_half(points[0], points[9]);
    width = points[2];
    offset = points[11];
    center[0] = mesh->pos.x;
    center[1] = load_road_half(width, offset);
    mesh->pos.z = center[1];
    mesh->pos.y = terrain_height_at(center[0], center[1]);
    mesh->material = terrain;
    parameter = 0;
    /* load-road-radius-seed: the original frame+70 value was uninitialized */
    for (sample = 0; (sint32)sample <= (sint32)count; ++sample)
    {
        sq = load_road_truncate(parameter * parameter, 12);
        cube = load_road_truncate(sq * parameter, 12);
        for (axis = 0; axis < 2; ++axis)
            center[axis] = load_road_truncate(coefficient[axis][0] * cube + coefficient[axis][1] * sq + coefficient[axis][2] * parameter, 8) + base[axis];
        road_derivative(coefficient, parameter, sq, derivative);
        len = SquareRoot0(derivative[0] * derivative[0] + derivative[1] * derivative[1]);
        width = terrain->width;
        offset = load_road_half(derivative[1] * width, 0);
        offset = load_divide(offset, len);
        edge[0][0] = center[0] - offset;
        edge[1][0] = center[0] + offset;
        offset = load_road_half(derivative[0] * width, 0);
        offset = load_divide(offset, len);
        edge[0][1] = center[1] + offset;
        edge[1][1] = center[1] - offset;
        if ((flags & 1) != 0)
        {
            uint64 interpolation = ((sint64)(sint32)(4096 - parameter) * (sint32)points[1]);
            interpolation += (uint64)((sint64)(sint32)parameter * (sint32)points[10]);
            if ((sint64)interpolation < 0)
                interpolation += 4095;
            height = interpolation >> 12;
        }
        for (side = 0; side < 2; ++side)
        {
            vertex.pos.x = (sint32)(edge[side][0] - mesh->pos.x) >> 8;
            if ((flags & 1) != 0)
            {
                vertex.pos.y = (sint32)(height - mesh->pos.y) >> 8;
                vertex.pos.z = (sint32)(edge[side][1] - mesh->pos.z) >> 8;
                vertex.shade = road_n_color(n.v);
            }
            else
            {
                uint32 ground = terrain_height_at(edge[side][0], edge[side][1]);
                vertex.pos.y = (sint32)(ground - mesh->pos.y) >> 8;
                vertex.pos.z = (sint32)(edge[side][1] - mesh->pos.z) >> 8;
                vertex.shade = road_vertex_color(edge[side][0], edge[side][1]);
            }
            mesh->v[sample * 2u + side] = vertex;
        }
        radius_sq = vector_len_sq_short_gte(mesh->v[sample * 2u].pos.v);
        if ((sint32)radius_sq < (sint32)radius)
            radius_sq = radius;
        radius = vector_len_sq_short_gte(mesh->v[sample * 2u + 1u].pos.v);
        if ((sint32)radius < (sint32)radius_sq)
            radius = radius_sq;
        if (sample == count - 1)
            parameter = 4096;
        else
            parameter += load_divide(terrain->step, len);
    }
    mesh->radius = SquareRoot0(radius) << 8;
    return mesh;
}

static ROAD_STRIP *level_create_road_segs(const uint32 *points, ROAD_MATERIAL *terrain, uint32 flags)
{
    uint32 left[12], right[12], middle[3], axis;
    FUNCTION_MARKER(0x000036BCu, "LOAD.DLL");
    if ((sint32)road_points_span(points) <= 0xFFFFF)
    {
        ROAD_STRIP *mesh = level_create_road_strip(points, terrain, flags);
        ROAD_STRIP *tail = road_surface.tail;
        road_surface.tail = mesh;
        if (tail != NULL)
            tail->next = mesh;
        else
            road_surface.head = mesh;
        mesh->prev = tail;
        mesh->next = NULL;
        return mesh;
    }
    memcpy(left, points, 3u * sizeof(uint32));
    memcpy(right + 9u, points + 9u, 3u * sizeof(uint32));
    for (axis = 0u; axis < 3u; ++axis)
    {
        middle[axis] = axis == 1u ? 0u : load_road_half(points[3u + axis], points[6u + axis]);
        left[3u + axis] = axis == 1u ? 0u : load_road_half(points[axis], points[3u + axis]);
        left[6u + axis] = axis == 1u ? 0u : load_road_half(left[3u + axis], middle[axis]);
        right[6u + axis] = axis == 1u ? 0u : load_road_half(points[6u + axis], points[9u + axis]);
        right[3u + axis] = axis == 1u ? 0u : load_road_half(right[6u + axis], middle[axis]);
        left[9u + axis] = axis == 1u ? load_road_half(points[1u], points[10u]) : load_road_half(left[6u + axis], right[3u + axis]);
        right[axis] = left[9u + axis];
    }
    (void)level_create_road_segs(left, terrain, flags);
    return level_create_road_segs(right, terrain, flags);
}

static ROAD_STRIP *level_create_curve_surface(const ROAD_CURVE *rec)
{
    uint32 points[12], endpoint, link, angle, idx;
    const ROAD_JUNCTION *junction;
    const ROAD_CURVE *adjacent;
    const RESOURCE *resource;
    const OBJECT_TEMPLATE *entry;
    VECTOR3 dir, candidate, best;
    uint32 product;
    sint32 maximum;
    uint32 src_x;
    uint32 src_z;
    uint32 delta, cutoff, terrain_idx, flags;
    ROAD_MATERIAL *terrain;
    uint32 s;
    uint32 c;
    sint32 score;
    sint32 displacement;
    sint32 count;
    sint32 model_idx;
    uint64 dot;
    FUNCTION_MARKER(0x00004550u, "LOAD.DLL");
    junction = rec->endpoint[0];
    points[0] = junction->pos.x;
    junction = rec->endpoint[0];
    points[1] = junction->pos.y;
    junction = rec->endpoint[0];
    points[2] = junction->pos.z;
    junction = rec->endpoint[0];
    delta = rec->tangent[0][0];
    points[3] = junction->pos.x + delta;
    points[4] = 0u;
    junction = rec->endpoint[0];
    delta = rec->tangent[0][1];
    points[5] = junction->pos.z + delta;
    junction = rec->endpoint[1];
    delta = rec->tangent[1][0];
    points[6] = junction->pos.x + delta;
    points[7] = 0u;
    junction = rec->endpoint[1];
    delta = rec->tangent[1][1];
    points[8] = junction->pos.z + delta;
    junction = rec->endpoint[1];
    points[9] = junction->pos.x;
    junction = rec->endpoint[1];
    points[10] = junction->pos.y;
    junction = rec->endpoint[1];
    points[11] = junction->pos.z;
    for (endpoint = 0u; endpoint < 2u; ++endpoint)
    {
        junction = rec->endpoint[endpoint];
        if (junction->model != 0u)
        {
            resource = junction->resource;
            best.u[0] = rec->tangent[endpoint][0];
            best.u[1] = 0u;
            best.u[2] = rec->tangent[endpoint][1];
            dir = best;
            model_idx = (sint16)junction->model_idx;
            angle = junction->angle;
            if (model_idx < 0 || (uint32)model_idx >= resource->template_count)
                game_fatal("Invalid junction template index");
            link = resource->templates[model_idx].child;
            angle = angle & 4095u;
            c = (sint16)rcos(angle);
            s = (sint16)rsin(angle);
            maximum = 0u;
            while (link != 65535u)
            {
                if (link >= resource->template_count)
                    game_fatal("Invalid junction connector");
                entry = &resource->templates[link];
                src_x = entry->pos.v[0];
                src_z = entry->pos.v[2];
                product = c * src_x + s * src_z;
                if ((sint32)product < 0)
                    product += 4095u;
                candidate.u[0] = ((sint32)product >> 12u);
                candidate.u[1] = 0u;
                src_x = entry->pos.v[0];
                src_z = entry->pos.v[2];
                product = (-s) * src_x + c * src_z;
                if ((sint32)product < 0)
                    product += 4095u;
                candidate.u[2] = ((sint32)product >> 12u);
                dot = 0u;
                for (idx = 0u; idx < 3u; ++idx)
                    dot += (uint64)((sint64)(sint32)candidate.u[idx] * (sint32)dir.u[idx]);
                product = vector_len(&candidate);
                if ((sint32)product < 0)
                    product += 4095u;
                product = ((sint32)product >> 12u) * vector_len(&dir);
                score = (sint32)__divdi3PSX(dot, ((sint64)(sint32)product));
                if (maximum < score)
                {
                    maximum = score;
                    best = candidate;
                }
                link = entry->next;
            }
            idx = endpoint * 9u;
            points[idx] = junction->pos.x + best.u[0];
            points[idx + 2u] = junction->pos.z + best.u[2];
            points[idx + 1u] = terrain_height_at(points[idx], points[idx + 2u]);
        }
        else if ((junction->flags & 1u) == 0u && (rec->flags & (2u << endpoint)) == 0u)
        {
            displacement = 0;
            count = (sint16)junction->curve_count;
            if (count > 0)
            {
                cutoff = rec->kind;
                for (idx = 0u; (sint32)idx < count; ++idx)
                {
                    adjacent = junction->curves[idx];
                    if (adjacent->kind < cutoff)
                    {
                        terrain_idx = adjacent->terrain_idx;
                        terrain = road_surface_material(terrain_idx);
                        product = terrain->width;
                        product += product >> 31u;
                        score = (sint32)product >> 1u;
                        if (score > displacement)
                            displacement = score;
                    }
                }
            }
            if (displacement != 0)
            {
                trim_road_endpoint(points, endpoint, displacement);
            }
        }
    }
    terrain_idx = rec->terrain_idx;
    flags = rec->flags;
    return level_create_road_segs(points, road_surface_material(terrain_idx), flags);
}

static sint32 load_dot(const sint16 *v0, const sint16 *v1)
{
    uint32 val = 0u, idx;
    for (idx = 0u; idx < 3u; ++idx)
        val += (uint32)(v0[idx] * v1[idx]);
    return val;
}

static uint32 load_light_weight(const LEVEL_LIGHT *light, const sint32 *v0, const sint16 *n)
{
    VECTOR3_SHORT axis;
    VECTOR3_SHORT ray_dir;
    VECTOR3 delta;
    sint32 facing;
    sint32 c;
    uint32 factor;
    sint32 angular;
    uint32 idx, distance, len, shift, denominator, maximum, outer, inner, weight;
    for (idx = 0u; idx < 3u; ++idx)
        axis.v[idx] = light->object.transform.m[idx][1];
    facing = load_dot(n, axis.v);
    if (facing >= 0)
        return 0u;
    outer = (uint16)rcos(light->outer_angle & 4095u);
    inner = (uint16)rcos(light->inner_angle & 4095u);
    for (idx = 0u; idx < 3u; ++idx)
        delta.v[idx] = ((uint32)v0[idx] - light->object.pos.v[idx]);
    distance = vector_len(&delta);
    len = vector_len(&delta);
    if (len == 0u)
        memset(ray_dir.v, 0, sizeof(ray_dir.v));
    else
    {
        shift = load_sign_bits(len) - 1u;
        if ((sint32)shift > 12)
            shift = 12u;
        denominator = ((sint32)len >> ((12u - shift) & 31u));
        for (idx = 0u; idx < 3u; ++idx)
            ray_dir.v[idx] = (sint16)load_divide(((uint32)delta.v[idx] << (shift & 31u)), denominator);
    }
    c = load_dot(ray_dir.v, axis.v) / 4096;
    maximum = light->max_distance;
    if (distance >= maximum || (sint32)outer >= c)
        return 0u;
    factor = (sint32)(-(uint32)facing) / 4096;
    denominator = (maximum - light->min_distance) >> 12u;
    weight = denominator == 0u ? 0xFFFFFFFFu : (maximum - distance) / denominator;
    if ((sint32)weight > 4096)
        weight = 4096u;
    factor = (sint32)(factor * weight) / 4096;
    angular = load_divide(((outer - c) << 12u), (outer - inner));
    if (angular > 4096)
        angular = 4096;
    factor = (sint32)(factor * angular) / 4096;
    factor = (sint32)(factor * light->power) / 4096;
    return factor & 65535u;
}

static void level_light_model_color(RGBC *dst, const MODEL_SOURCE_PRIM *prim, const SVECTOR *v0, const SVECTOR *n)
{
    VECTOR3 t_vertex;
    VECTOR3_SHORT t_n;
    uint32 idx, rgb, weight, totals[3], words[2];
    OBJECT_NODE *cur, *next;
    const LEVEL_LIGHT *light;
    memcpy(words, v0, sizeof(words));
    xport_gte_write_data(0u, words[0]);
    xport_gte_write_data(1u, words[1]);
    xport_gte_execute(0x00480012u);
    for (idx = 0u; idx < 3u; ++idx)
        t_vertex.v[idx] = xport_gte_read_data(25u + idx);
    memcpy(words, n, sizeof(words));
    xport_gte_write_data(0u, words[0]);
    xport_gte_write_data(1u, words[1]);
    xport_gte_execute(0x00486012u);
    for (idx = 0u; idx < 3u; ++idx)
        t_n.v[idx] = (sint16)xport_gte_read_data(9u + idx);
    xport_gte_write_data(0u, (uint16)t_n.v[0] | ((uint32)(uint16)t_n.v[1] << 16u));
    xport_gte_write_data(1u, (uint16)t_n.v[2]);
    xport_gte_write_data(6u, prim->color.rgbc);
    xport_gte_execute(0x0308041Bu);
    rgb = xport_gte_read_data(22u);
    for (idx = 0u; idx < 3u; ++idx)
        totals[idx] = (rgb >> (idx * 8u)) & 255u;
    cur = level_objects.lights.head.next;
    next = cur->next;
    while (next != NULL)
    {
        light = (const LEVEL_LIGHT *)cur->object;
        weight = load_light_weight(light, t_vertex.v, t_n.v);
        if (weight != 0u)
        {
            totals[0] += (uint32)((sint32)(weight * light->color.r) / 4096);
            totals[1] += (uint32)((sint32)(weight * light->color.g) / 4096);
            totals[2] += (uint32)((sint32)(weight * light->color.b) / 4096);
        }
        cur = next;
        next = cur->next;
    }
    for (idx = 0u; idx < 3u; ++idx)
        ((uint8 *)dst)[idx] = (sint32)totals[idx] < 255 ? totals[idx] : 255u;
}

static void level_light_model(MODEL *model, LEVEL_MODEL_COLOR_CALLBACK callback)
{
    uint8 *prim, *packet, *output;
    const SVECTOR *vertex_base, *n_base;
    MODEL_SOURCE_PRIM *rec, *old_prim;
    sint32 limit;
    uint32 color;

    enum
    {
        LIGHT_FLAT,
        LIGHT_G3,
        LIGHT_GT3,
        LIGHT_RUN,
        LIGHT_SKIP
    };

    static const uint8 modes[8] = {LIGHT_FLAT, LIGHT_FLAT, LIGHT_SKIP, LIGHT_FLAT, LIGHT_G3, LIGHT_GT3, LIGHT_RUN, LIGHT_GT3};
    uint32 idx = 0, kind, mode, vertex_offset, n, dst, count;
    uint32 prim_stride, packet_stride, prim_skip, packet_skip;
    FUNCTION_MARKER(0x0000131C, "LOAD.DLL");
    prim = (uint8 *)model->prims;
    limit = model->prim_count;
    packet = model->packets[0];
    while ((sint32)idx < limit)
    {
        rec = (MODEL_SOURCE_PRIM *)prim;
        old_prim = rec;
        kind = ((rec->color.code >> 2) & 15) - 4;
        if (kind < 8)
        {
            mode = modes[kind];
            if (mode == LIGHT_RUN)
            {
                prim_skip = rec->argument.run_count;
                packet_skip = rec->argument.run_count;
                prim += prim_skip * 4;
                packet += packet_skip * 40;
            }
            else if (mode == LIGHT_FLAT || mode == LIGHT_G3 || mode == LIGHT_GT3)
            {
                count = 1;
                if (mode == LIGHT_G3)
                {
                    color = packet[7];
                    packet[23] = color;
                    packet[15] = color;
                    count = 3;
                }
                else if (mode == LIGHT_GT3)
                {
                    color = packet[7];
                    packet[31] = color;
                    packet[19] = color;
                    count = 3;
                }
                for (dst = 0; dst < count; ++dst)
                {
                    vertex_offset = rec->vertex[dst];
                    vertex_base = model->vertices;
                    n = dst == 0 ? rec->argument.idx : ((MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[dst];
                    n_base = model->ns;
                    XASSERT((vertex_offset & 7u) == 0u && vertex_offset / 8u < model->vertex_count);
                    XASSERT((n & 7u) == 0u && n / 8u < model->n_count);
                    if ((vertex_offset & 7u) != 0u || vertex_offset / 8u >= model->vertex_count || (n & 7u) != 0u || n / 8u >= model->n_count)
                        game_fatal("Invalid model lighting geometry index");
                    callback((RGBC *)(packet + 4 + dst * (mode == LIGHT_GT3 ? 12 : 8)), rec, vertex_base + vertex_offset / 8u, n_base + n / 8u);
                }
            }
            else if (mode != LIGHT_SKIP)
            {
                GAME_DEBUG_FPRINTF(stderr, "Invalid model lighting mode %u\n", mode);
                abort();
            }
        }
        kind = old_prim->color.code & 60;
        packet_stride = model_prim_formats[kind >> 2].packet_size;
        prim_stride = model_prim_formats[kind >> 2].src_size;
        limit = model->prim_count;
        ++idx;
        packet += packet_stride;
        prim += prim_stride;
    }
    output = model->packets[1];
    if (output != NULL)
    {
        uint8 *input = model->packets[0];
        XASSERT(packet >= input && (uintptr)(packet - input) <= model->packet_capacity);
        if (packet < input || (uintptr)(packet - input) > model->packet_capacity)
            game_fatal("Invalid model lighting packet span");
        memcpy(output, input, packet - input);
    }
}

static void level_prepare_object(OBJECT *object, const MATRIX *parent, LEVEL_MODEL_COLOR_CALLBACK callback)
{
    MATRIX composed;
    MODEL *model;
    uint32 flags;
    OBJECT *child;
    FUNCTION_MARKER(0x00001574u, "LOAD.DLL");
    do
    {
        (void)CompMatrixLV((MATRIX *)parent, &object->transform.sdk, &composed);
        SetRotMatrix(&composed);
        SetTransMatrix(&composed);
        model = object->model;
        if (model != NULL && (model->flags & 1u) != 0u)
        {
            level_light_model(model, callback);
            model = object->model;
            flags = model->flags;
            model->flags = (flags & 0xFFFEu) | 4u;
        }
        model = object->lod_model;
        if (model != NULL && (model->flags & 1u) != 0u)
        {
            level_light_model(model, callback);
            model = object->lod_model;
            flags = model->flags;
            model->flags = (flags & 0xFFFEu) | 4u;
        }
        child = object->child;
        if (child != NULL)
            level_prepare_object(child, &composed, callback);
        object = object->next;
    } while (object != NULL);
}

static void load_set_light(uint32 light, const uint16 *vector, uint32 color)
{
    lighting_set(light, (const sint16 *)vector, color);
}

static uint32 level_load_surfaces(const uint8 *src, uint32 bytes)
{
    TEXTURE_UPLOAD *context;
    FUNCTION_MARKER(0x00005550u, "LOAD.DLL");
    UV *point;
    uint32 grp, corner, val, rec, x, y, flags;
    TERRAIN_SURFACE *dst;
    uint16 encoded;
    const UV *table;
    uint32 uv;
    uint32 page;
    VRAM_NODE *bitmap;
    uint32 mode;
    uint32 idx;
    uint32 raw_x;
    uint32 raw_y;
    uint32 raw_flags;
    sint32 bitmap_y;
    if (src == NULL || bytes < 10222u)
        game_fatal("Truncated terrain surface table");
    for (grp = 0u; grp < 8u; ++grp)
    {
        for (corner = 0u; corner < 4u; ++corner)
        {
            point = &terrain_uv_layout[grp][corner];
            val = point->u != 0u ? (uint8)terrain_mode - 1u : 0u;
            point->u = val;
            val = point->v != 0u ? (uint8)terrain_mode - 1u : 0u;
            point->v = val;
        }
    }
    for (rec = 0u; rec < 256u; ++rec, src += 40u)
    {
        dst = terrain_surface(rec);
        memcpy(&encoded, src + 6u, sizeof(encoded));
        raw_flags = encoded;
        memcpy(&encoded, src + 2u, sizeof(encoded));
        raw_x = encoded;
        memcpy(&encoded, src + 4u, sizeof(encoded));
        raw_y = encoded;
        flags = (raw_flags >> 8u) | ((raw_flags & 255u) << 8u);
        x = (raw_x >> 8u) | ((raw_x & 255u) << 8u);
        y = (raw_y >> 8u) | ((raw_y & 255u) << 8u);
        table = terrain_uv_layout[flags & 7u];
        for (corner = 0u; corner < 4u; ++corner)
        {
            val = table[corner].u + (x & 127u);
            uv = (table[corner].v + y) << 8u;
            uv |= val;
            val = terrain_tex.uv.uv;
            dst->corner[corner].uv.uv = val + uv;
        }
        page = 0u;
        memcpy(&encoded, src, sizeof(encoded));
        if ((encoded & 0x1000u) == 0u)
        {
            context = level_tex_upload;
            bitmap = context->bitmap_rect;
            mode = context->flags;
            val = (bitmap->area.x);
            bitmap_y = bitmap->area.y;
            val += (x >> 7u) << ((mode & 3u) + 5u);
            page = GetTPage(mode, 0, val, bitmap_y);
        }
        dst->corner[3].page = page;
        dst->corner[2].page = page;
        dst->corner[1].page = page;
        dst->corner[0].page = page;
        dst->alternate = (flags >> 3u) & 1u;
        for (idx = 0u; idx < 7u; ++idx)
        {
            memcpy(&encoded, src + 8u + idx * 2u, sizeof(encoded));
            val = encoded;
            val = (val >> 8u) | ((val & 255u) << 8u);
            dst->properties[idx] = val;
        }
    }
    return 0u;
}

static sint32 load_fixed_multiply(sint32 left, uint32 right)
{
    sint32 product = left * right;
    return product / 4096;
}

static RESOURCE *read_level_resource(uint32 bytes)
{
    FUNCTION_MARKER(0x00000408u, "LOAD.DLL");
    RESOURCE *object;
    uint32 idx = 18u;
    while (idx < RESOURCE_LIBRARY_CAPACITY && resource_library[idx] != NULL)
        ++idx;
    if (idx >= RESOURCE_LIBRARY_CAPACITY)
        game_fatal("Too many level resources");
    object = resource_read_stream(bytes, 1u);
    resource_library[idx] = object;
    return object;
}

static sint32 load_sound_attenuation(uint32 len)
{
    sint32 denominator = (sint32)(len + 0x200000u) / 4096;
    sint32 numerator = ((uint32)(sint32)(sint16)audio_settings.effects_volume << 9);
    return math_divide(numerator, denominator);
}

static sint32 pos_volume_mono(const VECTOR3 *vector)
{
    FUNCTION_MARKER(0x800445B8, "SLUS_005.10");
    return (sint16)load_sound_attenuation(vector_len(vector));
}

static uint32 pos_volume_stereo(const VECTOR3 *vector)
{
    FUNCTION_MARKER(0x80044600, "SLUS_005.10");
    uint32 len = vector_len(vector);
    uint32 volume = load_sound_attenuation(len);
    sint32 shift;
    uint32 pan = 0;
    uint32 left;
    uint32 right;
    xport_gte_write_data(30u, len);
    shift = (xport_gte_read_data(31u) - 1u);
    if (shift > 12)
        shift = 12;
    if (len != 0u)
        pan = math_divide(((uint32)vector->x << (shift & 31u)), (sint32)len >> ((12u - shift) & 31u));
    left = (sint32)((4096u - pan) * volume) / 8192;
    right = (sint32)((pan + 4096u) * volume) / 8192;
    return left | (right << 16);
}

uint32 audio_pos_volume(const sint32 *pos)
{
    VECTOR3 t0, t1;
    sint32 left, right, limit;
    uint32 mono;
    FUNCTION_MARKER(0x800446DC, "SLUS_005.10");
    matrix_transform_long(&camera_view.view, pos, t0.v);
    if (video_state.split_layout == 0u)
    {
        if (audio_settings.mono == 0u)
            return pos_volume_stereo(&t0);
        left = pos_volume_mono(&t0);
        return ((uint32)left << 16) + left;
    }
    matrix_transform_long(&camera_view.saved_view[0], pos, t1.v);
    mono = audio_settings.mono;
    left = pos_volume_mono(&t0);
    right = pos_volume_mono(&t1);
    if (mono != 0)
    {
        limit = (sint16)audio_settings.effects_volume;
        if (left + right < limit)
            limit = left + right;
        return ((uint32)limit << 16) + limit;
    }
    return ((uint32)left << 16) | right;
}

void audio_play_at_point(uint32 voice, const SOUND_BANK *bank, uint32 sample, const sint32 *pos)
{
    uint32 volume;
    FUNCTION_MARKER(0x8004483C, "SLUS_005.10");
    volume = audio_pos_volume(pos);
    audio_play_voice(voice, bank, sample, volume);
}

static sint32 loop_volume_mono(const VECTOR3 *vector)
{
    sint32 delta;
    uint32 gain;
    sint32 product;
    FUNCTION_MARKER(0x80044890, "SLUS_005.10");
    delta = 0x200000 - vector_len(vector);
    if (delta < 0)
        return 0;
    gain = (sint16)audio_settings.effects_volume;
    product = (delta >> 12) * gain;
    if (product < 0)
        product += 511;
    return (sint32)((uint32)product << 7) >> 16;
}

static uint32 loop_volume_stereo(const VECTOR3 *vector)
{
    sint32 len;
    uint32 delta;
    uint32 gain;
    uint32 volume;
    uint32 pan;
    uint32 left;
    uint32 right;
    FUNCTION_MARKER(0x800448EC, "SLUS_005.10");
    len = vector_len(vector);
    if (len > 0x1FFFFF)
        return 0;
    delta = (sint32)(0x200000u - len) / 4096;
    gain = (sint16)audio_settings.effects_volume;
    volume = (sint32)(delta * gain) / 512;
    pan = len != 0 ? math_divide(((uint32)vector->x << 12), len) : 0;
    left = (sint32)((4096 - pan) * volume) / 8192;
    right = (sint32)((pan + 4096) * volume) / 8192;
    return left | (right << 16);
}

uint32 audio_loop_volume(const sint32 *pos)
{
    VECTOR3 t0, t1;
    sint32 left, right, limit;
    FUNCTION_MARKER(0x800449BCu, "SLUS_005.10");
    matrix_transform_long(&camera_view.view, pos, t0.v);
    if (video_state.split_layout == 0u)
    {
        if (audio_settings.mono == 0u)
            return loop_volume_stereo(&t0);
        left = loop_volume_mono(&t0);
        return ((uint32)left << 16) + left;
    }
    matrix_transform_long(&camera_view.saved_view[0], pos, t1.v);
    if (audio_settings.mono != 0u)
    {
        left = loop_volume_mono(&t0);
        right = loop_volume_mono(&t1);
        limit = (sint16)audio_settings.effects_volume;
        if (left + right < limit)
            limit = left + right;
        return ((uint32)limit << 16) + limit;
    }
    left = loop_volume_mono(&t0);
    right = loop_volume_mono(&t1);
    return ((uint32)left << 16) | right;
}

uint32 audio_start_voice_at_point(uint32 voice, const SOUND_BANK *bank, uint32 sample, const sint32 *point)
{
    uint32 volume;
    FUNCTION_MARKER(0x800447E8, "SLUS_005.10");
    volume = audio_pos_volume(point);
    return audio_start_voice(voice, bank, sample, volume, volume);
}

static void level_set_object_strength(OBJECT *object, RESOURCE_DATA src)
{
    LEVEL_RECORD cursor = {src.data, src.bytes};
    uint32 health;
    uint32 attributes;
    uint32 factor;
    sint32 product;
    FUNCTION_MARKER(0x00000D1Cu, "LOAD.DLL");
    health = level_rec_u32(&cursor);
    attributes = (sint32)src.bytes >= 5 ? level_rec_u32(&cursor) : health;
    if (object->kind == 5 && object->id >= 0)
    {
        factor = (((sint8)game_options.difficulty) + 2);
        product = health * factor;
        health = (product / 4);
        attributes = ((sint32)(attributes * factor) / 4);
    }
    object->health = health;
    object->attributes = attributes;
    object = object->child;
    while (object != NULL)
    {
        if (object->health == 0)
            object->health = health;
        object = object->next;
    }
}

static void level_set_light_properties(LEVEL_LIGHT *light, RESOURCE_DATA src)
{
    LEVEL_RECORD cursor = {src.data, src.bytes};
    FUNCTION_MARKER(0x00000E20u, "LOAD.DLL");
    light->color.rgbc = level_rec_u32(&cursor);
    light->min_distance = level_rec_u32(&cursor);
    light->max_distance = level_rec_u32(&cursor);
    light->inner_angle = level_rec_u16(&cursor);
    light->outer_angle = level_rec_u16(&cursor);
    light->power = level_rec_u16(&cursor);
}

static OBJECT *level_create_object(RESOURCE_DATA src)
{
    enum
    {
        HEAD_PREPARE,
        HEAD_UNUSED,
        HEAD_ACTIVATE,
        HEAD_SOURCE,
        HEAD_LIGHT
    };

    static const uint8 actions[7] = {HEAD_PREPARE, HEAD_UNUSED, HEAD_ACTIVATE, HEAD_ACTIVATE, HEAD_ACTIVATE, HEAD_SOURCE, HEAD_LIGHT};
    LEVEL_RECORD cursor = {src.data, src.bytes};
    uint32 identity, type, identifier, flags, x, y, z;
    uint32 rotation0, rotation1, rotation2, asset_idx, variant, strength;
    const OBJECT_CLASS *object_class;
    const OBJECT_HANDLER *callback;
    RESOURCE *asset;
    OBJECT *object, *child;
    OBJECT_NODE *node, *next, *prev, *created;
    uint32 action, val, frames, name_len;
    char name[64];
    FUNCTION_MARKER(0x000006F0u, "LOAD.DLL");
    if (src.bytes < 34u || src.bytes - 34u >= sizeof(name))
        game_fatal("Invalid object HEAD extent");
    identity = *level_rec_take(&cursor, 1);
    type = *level_rec_take(&cursor, 1);
    identifier = level_rec_u16(&cursor);
    flags = level_rec_u32(&cursor) & 0xFFF867FEu;
    x = level_rec_u32(&cursor);
    y = level_rec_u32(&cursor) - 0x100000u;
    z = level_rec_u32(&cursor);
    rotation0 = level_rec_u16(&cursor);
    rotation1 = level_rec_u16(&cursor);
    rotation2 = level_rec_u16(&cursor);
    asset_idx = (sint16)level_rec_u16(&cursor) + 18;
    variant = level_rec_u16(&cursor);
    strength = level_rec_u32(&cursor);
    name_len = src.bytes - 34u;
    memcpy(name, level_rec_take(&cursor, name_len), name_len);
    name[name_len] = 0;
    object_class = object_class_find(&object_main_classes, name);
    if (object_class == NULL)
        object_class = object_class_find(level_objects.classes, name);
    if (object_class == NULL)
        object_class = &object_default_class;
    if ((flags & 4u) != 0u)
    {
        val = random_next();
        if (asset_idx >= RESOURCE_LIBRARY_CAPACITY)
            game_fatal("Invalid animated object resource slot");
        asset = resource_library[asset_idx];
        if (asset == NULL || asset->animation.data == NULL || asset->animation.bytes < sizeof(frames))
            game_fatal("Animated object requires ANM data");
        memcpy(&frames, asset->animation.data, sizeof(frames));
        val *= frames;
        game_clock.anim_tick = (uint16)((sint32)val >> 15);
    }
    if (type >= sizeof(actions) / sizeof(*actions))
        return NULL;
    action = actions[type];
    if (action == HEAD_UNUSED)
        return NULL;
    if (action == HEAD_PREPARE || action == HEAD_ACTIVATE)
    {
        if (asset_idx >= RESOURCE_LIBRARY_CAPACITY)
            game_fatal("Invalid object resource slot");
        asset = resource_library[asset_idx];
        object = object_create_factory(object_class->factory, asset, variant, (flags << 1) & 8u);
    }
    else if (action == HEAD_SOURCE)
    {
        object = object_allocate(&object_base_type);
        object->handler = object_class->handler;
        object->factory = object_class->factory;
        if (asset_idx >= RESOURCE_LIBRARY_CAPACITY)
            game_fatal("Invalid source object resource slot");
        asset = resource_library[asset_idx];
        object->template_idx = variant;
        object->flags = flags;
        object->kind = type;
        object->id = identifier;
        object->state = identity;
        object->resource = asset;
    }
    else
        object = object_allocate(&level_light_type);
    if (action != HEAD_SOURCE)
    {
        object->flags = flags;
        object->kind = type;
        object->id = identifier;
        object->state = identity;
    }
    object->pos.x = x;
    object->pos.y = y;
    object->pos.z = z;
    object->rotation.x = rotation0;
    object->rotation.y = rotation1;
    object->rotation.z = rotation2;
    if (action == HEAD_LIGHT)
    {
        object->phase = random_next();
        (void)object_update_matrix(object);
        (void)object_list_add(&level_objects.lights, object);
        return object;
    }
    val = strength;
    if (action == HEAD_SOURCE && object->id >= 0)
    {
        val *= (sint8)game_options.difficulty + 2;
        if ((sint32)val < 0)
            val += 3u;
        val >>= 2;
    }
    object->attributes = val;
    object->health = val;
    if (action == HEAD_ACTIVATE)
    {
        child = object->child;
        while (child != NULL)
        {
            child->attributes = strength;
            child->health = strength;
            child = child->next;
        }
    }
    object->phase = random_next();
    if (action != HEAD_SOURCE)
        object->handler = object_class->handler;
    if (action == HEAD_SOURCE)
    {
        (void)object_update_matrix(object);
        node = object_srcs.head.next;
        next = node->next;
        while (next != NULL)
        {
            child = node->object;
            if (child->id >= (sint16)identifier)
                break;
            node = next;
            next = node->next;
        }
        if (next != NULL && node->object->id == (sint16)identifier)
        {
            child = node->object;
            while (child->next != NULL)
                child = child->next;
            child->next = object;
            object->back = child;
        }
        else
        {
            created = object_node_take(object);
            prev = node->prev;
            prev->next = created;
            node->prev = created;
            created->next = node;
            created->prev = prev;
        }
        return object;
    }
    if (action == HEAD_ACTIVATE)
    {
        if (object_activate(object) == NULL)
            return NULL;
        (void)object_prepare_lod(object);
        return object;
    }
    (void)object_update_matrix(object);
    (void)object_update_extent(object);
    callback = object->handler;
    val = object_event(callback, object, 1, NULL);
    if ((sint32)val < 0)
        return NULL;
    (void)object_prepare_lod(object);
    if ((object->flags & 8u) != 0u && object->attachment.ground == NULL)
        object_attach_standard_effect(object);
    if ((object->flags & 4u) != 0u)
        (void)object_list_add(&object_animated, object);
    if ((object->flags & 128u) != 0u)
        (void)object_list_add(&object_updating, object);
    (void)object_update_col_flags(object);
    (void)object_list_add(&level_objects.pending, object);
    return object;
}

static void level_load_objects(uint32 bytes)
{
    OBJECT *object = NULL;
    uint32 remaining = bytes, before, header[2], payload, tag;
    uint8 *chunk;
    FUNCTION_MARKER(0x00000E98u, "LOAD.DLL");
    while (remaining != 0u)
    {
        before = remaining;
        if (before < 8u)
            game_fatal("Truncated level object chunk header");
        payload = asset_read_chunk_header(header, &remaining);
        chunk = NULL;
        if (payload != 0xFFFFFFFFu)
        {
            if (payload > before - 8u)
                game_fatal("Level object chunk exceeds its form");
            chunk = malloc(payload != 0u ? payload : 4u);
            if (chunk == NULL)
                game_fatal("Cannot allocate level object chunk");
            asset_read_stream(chunk, payload);
        }
        tag = (header[0] >> 24) | ((header[0] >> 8) & 0xFF00u) | ((header[0] << 8) & 0xFF0000u) | (header[0] << 24);
        if (tag == 0x48454144u)
            object = level_create_object((RESOURCE_DATA){chunk, header[1]});
        else if (tag == 0x5354524Eu && object != NULL)
            level_set_object_strength(object, (RESOURCE_DATA){chunk, header[1]});
        else if (tag == 0x4C474854u && object != NULL)
        {
            XASSERT(object->kind == 6);
            if (object->kind != 6)
                game_fatal("LGHT record requires a level light");
            level_set_light_properties((LEVEL_LIGHT *)object, (RESOURCE_DATA){chunk, header[1]});
        }
        free(chunk);
    }
}

static void level_light_terrain_color(RGBC *dst, const MODEL_SOURCE_PRIM *prim, const SVECTOR *v0, const SVECTOR *n)
{
    FUNCTION_MARKER(0x00004C68u, "LOAD.DLL");
    VECTOR3 pos;
    TERRAIN_ZONE *zone;
    uint32 x, z, val, words[2], idx;
    memcpy(words, v0, sizeof(words));
    xport_gte_write_data(0u, words[0]);
    xport_gte_write_data(1u, words[1]);
    xport_gte_execute(0x480012u);
    for (idx = 0; idx < 3; ++idx)
        pos.v[idx] = xport_gte_read_data(25u + idx);
    x = (pos.v[0] / 65536);
    z = (pos.v[2] / 65536);
    zone = terrain_zone_at(x, z);
    val = (zone->height_light[x & 63u][z & 63u] >> 11u) << 2u;
    dst->b = val;
    dst->g = val;
    dst->r = val;
}

static uint32 load_navigation_map(const uint8 *src, uint32 bytes)
{
    FUNCTION_MARKER(0x000005E8u, "LOAD.DLL");
    navigation_load_map(src, bytes);
    return 0x80060000u;
}

static uint32 level_load_terrain_tex(const uint8 *image, uint32 bytes)
{
    TEXTURE_UPLOAD *context;
    FUNCTION_MARKER(0x0000542Cu, "LOAD.DLL");
    VRAM_NODE *pal;
    VRAM_NODE *allocation;
    uint32 idx;
    const uint8 *pix;
    uint32 val;
    uint32 r;
    uint32 g;
    uint32 b;
    sint32 width;
    PSX_RECT rect;
    uint16 colors[256u * 17u] = {0};
    tex_load_data(image, (bytes + 1u) & ~1u, &terrain_tex);
    pal = tex_pal_rect(&tex_upload_state);
    width = pal->area.w;
    level_tex_upload = &tex_upload_state;
    allocation = vram_allocate(width, 17u, 16u, 1u, width, 1u);
    rect = allocation->area;
    val = GetClut(rect.x, rect.y);
    r = level_colors.fog.r;
    g = level_colors.fog.g;
    b = level_colors.fog.b;
    terrain_render.fog_clut = val;
    SetFarColor(r, g, b);
    if (rect.w > 0 && rect.h > 0 && rect.w * (uint32)rect.h > 256u * 17u)
        abort();
    for (idx = 0u; idx < 16u; ++idx)
    {
        context = level_tex_upload;
        pal = tex_pal_rect(context);
        width = pal->area.w;
        pix = context->pal_pix;
        if (width > 256)
            abort();
        tex_shade_pal(pix, context->pal_bytes, width, colors, idx * idx * 16u);
        (void)LoadImagePSX(&rect, (uint32 *)colors);
        rect.y = (sint16)((uint16)rect.y + 1u);
    }
    return LoadImagePSX(&rect, (uint32 *)colors);
}

static uint32 level_load_colors(const uint8 *src, uint32 bytes)
{
    FUNCTION_MARKER(0x00005318u, "LOAD.DLL");
    uint32 color0[3], color1[3], low, high, last, val, result;
    if (src == NULL || ((bytes + 1u) & ~1u) < 28u)
        game_fatal("Truncated level colors");
    memcpy(&val, src, sizeof(val));
    level_colors.horizon[0].rgbc = val;
    memcpy(&val, src + 4u, sizeof(val));
    color0[0] = level_colors.horizon[0].r;
    level_colors.horizon[1].rgbc = val;
    memcpy(&val, src + 8u, sizeof(val));
    color1[0] = level_colors.horizon[1].r;
    level_colors.fog.rgbc = val;
    memcpy(&val, src + 12u, sizeof(val));
    level_colors.ambient.rgbc = val;
    memcpy(&val, src + 16u, sizeof(val));
    low = level_colors.ambient.r;
    level_colors.light[0].rgbc = val;
    memcpy(&val, src + 20u, sizeof(val));
    level_colors.light[2].rgbc = val;
    memcpy(&last, src + 24u, sizeof(last));
    color0[1] = level_colors.horizon[0].g;
    color0[2] = level_colors.horizon[0].b;
    color1[1] = level_colors.horizon[1].g;
    color1[2] = level_colors.horizon[1].b;
    high = level_colors.light[0].r;
    level_colors.fog.code = 48u;
    background_packets.horizon[0][0].rgbc.r = color0[0];
    background_packets.horizon[0][0].rgbc.g = color0[1];
    background_packets.horizon[0][0].rgbc.b = color0[2];
    background_packets.horizon[0][1].rgbc.r = color1[0];
    background_packets.horizon[0][1].rgbc.g = color1[1];
    background_packets.horizon[0][1].rgbc.b = color1[2];
    background_packets.horizon[1][0].rgbc.r = color0[0];
    background_packets.horizon[1][0].rgbc.g = color0[1];
    background_packets.horizon[1][0].rgbc.b = color0[2];
    background_packets.horizon[1][1].rgbc.r = color1[0];
    background_packets.horizon[1][1].rgbc.g = color1[1];
    background_packets.horizon[1][1].rgbc.b = color1[2];
    level_colors.light[1].rgbc = last;
    level_color_matrix.m[0][0] = (high - low) << 4u;
    high = level_colors.light[0].g;
    low = level_colors.ambient.g;
    color0[0] = level_colors.light[0].b;
    color1[0] = level_colors.ambient.b;
    result = (high - low) << 4u;
    level_color_matrix.m[1][0] = result;
    level_color_matrix.m[2][0] = (color0[0] - color1[0]) << 4u;
    return result;
}

static uint32 level_load_sun(const uint8 *src, uint32 bytes)
{
    FUNCTION_MARKER(0x00000470u, "LOAD.DLL");
    uint32 angle0, angle1, scale, trig_phase0, trig_phase1, encoded0, encoded1;
    uint32 c;
    sint32 val;
    uint16 encoded;
    if (src == NULL || ((bytes + 1u) & ~1u) < 4u)
        game_fatal("Truncated level sun");
    memcpy(&encoded, src, sizeof(encoded));
    encoded0 = encoded;
    memcpy(&encoded, src + 2u, sizeof(encoded));
    encoded1 = encoded;
    angle0 = (encoded0 >> 8u) | ((encoded0 & 255u) << 8u);
    angle1 = (encoded1 >> 8u) | ((encoded1 & 255u) << 8u);
    scale = 4096u;
    if ((sint32)bytes >= 13)
    {
        memcpy(&encoded, src + 12u, sizeof(encoded));
        encoded0 = encoded;
        scale = (encoded0 >> 8u) | ((encoded0 & 255u) << 8u);
    }
    trig_phase0 = angle0 & 4095u;
    trig_phase1 = angle1 & 4095u;
    c = (sint16)(uint16)rcos(trig_phase0);
    val = load_fixed_multiply((sint16)(uint16)rsin(trig_phase1), c);
    level_sun_dir.vx = load_fixed_multiply(val, scale);
    val = -((sint16)(uint16)rsin(trig_phase0));
    level_sun_dir.vy = load_fixed_multiply(val, scale);
    val = load_fixed_multiply((sint16)(uint16)rcos(trig_phase1), c);
    val = load_fixed_multiply(val, scale);
    level_sun_dir.vz = val;
    return val;
}

static uint32 level_load_text(const uint8 *src, uint32 bytes)
{
    char buffer[256];
    FUNCTION_MARKER(0x000003A0u, "LOAD.DLL");
    if ((sint8)match_state.mode == 0)
        return 0u;
    if (bytes >= sizeof(buffer))
    {
        GAME_DEBUG_FPRINTF(stderr, "Unsupported Load TEXT extent %u\n", bytes);
        abort();
    }
    if (bytes != 0)
        memcpy(buffer, src, bytes);
    buffer[bytes] = '\0';
    return hud_message_show_at(buffer, 0u, 16u, 144u);
}

static void level_load_parameters(const uint8 *src, uint32 bytes)
{
    FUNCTION_MARKER(0x000002ACu, "LOAD.DLL");
    LEVEL_RECORD cursor = {src, (bytes + 1u) & ~1u};
    uint32 mode, object_count, idx_count, idx, val;
    sint32 count;
    uint16 *parameters[8] = {&game_flow.level_parameters.model_scale, &game_flow.level_parameters.weapon_limit, &game_flow.level_parameters.supply_limit, &game_flow.level_parameters.health_limit, &game_flow.level_parameters.reserved[0], &game_flow.level_parameters.reserved[1], &game_flow.level_parameters.reserved[2], &game_flow.level_parameters.reserved[3]};
    XASSERT(bytes >= 10u && bytes <= 27u);
    if (bytes < 10u || bytes > 27u)
        game_fatal("Invalid level HEAD parameter extent");
    mode = level_rec_u16(&cursor);
    object_count = level_rec_u16(&cursor);
    idx_count = level_rec_u16(&cursor);
    (void)level_rec_u16(&cursor);
    (void)level_rec_u16(&cursor);
    count = (sint32)(bytes - 10u) / 2;
    for (idx = 0u; (sint32)idx < count; ++idx)
        *parameters[idx] = level_rec_u16(&cursor);
    val = (uint32)(sint32)(sint16)game_flow.level_parameters.health_limit << 1u;
    val = ((sint32)val >> (game_options.difficulty & 31u));
    game_flow.level_parameters.health_limit = val;
    (void)scene_init(mode);
    scene_allocate_storage(object_count, idx_count);
}

static void level_load_curve(const uint8 *src, uint32 bytes)
{
    FUNCTION_MARKER(0x00005060u, "LOAD.DLL");
    LEVEL_RECORD cursor = {src, (bytes + 1u) & ~1u};
    uint32 val, idx, endpoint;
    ROAD_CURVE *seg = malloc(sizeof(*seg));
    ROAD_JUNCTION *junction;
    if (seg == NULL)
        game_fatal("Cannot allocate road curve");
    if (bytes == 22u)
    {
        val = *level_rec_take(&cursor, 1);
        seg->terrain_idx = val;
        val = *level_rec_take(&cursor, 1);
        seg->kind = val;
        seg->flags = 0u;
    }
    else
    {
        val = level_rec_u16(&cursor);
        seg->terrain_idx = val;
        val = level_rec_u16(&cursor);
        seg->kind = val;
        val = level_rec_u16(&cursor);
        seg->flags = val;
    }
    val = level_rec_u16(&cursor);
    seg->endpoint[0] = road_graph_junction(val);
    val = level_rec_u16(&cursor);
    seg->endpoint[1] = road_graph_junction(val);
    val = level_rec_u32(&cursor);
    seg->tangent[0][0] = val;
    val = level_rec_u32(&cursor);
    seg->tangent[0][1] = val;
    val = level_rec_u32(&cursor);
    seg->tangent[1][0] = val;
    val = level_rec_u32(&cursor);
    seg->tangent[1][1] = val;
    for (endpoint = 0u; endpoint < 2u; ++endpoint)
    {
        junction = seg->endpoint[endpoint];
        idx = 0u;
        while (idx < junction->curve_count && junction->curves[idx] != NULL)
            ++idx;
        if (idx >= junction->curve_count)
            game_fatal("Too many road connections");
        junction->curves[idx] = seg;
    }
}

static void level_load_junction(const uint8 *src, uint32 bytes)
{
    FUNCTION_MARKER(0x00004D1Cu, "LOAD.DLL");
    LEVEL_RECORD cursor = {src, (bytes + 1u) & ~1u};
    uint32 x, z, kind, count, idx, val, shift;
    ROAD_JUNCTION *junction;
    MODEL *model;
    RESOURCE *resource;
    const SVECTOR *input;
    SVECTOR *output;
    uint32 angle, s, c, component0, component1, height, src_x, src_z, model_idx;
    MATRIX identity;
    x = level_rec_u32(&cursor);
    z = level_rec_u32(&cursor);
    kind = *level_rec_take(&cursor, 1);
    count = *level_rec_take(&cursor, 1);
    junction = calloc(1, sizeof(*junction));
    if (junction == NULL)
        game_fatal("Cannot allocate road junction");
    junction->curves = calloc(count, sizeof(*junction->curves));
    if (count != 0u && junction->curves == NULL)
        game_fatal("Cannot allocate road connections");
    junction->flags = kind;
    junction->pos.x = x;
    junction->pos.z = z;
    junction->curve_count = count;
    if ((kind & 2u) != 0u)
    {
        val = level_rec_u32(&cursor);
        junction->pos.y = val - 0x100000u;
        bytes -= 4u;
    }
    else
        junction->pos.y = terrain_height_at(x, z);

    if ((sint32)bytes >= 11)
    {
        (void)matrix_set_identity(&identity);
        SetRotMatrix(&identity);
        val = junction->pos.y;
        xport_gte_write_control(5u, x);
        xport_gte_write_control(6u, val);
        xport_gte_write_control(7u, z);
        val = level_rec_u16(&cursor);
        if (val >= RESOURCE_LIBRARY_CAPACITY - 18u)
            game_fatal("Invalid junction resource index");
        junction->resource = resource_library[val + 18u];
        val = level_rec_u16(&cursor);
        junction->model_idx = val;
        val = level_rec_u16(&cursor);
        resource = junction->resource;
        model_idx = junction->model_idx;
        junction->angle = val;
        model = model_create_from_table(resource, model_idx);
        junction->model = model;
        model->render_flags = 16u;
        model = junction->model;
        shift = 16u - model->scale;
        count = model->vertex_count;
        input = model->vertices;
        output = malloc((size_t)count * sizeof(*output));
        if (count != 0u && output == NULL)
            game_fatal("Cannot allocate junction vertices");
        junction->vertices = output;
        junction->model->vertices = output;
        idx = 0u;
        while ((sint32)idx < (sint32)junction->model->vertex_count)
        {
            angle = junction->angle & 4095u;
            src_x = input->vx;
            c = ((sint16)rcos(angle));
            component0 = c * src_x;
            s = ((sint16)rsin(angle));
            src_z = input->vz;
            component1 = s * src_z;
            output->vx = (uint32)((sint32)(component0 + component1) / 4096);
            angle = junction->angle & 4095u;
            s = ((sint16)rsin(angle));
            src_x = input->vx;
            component0 = (0u - s) * src_x;
            c = ((sint16)rcos(angle));
            src_z = input->vz;
            component1 = c * src_z;
            val = ((sint32)(component0 + component1) / 4096);
            component0 = (((sint16)(uint16)output->vx));
            output->vz = val;
            x = junction->pos.x;
            z = junction->pos.z;
            val = (((sint16)val));
            height = terrain_height_at(x + (component0 << (shift & 31u)), z + (val << (shift & 31u)));
            height -= (uint32)junction->pos.y;
            output->vy = (uint32)((sint32)height >> (shift & 31u));
            /* the GTE z registers ignore this upper halfword */
            output->pad = 0;
            ++input;
            ++output;
            ++idx;
        }
        level_light_model(junction->model, level_light_terrain_color);
        model = junction->model;
        model->flags = (model->flags & 0xFFFEu) | 4u;
    }
    else
        junction->model = NULL;
    idx = 0u;
    while (idx < road_graph.junction_count && road_graph.junctions[idx] != NULL)
        ++idx;
    if (idx >= road_graph.junction_count)
        game_fatal("Too many road junctions");
    road_graph.junctions[idx] = junction;
}

static uint32 level_load_road_material(const uint8 *src, uint32 bytes)
{
    sint32 subdiv_count;
    FUNCTION_MARKER(0x00004A94u, "LOAD.DLL");
    ROAD_MATERIAL *rec;
    LEVEL_RECORD cursor = {src, (bytes + 1u) & ~1u};
    uint32 slot = 0u;
    uint32 val;
    VRAM_NODE *allocation;
    uint32 idx;
    VRAM_NODE *pal;
    const uint8 *pix;
    uint32 r, g, b;
    sint32 road_width;
    uint32 step_units;
    uint32 width;
    PSX_RECT rect;
    uint16 colors[256] = {0};
    while (slot < road_surface.material_count && road_surface.materials[slot].width != 0u)
        ++slot;
    rec = road_surface_material(slot);
    val = level_rec_u32(&cursor);
    rec->width = val;
    val = level_rec_u32(&cursor);
    rec->step = val;
    val = level_rec_u16(&cursor);
    rec->subdiv_count = val;
    val = level_rec_u16(&cursor);
    road_width = rec->width;
    rec->flags = val;
    rec->prim_count = 0u;
    if ((rec->flags & 2u) != 0u)
    {
        rec->prims.gt = NULL;
        rec->subdiv_prims.gt = NULL;
    }
    else
    {
        rec->prims.ft = NULL;
        rec->subdiv_prims.ft = NULL;
    }
    road_width /= 256;
    step_units = (sint32)rec->step / 256;
    val = ((sint32)(road_width * step_units) / 128);
    subdiv_count = rec->subdiv_count;
    rec->near_depth = val;
    if (subdiv_count < 16)
        rec->subdiv_count = 32u;
    if ((sint32)bytes < 13)
        return 1u;
    (void)tex_load_data(cursor.data, cursor.bytes, &rec->tex);
    pal = tex_pal_rect(&tex_upload_state);
    width = pal->area.w;
    (void)vram_release_clut(rec->tex.clut);
    allocation = vram_allocate(width, 17u, 16u, 1u, width, 1u);
    rect = allocation->area;
    rect.h = 1;
    val = GetClut(rect.x, rect.y);
    rec->tex.clut = val;
    r = level_colors.fog.r;
    g = level_colors.fog.g;
    b = level_colors.fog.b;
    SetFarColor(r, g, b);
    if (rect.w > 256)
        abort();
    for (idx = 0u; idx < 16u; ++idx)
    {
        pix = tex_upload_state.pal_pix;
        tex_shade_pal(pix, tex_upload_state.pal_bytes, rect.w, colors, idx * 256u);
        (void)LoadImagePSX(&rect, (uint32 *)colors);
        rect.y = (sint16)((uint16)rect.y + 1u);
    }
    return LoadImagePSX(&rect, (uint32 *)colors);
}

static OBJECT_TREE *level_read_object_tree(LEVEL_RECORD *cursor)
{
    uint32 kind;
    OBJECT_TREE *node;
    FUNCTION_MARKER(0x00000148, "LOAD.DLL");
    kind = level_rec_u16(cursor);
    if (kind >= 3)
        return NULL;
    node = malloc(sizeof(*node));
    if (node == NULL)
        game_fatal("Cannot allocate Object tree");
    node->kind = kind;
    if (kind == 0)
        object_list_init(&node->objects);
    else
    {
        node->branch.split = level_rec_u32(cursor);
        node->branch.child[0] = level_read_object_tree(cursor);
        node->branch.child[1] = level_read_object_tree(cursor);
    }
    return node;
}

static OBJECT_TREE *level_load_object_tree(const uint8 *src, uint32 bytes)
{
    OBJECT_TREE *tree;
    LEVEL_RECORD cursor = {src, (bytes + 1u) & ~1u};
    FUNCTION_MARKER(0x000005C0, "LOAD.DLL");
    tree = level_read_object_tree(&cursor);
    object_tree = tree;
    return tree;
}

static uint32 level_load_background_tex(const uint8 *src, uint32 bytes)
{
    FUNCTION_MARKER(0x00005A18, "LOAD.DLL");
    POLY_FT4 *packet, *uv_packet;
    TIM_IMAGE image;
    uint32 val, idx, quad;
    uint32 uv, extent, y, height;
    TEXTURE *tex = &background_tex;
    tex_parse_data(&image, src, (bytes + 1u) & ~1u);
    tex_load_image(&image, tex);
    y = (image.bitmap_rect.y);
    height = (image.bitmap_rect.h);
    val = (y - height) << 4;
    background_vertices[0][2].vy = (sint16)val;
    background_vertices[0][1].vy = (sint16)val;
    background_vertices[0][0].vy = (sint16)val;
    val = (uint32)(sint32)image.bitmap_rect.y << 4;
    background_vertices[1][2].vy = (sint16)val;
    background_vertices[1][1].vy = (sint16)val;
    background_vertices[1][0].vy = (sint16)val;
    for (idx = 0; idx < 2; ++idx)
    {
        packet = background_packets.backdrop[idx];
        setPolyFT4(&packet[0]);
        setPolyFT4(&packet[1]);
        setShadeTex(&packet[0], 1);
        setShadeTex(&packet[1], 1);
        val = tex->clut;
        packet[1].p[0].attr = val;
        packet[0].p[0].attr = val;
        val = tex->page;
        packet[1].p[1].attr = val;
        packet[0].p[1].attr = val;
        for (quad = 0; quad < 2; ++quad)
        {
            uv_packet = &packet[quad];
            val = tex->uv.u;
            uv_packet->p[0].uv.u = val;
            val = tex->uv.uv;
            uv_packet->p[0].uv.v = val >> 8;
            uv = tex->uv.u;
            extent = (uint8)tex->width;
            uv_packet->p[1].uv.u = extent + uv + 255;
            val = tex->uv.uv;
            uv_packet->p[1].uv.v = val >> 8;
            val = tex->uv.u;
            uv_packet->p[2].uv.u = val;
            uv = tex->uv.uv;
            extent = (uint8)tex->height;
            uv_packet->p[2].uv.v = extent + (uv >> 8) + 255;
            uv = tex->uv.u;
            extent = (uint8)tex->width;
            uv_packet->p[3].uv.u = extent + uv + 255;
            uv = tex->uv.uv;
            extent = (uint8)tex->height;
            uv_packet->p[3].uv.v = extent + (uv >> 8) + 255;
        }
    }
    if (fallback_tex.ready == 0)
    {
        memcpy(&fallback_tex, tex, sizeof(fallback_tex));
    }
    return DrawSync(0);
}

void level_load(const char *filename, const uint8 *text, uint32 flags)
{
    uint8 *resource;
    uint32 resource_bytes, resource_offsets[4], offset;
    TIM_IMAGE loading_image;
    const OBJECT_CLASS *object_class;
    OBJECT *controller;
    char path[64], *separator;
    const char *name;
    size_t filename_len;
    DISPENV disp;
    DRAWENV draw;
    TILE progress = {0};
    uint8 *chunk;
    uint32 header[2], remaining = 0u, total, tag;
    FONT *font;
    uint32 lines, val;
    uint8 wrapped[256];
    uint16 light_vector[3];
    MATRIX level_matrix;
    sint32 difficulty;
    FUNCTION_MARKER(0x0000167Cu, "LOAD.DLL");
    terrain_restore_uv_layout();
    resource = asset_read_file("Shell\\Load.tbl", &resource_bytes);
    if (resource == NULL || resource_bytes < sizeof(resource_offsets))
        game_fatal("Invalid loading resource table");
    memcpy(resource_offsets, resource, sizeof(resource_offsets));
    for (offset = 1u; offset < 4u; ++offset)
        if (resource_offsets[offset] > resource_bytes)
            game_fatal("Invalid loading resource offset");
    match_result.win = 0u;
    object_list_init(&level_objects.pending);
    object_list_init(&level_objects.lights);
    (void)SetDefDispEnv(&disp, 0, 0, 320, 240);
    (void)SetDefDrawEnv(&draw, 0, 0, 320, 240);
    disp.screen.x = game_options.scr_x;
    disp.screen.y = game_options.scr_y;
    (void)PutDrawEnv(&draw);
    (void)PutDispEnv(&disp);
    setTile(&progress);
    setRGB0(&progress, 255, 0, 0);
    setXY0(&progress, 0, 194);
    progress.h = 12;
    tex_parse_data(&loading_image, resource + resource_offsets[3], resource_bytes - resource_offsets[3]);
    loading_image.bitmap_rect.x = 221;
    loading_image.bitmap_rect.y = 182;
    memcpy((uint8 *)loading_image.bitmap_pix - sizeof(PSX_RECT), &loading_image.bitmap_rect, 4u);
    if (gpu_load_image_span(&loading_image.bitmap_rect, loading_image.bitmap_pix, loading_image.bitmap_bytes) < 0)
        game_fatal("Invalid loading bitmap span");
    video_draw_line(0u, 185u, 219u, 185u, 0x525252u);
    video_draw_line(0u, 186u, 219u, 186u, 0x2988u);
    video_draw_line(0u, 213u, 226u, 213u, 0x2988u);
    video_draw_line(0u, 214u, 227u, 214u, 0x525252u);
    game_clock.sim_tick = 0u;
    if (filename == NULL)
    {
        GAME_DEBUG_FPRINTF(stderr, "Missing terrain filename\n");
        abort();
    }
    filename_len = strlen(filename);
    if (filename_len >= sizeof(path))
    {
        GAME_DEBUG_FPRINTF(stderr, "Terrain filename exceeds %u bytes\n", (uint32)sizeof(path));
        abort();
    }
    strcpy(path, filename);
    separator = strrchr(path, '.');
    if (separator == NULL || (size_t)(separator - path) > sizeof(path) - 5)
    {
        GAME_DEBUG_FPRINTF(stderr, "Terrain filename has no bounded DLL suffix: %s\n", filename);
        abort();
    }
    memcpy(separator, ".dll", 5u);
    level_objects.classes = object_class_table_for_level(path);
    if (level_objects.classes == NULL)
        game_fatal("Unknown native level class table");
    separator = strrchr(filename, '\\');
    name = separator != NULL ? separator + 1u : filename;
    strcpy(path, name);
    separator = strrchr(path, '.');
    if (separator == NULL)
        separator = path + strlen(path);
    *separator = '\0';
    object_class = object_class_find(&object_main_classes, path);
    if (object_class == NULL)
        object_class = object_class_find(level_objects.classes, path);
    if (object_class == NULL)
        object_class = &level_default_class;
    level_objects.handler = object_class->handler;
    controller = object_create_factory(object_class->factory, NULL, 0u, 0u);
    level_objects.controller = controller;
    controller->handler = level_objects.handler;
    if (!asset_stream_open(filename))
    {
        GAME_DEBUG_FPRINTF(stderr, "Missing terrain stream %s\n", filename);
        abort();
    }
    (void)asset_read_chunk(header, &remaining);
    total = header[1];
    remaining = total;
    if (total != 0u)
    {
        do
        {
            chunk = asset_read_chunk(header, &remaining);
            progress.w = load_divide(((total - remaining) * 218u), total);
            DrawPrimNative(&progress, sizeof(progress));
            if (chunk != 0u)
                (void)DrawSync(0);
            tag = (header[0] >> 24u) | ((header[0] >> 8u) & 0xFF00u) | ((header[0] & 0xFF00u) << 8u) | (header[0] << 24u);
            if (chunk == 0u && tag == 0x4F424A20u)
            {
                level_load_objects(header[1]);
                continue;
            }
            if (chunk == 0u && tag == 0x584F4246u)
            {
                read_level_resource(header[1]);
                continue;
            }
            if (chunk != 0u)
            {
                if (tag == 0x52454354u)
                {
                    level_area_load(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x58454E56u)
                {
                    (void)level_load_fallback_tex(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x42535020u)
                {
                    (void)level_load_object_tree(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x52534547u)
                {
                    level_load_curve(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x4A554E43u)
                {
                    level_load_junction(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x504C5458u)
                {
                    for (val = 0u; val < 16u; ++val)
                    {
                        RESOURCE *tex_object = resource_library[val];
                        if (tex_object != 0u)
                            (void)resource_cache_materials(tex_object);
                    }
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x58525450u)
                {
                    level_load_road_material(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x5842474Du)
                {
                    level_load_background_tex(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x41494D50u)
                {
                    load_navigation_map(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x5A4D4150u)
                {
                    terrain_load_map(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x5A4F4E45u)
                {
                    terrain_load_zone(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x54494E46u)
                {
                    level_load_surfaces(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x58424D50u)
                {
                    level_load_terrain_tex(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x434F4C53u)
                {
                    level_load_colors(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x53554E41u)
                {
                    level_load_sun(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x54455854u)
                {
                    level_load_text(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x48454144u)
                {
                    level_load_parameters(chunk, header[1]);
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
                if (tag == 0x584C5343u)
                {
                    if (((header[1] + 1u) & ~1u) < 4u)
                        game_fatal("Truncated loading bitmap chunk");
                    if (chunk[3] == flags)
                    {
                        font = font_create_data(resource + resource_offsets[2], resource_bytes - resource_offsets[2], 67u);
                        font->tint.r = 64u;
                        font->tint.g = 64u;
                        font->tint.b = 64u;
                        bitmap_draw_img(chunk + 4u, ((header[1] + 1u) & ~1u) - 4u, 0u, 10u, NULL, 0u);
                        val = (((sint8)match_state.arena));
                        if (val >= sizeof(load_arena_names) / sizeof(load_arena_names[0]))
                            game_fatal("Invalid loading arena index");
                        font_draw(font, load_arena_names[val], 19u, 14u);
                        (void)font_set_mode(font, 34u);
                        font->tint.r = 128u;
                        font->tint.g = 128u;
                        font->tint.b = 128u;
                        val = (((sint8)match_state.arena));
                        if (val >= sizeof(load_arena_names) / sizeof(load_arena_names[0]))
                            game_fatal("Invalid loading arena index");
                        font_draw(font, load_arena_names[val], 16u, 11u);
                        (void)font_destroy(font);
                        font = font_create_data(resource + resource_offsets[1], resource_bytes - resource_offsets[1], 1u);
                        font->tint.r = 96u;
                        font->tint.g = 96u;
                        font->tint.b = 40u;
                        lines = font_wrap_text(font, text, wrapped, 288u, sizeof(wrapped));
                        val = 64u - lines * font->line_height;
                        val = ((sint32)val / 2) + 115u;
                        font_draw(font, wrapped, 16u, val);
                        (void)font_destroy(font);
                        free(resource);
                        resource = NULL;
                    }
                    free(chunk);
                    tex_forget_src();
                    continue;
                }
            }
            if (chunk != 0u)
            {
                free(chunk);
                tex_forget_src();
            }
        } while (remaining != 0u);
    }
    (void)asset_close_stream();
    vram_destroy();
    light_vector[0] = (level_sun_dir.vx * 6144) >> 12;
    light_vector[1] = (level_sun_dir.vy * 6144) >> 12;
    light_vector[2] = (level_sun_dir.vz * 6144) >> 12;
    val = level_colors.light[0].rgbc;
    game_clock.anim_tick = (uint16)(0u);
    load_set_light(0u, light_vector, val);
    lighting_set(1u, level_load_light_dir.v, level_colors.light[1].rgbc);
    val = level_colors.light[2].rgbc;
    light_vector[0] = 0u - (uint16)level_sun_dir.vx;
    light_vector[2] = 0u - (uint16)level_sun_dir.vz;
    light_vector[1] = level_sun_dir.vy;
    load_set_light(2u, light_vector, val);
    (void)matrix_set_identity(&level_matrix);
    SetColorMatrix(&lighting.color);
    SetLightMatrix(&lighting.world);
    SetBackColor(64, 64, 64);
    {
        OBJECT_NODE *node, *next;
        uint32 count = object_list_count(&level_objects.pending), pending;
        pending = count;
        setRGB0(&progress, 0, 255, 0);
        while (level_objects.pending.tail.prev != &level_objects.pending.head)
        {
            node = level_objects.pending.head.next;
            next = node->next;
            next->prev = &level_objects.pending.head;
            level_objects.pending.head.next = next;
            level_prepare_object(node->object, &level_matrix, level_light_model_color);
            object_tree_insert(object_tree, node);
            --pending;
            progress.w = load_divide(((count - pending) * 218u), count);
            DrawPrimNative(&progress, sizeof(progress));
        }
    }
    (void)object_list_release(&level_objects.lights);
    build_road_surfaces();
    if ((sint8)match_state.mode == 0)
    {
        const CAMPAIGN_STAGE *stage;
        const CAMPAIGN_SPAWN *rec;
        uint32 count = 0u, idx = 0u, character, stage_idx;
        VEHICLE *object;
        sint32 kind;
        character = (sint8)match_state.cars[0];
        stage_idx = (sint8)match_state.campaign_stage;
        stage = campaign_stage(character, stage_idx);
        rec = stage->spawns;
        campaign_pending_spawn.kind = 0;
        do
        {
            character = (sint8)match_state.cars[0];
            stage_idx = (sint8)match_state.campaign_stage;
            stage = campaign_stage(character, stage_idx);
            if ((sint32)idx >= stage->spawn_count)
                break;
            kind = rec->kind;
            if (kind == -1)
            {
                if (level_objects.player[PLAYER_SLOT_0] == 0u)
                {
                    object = vehicle_spawn_campaign(rec);
                    level_objects.player[PLAYER_SLOT_0] = object;
                    object->rigid.object.id = kind;
                    (void)object_activate(&object->rigid.object);
                }
            }
            else if ((kind & 128u) != 0u)
            {
                campaign_pending_spawn = *rec;
            }
            else
            {
                object = vehicle_spawn_campaign(rec);
                if (object != 0u)
                {
                    object->rigid.object.state = 4u;
                    difficulty = (sint8)game_options.difficulty;
                    ++count;
                    object->rigid.object.id = count;
                    if (difficulty == 0)
                        vehicle_set_health(object, object->rigid.object.health >> 1u);
                    (void)object_activate(&object->rigid.object);
                }
            }
            ++idx;
            ++rec;
        } while ((sint32)count < 6);
    }
    if (level_objects.player[PLAYER_SLOT_0] == 0u)
    {
        level_objects.player[PLAYER_SLOT_0] = vehicle_spawn_by_id(-1);
        (void)object_activate(&level_objects.player[PLAYER_SLOT_0]->rigid.object);
    }
    if ((sint8)match_state.mode >= 3 && level_objects.player[PLAYER_SLOT_1] == 0u)
    {
        level_objects.player[PLAYER_SLOT_1] = vehicle_spawn_by_id(-2);
        (void)object_activate(&level_objects.player[PLAYER_SLOT_1]->rigid.object);
    }
    val = audio_find_voice();
    level_objects.player[PLAYER_SLOT_0]->rigid.object.voice = val;
    (void)audio_start_voice(val, resource_library[16u]->sound_bank, 0u, 0u, val << 24u);
    val = random_next();
    val *= audio_playback.music_track_count;
    (void)audio_play_music((sint32)val >> 15);
    vehicle_update_auto_target(level_objects.player[PLAYER_SLOT_0], 1u);
    level_objects.player[PLAYER_SLOT_0]->camera = follow_camera_create(&level_objects.player[PLAYER_SLOT_0]->rigid.object, 256u);
    (void)object_enable_updates(&level_objects.player[PLAYER_SLOT_0]->camera->object);
    follow_camera_place(level_objects.player[PLAYER_SLOT_0]->camera);
    difficulty = (sint8)game_options.difficulty;
    if (difficulty < 2)
    {
        val = level_objects.player[PLAYER_SLOT_0]->rigid.object.health;
        if (difficulty == 0)
            val <<= 1u;
        else
            val = (val * 3u) >> 1;
        vehicle_set_health(level_objects.player[PLAYER_SLOT_0], val);
    }
    if (level_objects.player[PLAYER_SLOT_1] != 0u)
    {
        VEHICLE *vehicle0, *vehicle1;
        vehicle_update_auto_target(level_objects.player[PLAYER_SLOT_1], 1u);
        level_objects.player[PLAYER_SLOT_1]->camera = follow_camera_create(&level_objects.player[PLAYER_SLOT_1]->rigid.object, 256u);
        (void)object_enable_updates(&level_objects.player[PLAYER_SLOT_1]->camera->object);
        follow_camera_place(level_objects.player[PLAYER_SLOT_1]->camera);
        vehicle0 = level_objects.player[PLAYER_SLOT_0];
        vehicle1 = level_objects.player[PLAYER_SLOT_1];
        object_ref_set(&vehicle0->target, &vehicle0->rigid.object, &vehicle1->rigid.object);
        object_ref_set(&vehicle1->target, &vehicle1->rigid.object, &vehicle0->rigid.object);
        val = audio_find_voice();
        level_objects.player[PLAYER_SLOT_1]->rigid.object.voice = val;
        (void)audio_start_voice(val, resource_library[17u]->sound_bank, 0u, 0u, val << 24u);
        if ((sint8)game_options.difficulty < 2)
        {
            vehicle1 = level_objects.player[PLAYER_SLOT_1];
            val = vehicle1->rigid.object.health << 1u;
            vehicle_set_health(vehicle1, val);
        }
    }
    if (resource != NULL)
        free(resource);
    match_result.event_count = 0u;
}

static uint32 swap_word_bytes(uint32 val)
{
    return (val >> 24) | ((val >> 8) & 0xFF00u) | ((val << 8) & 0xFF0000u) | (val << 24);
}

void level_prepare_resources(uint32 mask)
{
    uint32 output = 0u;
    uint8 *allocation;
    uint32 header[2], remaining = 0u;
    FUNCTION_MARKER(0x800227A4u, "SLUS_005.10");
    object_lists_reset();
    memcpy(game_flow.opponent_spawns, match_state.opponent_flags, sizeof(game_flow.opponent_spawns));
    level_areas_reset();
    level_objects.sun_lens_flare = NULL;
    memset(resource_library, 0, sizeof(resource_library));
    mask &= 0xFFFFu;
    if (mask != 0u)
    {
        (void)asset_open_stream("Common.exp");
        (void)asset_read_chunk(header, &remaining);
        remaining = header[1];
        do
        {
            allocation = asset_read_chunk(header, &remaining);
            if (allocation != 0u)
                (void)free(allocation);
            else if (swap_word_bytes(header[0]) == 0x584F4246u)
            {
                if ((mask & 1u) != 0u)
                    resource_library[output] = resource_read_stream(header[1], 0u);
                else
                    (void)asset_seek_stream(header[1], 1u);
                ++output;
                mask >>= 1;
            }
        } while (mask != 0u);
        (void)asset_close_stream();
    }
    level_objects.player[PLAYER_SLOT_1] = NULL;
    level_objects.player[PLAYER_SLOT_0] = NULL;
    level_objects.controller = NULL;
    navigation_release_map();
    level_objects.destruction_capacity = 0u;
    level_objects.destruction_progress = 0u;
    game_flow.special_effect_count = 0u;
    game_flow.pickups.health_spawned = 0u;
    game_flow.pickups.supplies = 0u;
    game_flow.pickups.weapons = 0u;
}

static uint32 level_load_fallback_tex(const uint8 *src, uint32 bytes)
{
    FUNCTION_MARKER(0x00000594, "LOAD.DLL");
    tex_load_data(src, (bytes + 1u) & ~1u, &fallback_tex);
    return 128;
}
