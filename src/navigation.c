#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "navigation.h"
#include "xport_trace.h"

typedef struct NAV_SEARCH_NODE
{
    struct NAV_SEARCH_NODE *next;
    struct NAV_SEARCH_NODE *parent;
    NAV_MAP_RECORD *tree;
    uint16 x;
    uint16 z;
    uint8 quadrant;
    uint8 depth;
    uint32 estimate;
    uint32 cost;
} NAV_SEARCH_NODE;

static struct
{
    NAV_MAP_RECORD *recs;
    uint32 count;
    NAV_SEARCH_NODE nodes[1024];
    NAV_SEARCH_NODE *available;
} navigation;

#if USE_NET
NAV_MAP_VIEW navigation_map_view(void)
{
    return (NAV_MAP_VIEW){navigation.recs, navigation.count};
}
#endif

void navigation_release_map(void)
{
    free(navigation.recs);
    navigation.recs = NULL;
    navigation.count = 0;
    navigation.available = NULL;
}

void navigation_reset(void)
{
    navigation_release_map();
    memset(navigation.nodes, 0, sizeof(navigation.nodes));
}

void navigation_load_map(const uint8 *src, uint32 bytes)
{
    NAV_MAP_RECORD *recs;
    uint32 count, idx, quadrant, offset;
    XASSERT(src != NULL && bytes >= 10 && bytes % 10 == 0);
    count = bytes / 10;
    XASSERT(count <= ((size_t)-1) / sizeof(*recs));
    recs = calloc(count, sizeof(*recs));
    XASSERT(recs != NULL);
    for (idx = 0; idx < count; ++idx)
    {
        offset = idx * 10;
        recs[idx].parent_delta = src[offset] | src[offset + 1] << 8;
        for (quadrant = 0; quadrant < 4; ++quadrant)
        {
            offset = idx * 10 + 2 + quadrant * 2;
            recs[idx].entry[quadrant] = src[offset] | src[offset + 1] << 8;
        }
    }
    navigation_release_map();
    navigation.recs = recs;
    navigation.count = count;
}

static NAV_MAP_RECORD *navigation_root(void)
{
    XASSERT(navigation.recs != NULL);

    return navigation.recs;
}

static uint32 navigation_rec_idx(const NAV_MAP_RECORD *tree)
{
    uintptr begin = (uintptr)navigation.recs;
    uintptr address = (uintptr)tree;
    uintptr bytes = (uintptr)navigation.count * sizeof(*tree);
    XASSERT(((address >= begin) && (address - begin < bytes)) && ((address - begin) % sizeof(*tree) == 0));
    return (uint32)((address - begin) / sizeof(*tree));
}

static NAV_MAP_RECORD *navigation_child(NAV_MAP_RECORD *tree, uint32 delta)
{
    uint32 idx = navigation_rec_idx(tree);
    XASSERT(delta < navigation.count - idx);
    return navigation.recs + idx + delta;
}

static NAV_MAP_RECORD *navigation_parent(NAV_MAP_RECORD *tree)
{
    uint32 idx = navigation_rec_idx(tree);
    uint32 delta = tree->parent_delta;
    XASSERT(delta <= idx);

    return navigation.recs + idx - delta;
}

uint32 navigation_cell_flags(uint32 x, uint32 z)
{
    NAV_MAP_RECORD *tree = navigation_root();
    uint32 entry;
    FUNCTION_MARKER(0x800244C4, "SLUS_005.10");
    x <<= 5;
    z <<= 5;
    for (;;)
    {
        entry = tree->entry[(x >> 31 | ((sint32)z < 0 ? 2 : 0))];
        if (entry == 0 || (entry & 0x8000) != 0)
            return entry;
        tree = navigation_child(tree, entry);
        x <<= 1;
        z <<= 1;
    }
}

