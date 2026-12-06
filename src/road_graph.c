#include <stdlib.h>

#include "game.h"
#include "road_graph.h"

ROAD_GRAPH road_graph;

void road_graph_allocate(uint32 count)
{
    road_graph.junction_count = count;
    road_graph.junctions = calloc(count, sizeof(*road_graph.junctions));
    if (count != 0u && road_graph.junctions == NULL)
        game_fatal("Cannot allocate road graph");
}

ROAD_JUNCTION *road_graph_junction(uint32 idx)
{
    if (idx >= road_graph.junction_count || road_graph.junctions[idx] == NULL)
        game_fatal("Invalid road junction index");
    return road_graph.junctions[idx];
}

static void road_junction_destroy(ROAD_JUNCTION *junction)
{
    uint32 idx = 0u, owner;
    ROAD_CURVE *curve;
    ROAD_JUNCTION *other;
    FUNCTION_MARKER(0x80041DA0u, "SLUS_005.10");
    while (idx < junction->curve_count)
    {
        curve = junction->curves[idx];
        owner = curve->endpoint[1] == junction;
        other = curve->endpoint[1u - owner];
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
    uint32 idx = 0u;
    while (idx < road_graph.junction_count)
    {
        road_junction_destroy(road_graph.junctions[idx]);
        ++idx;
    }
    free(road_graph.junctions);
    road_graph.junctions = NULL;
    road_graph.junction_count = 0u;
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
    uint32 flags;
    uint32 derivative_x;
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
    start_x = start->pos.x;
    pos[0] = result_x + start_x;
    result_z = curve_truncate((curve_truncate((cubic_z + quadratic_z) * parameter_word, 4096) + linear_z) * parameter_word, 256);
    start = curve->endpoint[0];
    start_z = start->pos.z;
    result_z += start_z;
    pos[2] = result_z;
    flags = curve->flags;
    if ((flags & 8) != 0)
    {
        start = curve->endpoint[0];
        result_y = start->pos.y;
    }
    else if ((flags & 1) != 0)
    {
        uint32 end_y;
        uint32 start_y;
        end = curve->endpoint[1];
        start = curve->endpoint[0];
        end_y = end->pos.y;
        start_y = start->pos.y;
        result_y = start_y + curve_truncate(parameter_word * (end_y - start_y), 4096);
    }
    else
    {
        result_y = terrain_height_at(pos[0], result_z);
    }
    pos[1] = result_y;
    derivative_x = curve_truncate(curve_truncate((cubic_x * 3 + quadratic_x * 2) * parameter_word, 4096) + linear_x, 256);
    dir->vx = derivative_x;
    derivative_z = curve_truncate(curve_truncate((cubic_z * 3 + quadratic_z * 2) * parameter_word, 4096) + linear_z, 256);
    dir->vz = derivative_z;
    return derivative_z;
}

ROAD_CURVE *road_curve_next(ROAD_CURVE *curve, uint32 *dir)
{
    uint32 idx;
    ROAD_JUNCTION *sel;
    ROAD_CURVE **entry;
    uint32 i = 0;
    sint32 count;
    FUNCTION_MARKER(0x80042698, "SLUS_005.10");
    idx = *dir;
    XASSERT(idx < 2u);
    if (idx >= 2u)
        game_fatal("Invalid curve direction");
    sel = curve->endpoint[idx];
    count = (sint16)sel->curve_count;
    if (count <= 0)
        return 0;
    entry = sel->curves;
    for (;;)
    {
        ROAD_CURVE *candidate = *entry;
        if (candidate != curve)
        {
            uint32 candidate_type = candidate->kind;
            uint32 curve_type = curve->kind;
            if (candidate_type == curve_type)
            {
                uint32 reversed = candidate->endpoint[0] == sel;
                *dir = reversed;
                return *entry;
            }
        }
        count = (sint16)sel->curve_count;
        i += 1;
        ++entry;
        if ((sint32)i >= count)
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
    uint32 positive = (sint32)upper_delta > 0 ? upper_delta : 0;
    uint32 negative = (sint32)lower_delta < 0 ? lower_delta : 0;
    return positive - negative;
}

uint32 road_curve_nearest_parameter(const ROAD_CURVE *curve, const sint32 *pos, sint32 *subcurve)
{
    uint32 control[8];
    uint32 left[8];
    uint32 right[8];
    const ROAD_JUNCTION *point;
    uint32 tangent;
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
    tangent = curve->tangent[0][0];
    control[2] = point->pos.x + tangent;
    point = curve->endpoint[0];
    tangent = curve->tangent[0][1];
    control[3] = point->pos.z + tangent;
    point = curve->endpoint[1];
    tangent = curve->tangent[1][0];
    control[4] = point->pos.x + tangent;
    point = curve->endpoint[1];
    tangent = curve->tangent[1][1];
    control[5] = point->pos.z + tangent;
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
            for (i = 0; i < 8; ++i)
                control[i] = left[i];
            upper = middle_parameter;
        }
        else
        {
            for (i = 0; i < 8; ++i)
                control[i] = right[i];
            lower = middle_parameter;
        }
    }
    for (i = 0; i < 8; ++i)
        subcurve[i] = control[i];
    return (lower + upper) / 2;
}

ROAD_CURVE *road_curve_nearest(const sint32 *pos, sint32 type)
{
    sint32 outer_count;
    uint32 outer_idx = 0;
    ROAD_JUNCTION **table;
    sint32 best_gap = 0x7FFFFFFF;
    ROAD_CURVE *best_curve = NULL;
    uint32 type_word = type;
    FUNCTION_MARKER(0x80042CDC, "SLUS_005.10");
    outer_count = road_graph.junction_count;
    if (outer_count <= 0)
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
            ROAD_JUNCTION *start = curve->endpoint[0];
            if (start == point && (type == -1 || curve->kind == type_word))
            {
                ROAD_JUNCTION *end = curve->endpoint[1];
                sint32 start_x = point->pos.x;
                sint32 start_z = point->pos.z;
                sint32 end_x = end->pos.x;
                sint32 end_z = end->pos.z;
                uint32 low_x = end_x < start_x;
                uint32 low_z = end_z < start_z;
                ROAD_JUNCTION *endpoint;
                uint32 query_x;
                uint32 query_z;
                uint32 delta;
                uint32 positive_x;
                uint32 negative_x;
                uint32 positive_z;
                uint32 negative_z;
                sint32 gap;
                endpoint = curve->endpoint[1 - low_x];
                query_x = pos[0];
                delta = query_x - endpoint->pos.x;
                positive_x = (sint32)delta > 0 ? delta : 0;
                endpoint = curve->endpoint[low_x];
                delta = query_x - endpoint->pos.x;
                negative_x = (sint32)delta < 0 ? delta : 0;
                endpoint = curve->endpoint[1 - low_z];
                query_z = pos[2];
                delta = query_z - endpoint->pos.z;
                positive_z = (sint32)delta > 0 ? delta : 0;
                endpoint = curve->endpoint[low_z];
                delta = query_z - endpoint->pos.z;
                negative_z = (sint32)delta < 0 ? delta : 0;
                gap = (positive_x - negative_x) + (positive_z - negative_z);
                if (gap < best_gap)
                {
                    best_gap = gap;
                    best_curve = curve;
                }
            }
        }
        outer_count = road_graph.junction_count;
        outer_idx += 1;
        ++table;
        if ((sint32)outer_idx >= outer_count)
            return best_curve;
    }
}