static uint32 navigation_fill_node(const PSX_RECT *rect, uint32 flags, NAV_MAP_RECORD *tree, uint32 x, uint32 z, sint32 size)
{
    sint32 half = size >> 1;
    uint32 split_x = x + half;
    uint32 split_z = z + half;
    uint32 entry, result;
    FUNCTION_MARKER(0x80024520, "SLUS_005.10");
    const sint32 split_x_signed = split_x;
    const sint32 split_z_signed = split_z;
    if (rect->y < split_z_signed)
    {
        if (rect->x < split_x_signed)
        {
            entry = tree->entry[0];
            if (entry == 0 || (entry & 0x8000) != 0)
                tree->entry[0] = flags;
            else
                navigation_fill_node(rect, flags, navigation_child(tree, entry), x, z, half);
        }
        if (split_x_signed < rect->x + rect->w)
        {
            entry = tree->entry[1];
            if (entry == 0 || (entry & 0x8000) != 0)
                tree->entry[1] = flags;
            else
                navigation_fill_node(rect, flags, navigation_child(tree, entry), split_x, z, half);
        }
    }
    result = split_z_signed < rect->y + rect->h;
    if (result != 0)
    {
        if (rect->x < split_x_signed)
        {
            entry = tree->entry[2];
            if (entry == 0 || (entry & 0x8000) != 0)
                tree->entry[2] = flags;
            else
                navigation_fill_node(rect, flags, navigation_child(tree, entry), x, split_z, half);
        }
        result = split_x_signed < rect->x + rect->w;
        if (result != 0)
        {
            entry = tree->entry[3];
            result = entry & 0x8000;
            if (entry == 0 || result != 0)
                tree->entry[3] = flags;
            else
                result = navigation_fill_node(rect, flags, navigation_child(tree, entry), split_x, split_z, half);
        }
    }
    return result;
}

uint32 navigation_fill_area(const PSX_RECT *rect, uint32 flags)
{
    NAV_MAP_RECORD *tree;
    FUNCTION_MARKER(0x80024718, "SLUS_005.10");
    tree = navigation_root();
    return navigation_fill_node(rect, flags, tree, 0, 0, 0x800);
}

static NAV_SEARCH_NODE *navigation_insert_open(NAV_SEARCH_NODE *head, NAV_SEARCH_NODE *node)
{
    NAV_SEARCH_NODE *prev = NULL, *cur = head;
    sint32 cost = node->estimate;
    FUNCTION_MARKER(0x80024748, "SLUS_005.10");
    while (cur != 0 && (sint32)cur->estimate < cost)
    {
        prev = cur;
        cur = cur->next;
    }
    node->next = cur;
    if (prev == 0)
        return node;
    prev->next = node;
    return head;
}

static void navigation_clear_marks(NAV_SEARCH_NODE *head)
{
    FUNCTION_MARKER(0x8002479C, "SLUS_005.10");
    while (head != 0)
    {
        uint16 *cell = &head->tree->entry[head->quadrant];
        *cell &= 0x9FFF;
        head = head->next;
    }
}

static uint32 navigation_heuristic(NAV_SEARCH_NODE *node, sint16 target_x, sint16 target_z)
{
    uint32 size = 1u << (node->depth & 31u);
    uint32 half = (sint32)(size + (size >> 31)) >> 1;
    uint32 dx = node->x + half - target_x;
    uint32 dz = node->z + half - target_z;
    FUNCTION_MARKER(0x80024CC0, "SLUS_005.10");
    return SquareRoot0(dx * dx + dz * dz) << 7;
}

static NAV_SEARCH_NODE *navigation_make_start(uint32 x, uint32 z)
{
    NAV_SEARCH_NODE *node = navigation.available;
    NAV_MAP_RECORD *tree;
    uint32 quadrant, entry, mask;
    uint32 bits_x = x << 21, bits_z = z << 21, depth = 11;
    FUNCTION_MARKER(0x800247DC, "SLUS_005.10");
    if (node == 0)
        return 0;
    navigation.available = node->next;
    tree = navigation_root();
    for (;;)
    {
        --depth;
        quadrant = bits_x >> 31 | ((sint32)bits_z < 0 ? 2 : 0);
        entry = tree->entry[quadrant];
        if (entry == 0)
            break;
        bits_x <<= 1;
        if ((entry & 0x8000) != 0)
            break;
        bits_z <<= 1;
        tree = navigation_child(tree, entry);
    }
    mask = 0xFFFFFFFF << (depth & 31);
    node->tree = tree;
    node->quadrant = quadrant;
    node->depth = depth;
    node->x = x & mask;
    node->z = z & mask;
    return node;
}

static NAV_SEARCH_NODE *navigation_make_neighbor(NAV_SEARCH_NODE *origin, uint32 x, uint32 z)
{
    NAV_SEARCH_NODE *node = navigation.available;
    NAV_MAP_RECORD *tree;
    uint32 depth, bits_x, bits_z;
    uint32 quadrant, entry, mask;
    sint32 difference;
    FUNCTION_MARKER(0x80024888, "SLUS_005.10");
    if (node == 0)
        return 0;
    navigation.available = node->next;
    depth = origin->depth;
    tree = origin->tree;
    difference = (sint32)(origin->x ^ x | origin->z ^ z) >> (depth & 31);
    difference >>= 1;
    ++depth;
    while (difference != 0)
    {
        ++depth;
        if (!tree->parent_delta)
            return 0;
        difference >>= 1;
        tree = navigation_parent(tree);
    }
    bits_x = x << (32 - depth & 31);
    bits_z = z << (32 - depth & 31);
    for (;;)
    {
        --depth;
        quadrant = bits_x >> 31 | ((sint32)bits_z < 0 ? 2 : 0);
        entry = tree->entry[quadrant];
        if (entry == 0)
            break;
        bits_x <<= 1;
        if ((entry & 0x8000) != 0)
            break;
        bits_z <<= 1;
        tree = navigation_child(tree, entry);
    }
    mask = 0xFFFFFFFF << (depth & 31);
    node->tree = tree;
    node->quadrant = quadrant;
    node->depth = depth;
    node->x = x & mask;
    node->z = z & mask;
    return node;
}

static NAV_SEARCH_NODE *navigation_neighbors(NAV_SEARCH_NODE *origin)
{
    uint16 *cell = &origin->tree->entry[origin->quadrant];
    uint32 flags = *cell;
    sint32 limit;
    uint32 next;
    NAV_SEARCH_NODE *head = NULL, *node;
    uint16 portal;
    FUNCTION_MARKER(0x80024998, "SLUS_005.10");
    if (flags == 0)
        flags = 0xF00;
    limit = origin->z + (1u << (origin->depth & 31u));
    if ((flags & 0x100) != 0)
    {
        node = navigation_make_neighbor(origin, origin->x - 1, origin->z);
        while (node != 0)
        {
            cell = &node->tree->entry[node->quadrant];
            if (*cell != 0u)
            {
                node->next = head;
                head = node;
            }
            next = node->z + (1u << (node->depth & 31u));
            if ((sint32)next >= limit)
                break;
            node = navigation_make_neighbor(node, origin->x - 1, next);
        }
    }
    if ((flags & 0x200) != 0)
    {
        node = navigation_make_neighbor(origin, origin->x + (1u << (origin->depth & 31u)), origin->z);
        while (node != 0)
        {
            cell = &node->tree->entry[node->quadrant];
            if (*cell != 0u)
            {
                node->next = head;
                head = node;
            }
            next = node->z + (1u << (node->depth & 31u));
            if ((sint32)next >= limit)
                break;
            node = navigation_make_neighbor(node, node->x, next);
        }
    }
    limit = origin->x + (1u << (origin->depth & 31u));
    if ((flags & 0x800) != 0)
    {
        node = navigation_make_neighbor(origin, origin->x, origin->z - 1);
        while (node != 0)
        {
            cell = &node->tree->entry[node->quadrant];
            if (*cell != 0u)
            {
                node->next = head;
                head = node;
            }
            next = node->x + (1u << (node->depth & 31u));
            if ((sint32)next >= limit)
                break;
            node = navigation_make_neighbor(node, next, origin->z - 1);
        }
    }
    if ((flags & 0x400) != 0)
    {
        node = navigation_make_neighbor(origin, origin->x, origin->z + (1u << (origin->depth & 31u)));
        while (node != 0)
        {
            cell = &node->tree->entry[node->quadrant];
            if (*cell != 0u)
            {
                node->next = head;
                head = node;
            }
            next = node->x + (1u << (node->depth & 31u));
            if ((sint32)next >= limit)
                break;
            node = navigation_make_neighbor(node, next, node->z);
        }
    }
    if ((flags & 0x1000) != 0)
    {
        portal = navigation_child(origin->tree, 1)->entry[origin->quadrant];
        node = navigation_make_neighbor(origin, origin->x + ((sint8)(uint8)portal), origin->z + ((sint8)(uint8)(portal >> 8)));
        if (node != NULL)
        {
            cell = &node->tree->entry[node->quadrant];
            if (*cell != 0u)
            {
                node->next = head;
                head = node;
            }
        }
    }
    return head;
}

NAV_PATH navigation_find_path(const sint32 *src, const sint32 *target)
{
    uint32 found_cost;
    NAV_SEARCH_NODE *pool = navigation.nodes, *dst, *open, *closed = NULL;
    NAV_SEARCH_NODE *cur, *node, *neighbors, *prev, *found, *parent, *saved;
    NAV_MAP_RECORD *base, *other;
    uint16 *cell;
    uint32 entry, improvement, count, size, i, tile, path_count;
    uint32 candidate_cost, match, heuristic, node_cost;
    NAV_PATH_POINT *path, *cursor;
    FUNCTION_MARKER(0x80024D30, "SLUS_005.10");
    FUNCTION_MARKER(0x80024D54, "SLUS_005.10");
    navigation.available = pool;
    for (i = 0; i < 1023; ++i)
    {
        pool->next = pool + 1;
        ++pool;
    }
    pool->next = 0;
    dst = navigation_make_start(((sint16)((uint32)target[0] >> 16)), ((sint16)((uint32)target[2] >> 16)));
    if (dst->tree->entry[dst->quadrant] == 0)
    {
        node = navigation_neighbors(dst);
        if (node == 0)
            return (NAV_PATH){0};
        saved = navigation.available;
        navigation.available = dst;
        dst->next = saved;
        dst = node;
    }
    open = navigation_make_start(((sint16)((uint32)src[0] >> 16)), ((sint16)((uint32)src[2] >> 16)));
    if (open->tree->entry[open->quadrant] == 0)
    {
        node = navigation_neighbors(open);
        if (node == 0)
            return (NAV_PATH){0};
        saved = navigation.available;
        navigation.available = open;
        open->next = saved;
        open = node;
    }
    open->cost = 0;
    open->estimate = navigation_heuristic(pool, dst->x, dst->z);
    open->next = 0;
    open->parent = 0;
    while (open != 0)
    {
        cur = open;
#if 0 // legacy time limit
        expired = range < now - started;
        if (expired && flags != 0)
            break;
        open = open->next;
        match = expired;
        if (!expired)
        {
            match = cur->tree == dst->tree;
            if (match)
                match = cur->quadrant == (uint32)dst->quadrant;
        }
#else
        open = open->next;
#endif
        if (cur->tree == dst->tree && cur->quadrant == (uint32)dst->quadrant)
        {
            tile = cur->quadrant;
            base = cur->tree;
            cell = &base->entry[tile];
            entry = *cell;
            *cell = entry & 0x9FFF;
            parent = cur->parent;
            count = 0;
            while (parent != 0)
            {
                parent = parent->parent;
                ++count;
            }
            count -= count != 0;
            path_count = count + 2;
            path = malloc(path_count * sizeof(*path));
            XASSERT(path != NULL);
            cursor = path + count;
            cursor[1].z = 0;
            cursor[1].x = 0;
            cursor->x = ((sint16)((uint32)target[0] >> 16));
            cursor->z = ((sint16)((uint32)target[2] >> 16));
            while (count != 0)
            {
                --count;
                cur = cur->parent;
                cursor = path + count;
                size = 1u << ((uint32)cur->depth & 31);
                cursor->x = cur->x + ((sint32)(size + (size >> 31)) >> 1);
                size = 1u << ((uint32)cur->depth & 31);
                cursor->z = cur->z + ((sint32)(size + (size >> 31)) >> 1);
            }
            navigation_clear_marks(open);
            navigation_clear_marks(closed);
            return (NAV_PATH){path, path_count};
        }
        neighbors = navigation_neighbors(cur);
        while (neighbors != 0)
        {
            node = neighbors;
            neighbors = neighbors->next;
            other = node->tree;
            tile = node->quadrant;
            node->cost = cur->cost + ((uint32)((uint8)node->tree->entry[node->quadrant]) << ((uint32)node->depth & 31));
            cell = &other->entry[tile];
            entry = *cell;
            prev = 0;
            if ((entry & 0x4000) != 0)
            {
                found = (entry & 0x2000) != 0 ? closed : open;
                match = other == found->tree;
                if (match)
                    match = tile == found->quadrant;
                while (!match)
                {
                    prev = found;
                    found = found->next;
                    match = node->tree == found->tree;
                    if (match)
                    {
                        match = node->quadrant == (uint32)found->quadrant;
                    }
                }
                node->next = navigation.available;
                found_cost = found->cost;
                candidate_cost = node->cost;
                navigation.available = node;
                improvement = found_cost - candidate_cost;
                if ((sint32)improvement <= 0)
                    continue;
                if (prev != 0)
                    prev->next = found->next;
                else if ((entry & 0x2000) != 0)
                    closed = found->next;
                else
                    open = found->next;
                tile = found->quadrant;
                base = found->tree;
                base->entry[tile] = entry & 0xDFFF;
                found->cost = node->cost;
                found->parent = cur;
                found->estimate -= improvement;
            }
            else
            {
                *cell = entry | 0x4000;
                heuristic = navigation_heuristic(node, dst->x, dst->z);
                node_cost = node->cost;
                found = node;
                found->parent = cur;
                found->estimate = node_cost + heuristic;
            }
            open = navigation_insert_open(open, found);
        }
        cur->next = closed;
        closed = cur;
        tile = cur->quadrant;
        base = cur->tree;
        cell = &base->entry[tile];
        entry = *cell;
        *cell = entry | 0x6000;
    }
    navigation_clear_marks(open);
    navigation_clear_marks(closed);
    return (NAV_PATH){0};
}

uint32 navigation_set_path(NAV_PATH_STATE *state, NAV_PATH path)
{
    NAV_PATH_POINT *prev = state->points;
    FUNCTION_MARKER(0x80042E78, "SLUS_005.10");
    if (prev != 0)
        free(prev);
    state->points = path.points;
    state->count = path.count;
    state->idx = 0;
    state->status = path.points != NULL;
    if (path.points != NULL)
    {
        state->target_x = path.points->x * 65536;
        state->target_z = path.points->z * 65536;
    }
    return state->status;
}

void navigation_repath(NAV_PATH_STATE *state, const sint32 *src, const sint32 *target)
{
    NAV_PATH path;
    FUNCTION_MARKER(0x80042EF0, "SLUS_005.10");
    path = navigation_find_path(src, target);
    if (navigation_set_path(state, path) == 0)
    {
        state->target_x = target[0];
        state->target_z = target[2];
    }
}

void navigation_release_path(NAV_PATH_STATE *state)
{
    NAV_PATH_POINT *path;
    FUNCTION_MARKER(0x80042F5C, "SLUS_005.10");
    path = state->points;
    if (path != 0)
    {
        free(path);
        state->points = NULL;
    }
    state->count = 0;
}

uint32 navigation_local_heading(const OBJECT *object, NAV_PATH_STATE *state, uint32 distance)
{
    sint32 delta;
    uint32 idx;
    NAV_PATH_POINT point = {0};
    const NAV_PATH_POINT *table;
    VECTOR3 vector;

    FUNCTION_MARKER(0x80042F98, "SLUS_005.10");
    delta = state->target_x - object->matrix.t[0];
    if (delta < 0)
        delta = -delta;
    const sint32 distance_signed = distance;
    if (delta < distance_signed)
    {
        delta = state->target_z - object->matrix.t[2];
        if (delta < 0)
            delta = -delta;
        if (delta < distance_signed)
        {
            if (state->status > 0)
            {
                idx = state->idx;
                table = state->points;
                idx += 1;
                state->idx = idx;
                point = table[(sint16)idx];
            }
            if (point.x != 0 || point.z != 0)
            {
                state->target_x = (uint32)(uint16)point.x << 16;
                state->target_z = (uint32)(uint16)point.z << 16;
            }
            else
            {
                state->status = -1;
            }
        }
    }
    vector.x = state->target_x - object->matrix.t[0];
    vector.y = 0;
    vector.z = state->target_z - object->matrix.t[2];
    matrix_inverse_rotate_long(&object->matrix, vector.v, vector.v);

    return (sint32)((uint32)ratan2(vector.x, vector.z) << 20) >> 20;
}

uint32 navigation_world_heading(const OBJECT *object, NAV_PATH_STATE *state, uint32 step)
{
    uint32 delta_x;
    uint32 delta_z;
    FUNCTION_MARKER(0x800430A0, "SLUS_005.10");
    delta_x = state->target_x - object->matrix.t[0];
    delta_z = state->target_z - object->matrix.t[2];
    const sint32 step_signed = step;
    if ((sint32)((sint32)delta_x < 0 ? (0 - delta_x) : delta_x) < step_signed && (sint32)((sint32)delta_z < 0 ? (0 - delta_z) : delta_z) < step_signed)
    {
        if (state->status > 0)
        {
            uint32 idx = state->idx;
            const NAV_PATH_POINT *table = state->points;
            NAV_PATH_POINT next_point;
            idx += 1;
            state->idx = idx;
            next_point = table[(sint16)idx];
            if (next_point.x != 0 || next_point.z != 0)
            {
                state->target_x = (uint32)(uint16)next_point.x << 16;
                state->target_z = (uint32)(uint16)next_point.z << 16;
            }
            else
            {
                state->status = -1;
            }
        }
        else
        {
            state->status = -1;
        }
    }
    return (sint32)((uint32)ratan2(delta_x, delta_z) << 20) >> 20;
}
