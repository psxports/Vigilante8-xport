#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "navigation.h"
#include "xport_trace.h"

struct NAV_MAP_RECORD
{
    uint16 parent_delta;
    uint16 entry[4];
};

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
    XASSERT(src != NULL && bytes >= 10u && bytes % 10u == 0u);
    if (src == NULL || bytes < 10u || bytes % 10u != 0u)
        game_fatal("Invalid navigation map extent");
    count = bytes / 10u;
    if (count > ((size_t)-1) / sizeof(*recs))
        game_fatal("Navigation map allocation overflow");
    recs = calloc(count, sizeof(*recs));
    if (recs == NULL)
        game_fatal("Cannot allocate navigation map");
    for (idx = 0; idx < count; ++idx)
    {
        offset = idx * 10u;
        recs[idx].parent_delta = src[offset] | (src[offset + 1u] << 8u);
        for (quadrant = 0; quadrant < 4; ++quadrant)
        {
            offset = idx * 10u + 2u + quadrant * 2u;
            recs[idx].entry[quadrant] = src[offset] | (src[offset + 1u] << 8u);
        }
    }
    navigation_release_map();
    navigation.recs = recs;
    navigation.count = count;
}

static NAV_MAP_RECORD *navigation_root(void)
{
    XASSERT(navigation.recs != NULL);
    if (navigation.recs == NULL)
        game_fatal("Navigation map is not loaded");
    return navigation.recs;
}

static uint32 navigation_rec_idx(const NAV_MAP_RECORD *tree)
{
    uintptr begin = (uintptr)navigation.recs;
    uintptr address = (uintptr)tree;
    uintptr bytes = (uintptr)navigation.count * sizeof(*tree);
    if (address < begin || address - begin >= bytes || (address - begin) % sizeof(*tree) != 0)
        game_fatal("Navigation record outside owned map");
    return (uint32)((address - begin) / sizeof(*tree));
}

static NAV_MAP_RECORD *navigation_child(NAV_MAP_RECORD *tree, uint32 delta)
{
    uint32 idx = navigation_rec_idx(tree);
    XASSERT(delta < navigation.count - idx);
    if (delta >= navigation.count - idx)
        game_fatal("Navigation child outside owned map");
    return navigation.recs + idx + delta;
}

static NAV_MAP_RECORD *navigation_parent(NAV_MAP_RECORD *tree)
{
    uint32 idx = navigation_rec_idx(tree);
    uint32 delta = tree->parent_delta;
    XASSERT(delta <= idx);
    if (delta > idx)
        game_fatal("Navigation parent outside owned map");
    return navigation.recs + idx - delta;
}

uint32 navigation_cell_flags(uint32 x, uint32 z)
{
    NAV_MAP_RECORD *tree = navigation_root();
    uint32 quadrant, entry;
    FUNCTION_MARKER(0x800244C4, "SLUS_005.10");
    x <<= 5;
    z <<= 5;
    for (;;)
    {
        quadrant = (x >> 31) | ((sint32)z < 0 ? 2 : 0);
        entry = tree->entry[quadrant];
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
    FUNCTION_MARKER(0x80024520u, "SLUS_005.10");
    const sint32 split_x_signed = split_x;
    const sint32 split_z_signed = split_z;
    if (rect->y < split_z_signed)
    {
        if (rect->x < split_x_signed)
        {
            entry = tree->entry[0];
            if (entry == 0u || (entry & 0x8000u) != 0u)
                tree->entry[0] = flags;
            else
                (void)navigation_fill_node(rect, flags, navigation_child(tree, entry), x, z, half);
        }
        if (split_x_signed < rect->x + rect->w)
        {
            entry = tree->entry[1];
            if (entry == 0u || (entry & 0x8000u) != 0u)
                tree->entry[1] = flags;
            else
                (void)navigation_fill_node(rect, flags, navigation_child(tree, entry), split_x, z, half);
        }
    }
    result = split_z_signed < rect->y + rect->h;
    if (result != 0u)
    {
        if (rect->x < split_x_signed)
        {
            entry = tree->entry[2];
            if (entry == 0u || (entry & 0x8000u) != 0u)
                tree->entry[2] = flags;
            else
                (void)navigation_fill_node(rect, flags, navigation_child(tree, entry), x, split_z, half);
        }
        result = split_x_signed < rect->x + rect->w;
        if (result != 0u)
        {
            entry = tree->entry[3];
            result = entry & 0x8000u;
            if (entry == 0u || result != 0u)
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
    FUNCTION_MARKER(0x80024718u, "SLUS_005.10");
    tree = navigation_root();
    return navigation_fill_node(rect, flags, tree, 0u, 0u, 0x800);
}

static NAV_SEARCH_NODE *navigation_insert_open(NAV_SEARCH_NODE *head, NAV_SEARCH_NODE *node)
{
    NAV_SEARCH_NODE *prev = NULL, *cur = head;
    sint32 cost = node->estimate;
    FUNCTION_MARKER(0x80024748u, "SLUS_005.10");
    while (cur != 0u && (sint32)cur->estimate < cost)
    {
        prev = cur;
        cur = cur->next;
    }
    node->next = cur;
    if (prev == 0u)
        return node;
    prev->next = node;
    return head;
}

static void navigation_clear_marks(NAV_SEARCH_NODE *head)
{
    FUNCTION_MARKER(0x8002479Cu, "SLUS_005.10");
    while (head != 0u)
    {
        uint16 *cell = &head->tree->entry[head->quadrant];
        *cell = *cell & 0x9FFFu;
        head = head->next;
    }
}

static uint32 navigation_heuristic(NAV_SEARCH_NODE *node, sint16 target_x, sint16 target_z)
{
    uint32 size = 1u << (node->depth & 31u);
    uint32 half = (sint32)(size + (size >> 31)) >> 1;
    uint32 dx = node->x + half - (target_x);
    uint32 dz = node->z + half - (target_z);
    FUNCTION_MARKER(0x80024CC0u, "SLUS_005.10");
    return SquareRoot0((dx * dx + dz * dz)) << 7;
}

static NAV_SEARCH_NODE *navigation_make_start(uint32 x, uint32 z)
{
    NAV_SEARCH_NODE *node = navigation.available;
    NAV_MAP_RECORD *tree;
    uint32 quadrant, entry, mask;
    uint32 bits_x = x << 21, bits_z = z << 21, depth = 11u;
    FUNCTION_MARKER(0x800247DCu, "SLUS_005.10");
    if (node == 0u)
        return 0u;
    navigation.available = node->next;
    tree = navigation_root();
    for (;;)
    {
        --depth;
        quadrant = (bits_x >> 31) | ((sint32)bits_z < 0 ? 2u : 0u);
        entry = tree->entry[quadrant];
        if (entry == 0u)
            break;
        bits_x <<= 1;
        if ((entry & 0x8000u) != 0u)
            break;
        bits_z <<= 1;
        tree = navigation_child(tree, entry);
    }
    mask = 0xFFFFFFFFu << (depth & 31u);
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
    FUNCTION_MARKER(0x80024888u, "SLUS_005.10");
    if (node == 0u)
        return 0u;
    navigation.available = node->next;
    depth = origin->depth;
    tree = origin->tree;
    difference = (sint32)((origin->x ^ x) | (origin->z ^ z)) >> (depth & 31u);
    difference >>= 1;
    ++depth;
    while (difference != 0)
    {
        ++depth;
        entry = tree->parent_delta;
        if (entry == 0u)
            return 0u;
        difference >>= 1;
        tree = navigation_parent(tree);
    }
    bits_x = x << ((32u - depth) & 31u);
    bits_z = z << ((32u - depth) & 31u);
    for (;;)
    {
        --depth;
        quadrant = (bits_x >> 31) | ((sint32)bits_z < 0 ? 2u : 0u);
        entry = tree->entry[quadrant];
        if (entry == 0u)
            break;
        bits_x <<= 1;
        if ((entry & 0x8000u) != 0u)
            break;
        bits_z <<= 1;
        tree = navigation_child(tree, entry);
    }
    mask = 0xFFFFFFFFu << (depth & 31u);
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
    FUNCTION_MARKER(0x80024998u, "SLUS_005.10");
    if (flags == 0u)
        flags = 0xF00u;
    limit = origin->z + (1u << (origin->depth & 31u));
    if ((flags & 0x100u) != 0u)
    {
        node = navigation_make_neighbor(origin, origin->x - 1u, origin->z);
        while (node != 0u)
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
            node = navigation_make_neighbor(node, origin->x - 1u, next);
        }
    }
    if ((flags & 0x200u) != 0u)
    {
        node = navigation_make_neighbor(origin, origin->x + (1u << (origin->depth & 31u)), origin->z);
        while (node != 0u)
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
    if ((flags & 0x800u) != 0u)
    {
        node = navigation_make_neighbor(origin, origin->x, origin->z - 1u);
        while (node != 0u)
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
            node = navigation_make_neighbor(node, next, origin->z - 1u);
        }
    }
    if ((flags & 0x400u) != 0u)
    {
        node = navigation_make_neighbor(origin, origin->x, origin->z + (1u << (origin->depth & 31u)));
        while (node != 0u)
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
    if ((flags & 0x1000u) != 0u)
    {
        portal = navigation_child(origin->tree, 1u)->entry[origin->quadrant];
        node = navigation_make_neighbor(origin, origin->x + (uint32)(sint32)(sint8)(uint8)portal, origin->z + (uint32)(sint32)(sint8)(uint8)(portal >> 8u));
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

NAV_PATH_POINT *navigation_find_path(const sint32 *src, const sint32 *target, uint32 range, uint32 flags)
{
    uint32 cur_cost, cur_x, cur_z, dst_quadrant, found_cost, found_quadrant, node_quadrant, tile_cost;
    uint32 started, now;
    NAV_SEARCH_NODE *pool = navigation.nodes, *dst, *open, *closed = NULL;
    NAV_SEARCH_NODE *cur, *node, *neighbors, *prev, *found, *parent, *saved;
    NAV_MAP_RECORD *base, *other, *tree0, *tree1;
    uint16 *cell;
    uint32 entry, cost, improvement, count, size, half, i, tile, exponent;
    uint32 cur_quadrant, candidate_cost, match, heuristic, node_cost;
    NAV_PATH_POINT *path, *cursor;
    sint32 x, z;
    int expired;
    FUNCTION_MARKER(0x80024D30, "SLUS_005.10");
    FUNCTION_MARKER(0x80024D54, "SLUS_005.10");
    started = game_timer_read();
    navigation.available = pool;
    for (i = 0; i < 1023; ++i)
    {
        pool->next = pool + 1;
        ++pool;
    }
    pool->next = 0;
    x = (sint16)((uint32)target[0] >> 16);
    z = (sint16)((uint32)target[2] >> 16);
    dst = navigation_make_start(x, z);
    tile = dst->quadrant;
    base = dst->tree;
    if (base->entry[tile] == 0)
    {
        node = navigation_neighbors(dst);
        if (node == 0)
            return NULL;
        saved = navigation.available;
        navigation.available = dst;
        dst->next = saved;
        dst = node;
    }
    x = (sint16)((uint32)src[0] >> 16);
    z = (sint16)((uint32)src[2] >> 16);
    open = navigation_make_start(x, z);
    tile = open->quadrant;
    base = open->tree;
    if (base->entry[tile] == 0)
    {
        node = navigation_neighbors(open);
        if (node == 0)
            return NULL;
        saved = navigation.available;
        navigation.available = open;
        open->next = saved;
        open = node;
    }
    open->cost = 0;
    x = (sint16)dst->x;
    z = (sint16)dst->z;
    heuristic = navigation_heuristic(pool, x, z);
    open->estimate = heuristic;
    open->next = 0;
    open->parent = 0;
    while (open != 0)
    {
        now = game_timer_read();
        expired = range < now - started;
        cur = open;
        if (expired && flags != 0)
            break;
        open = open->next;
        match = expired;
        if (!expired)
        {
            tree0 = cur->tree;
            tree1 = dst->tree;
            match = tree0 == tree1;
            if (match)
            {
                cur_quadrant = cur->quadrant;
                dst_quadrant = dst->quadrant;
                match = cur_quadrant == dst_quadrant;
            }
        }
        if (match)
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
            path = malloc((count + 2u) * sizeof(*path));
            if (path == NULL)
                game_fatal("Cannot allocate navigation path");
            cursor = path + count;
            cursor[1].z = 0;
            cursor[1].x = 0;
            x = (sint16)((uint32)target[0] >> 16);
            cursor->x = x;
            z = (sint16)((uint32)target[2] >> 16);
            cursor->z = z;
            while (count != 0)
            {
                --count;
                cur = cur->parent;
                cursor = path + count;
                exponent = cur->depth;
                cur_x = cur->x;
                size = 1u << (exponent & 31);
                half = (sint32)(size + (size >> 31)) >> 1;
                cursor->x = cur_x + half;
                exponent = cur->depth;
                cur_z = cur->z;
                size = 1u << (exponent & 31);
                half = (sint32)(size + (size >> 31)) >> 1;
                cursor->z = cur_z + half;
            }
            navigation_clear_marks(open);
            navigation_clear_marks(closed);
            return path;
        }
        neighbors = navigation_neighbors(cur);
        while (neighbors != 0)
        {
            node = neighbors;
            base = node->tree;
            tile = node->quadrant;
            neighbors = neighbors->next;
            exponent = node->depth;
            other = node->tree;
            tile_cost = (uint8)base->entry[tile];
            cur_cost = cur->cost;
            tile = node->quadrant;
            cost = cur_cost + (tile_cost << (exponent & 31));
            node->cost = cost;
            cell = &other->entry[tile];
            entry = *cell;
            prev = 0;
            if ((entry & 0x4000) != 0)
            {
                found = (entry & 0x2000) != 0 ? closed : open;
                tree0 = found->tree;
                match = other == tree0;
                if (match)
                    match = tile == found->quadrant;
                while (!match)
                {
                    prev = found;
                    found = found->next;
                    tree0 = node->tree;
                    tree1 = found->tree;
                    match = tree0 == tree1;
                    if (match)
                    {
                        node_quadrant = node->quadrant;
                        found_quadrant = found->quadrant;
                        match = node_quadrant == found_quadrant;
                    }
                }
                saved = navigation.available;
                node->next = saved;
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
                node_cost = node->cost;
                heuristic = found->estimate;
                found->parent = cur;
                found->cost = node_cost;
                found->estimate = heuristic - improvement;
            }
            else
            {
                *cell = entry | 0x4000;
                x = (sint16)dst->x;
                z = (sint16)dst->z;
                heuristic = navigation_heuristic(node, x, z);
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
    return NULL;
}

uint32 navigation_set_path(NAV_PATH_STATE *state, NAV_PATH_POINT *path)
{
    NAV_PATH_POINT *prev = state->points;
    FUNCTION_MARKER(0x80042E78, "SLUS_005.10");
    if (prev != 0)
        free(prev);
    state->points = path;
    state->idx = 0;
    state->status = path != NULL;
    if (path != 0)
    {
        state->target_x = (uint32)path->x << 16;
        state->target_z = (uint32)path->z << 16;
    }
    return state->status;
}

void navigation_repath(NAV_PATH_STATE *state, const sint32 *src, const sint32 *target, uint32 range, uint32 flags)
{
    NAV_PATH_POINT *path;
    uint32 result;
    FUNCTION_MARKER(0x80042EF0, "SLUS_005.10");
    path = navigation_find_path(src, target, range, flags);
    result = navigation_set_path(state, path);
    if (result == 0)
    {
        result = target[0];
        state->target_x = result;
        result = target[2];
        state->target_z = result;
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
}

uint32 navigation_local_heading(const OBJECT *object, NAV_PATH_STATE *state, uint32 distance)
{
    uint32 delta, idx, target, pos;
    NAV_PATH_POINT point = {0};
    const NAV_PATH_POINT *table;
    VECTOR3 vector;
    sint32 angle;
    FUNCTION_MARKER(0x80042F98u, "SLUS_005.10");
    target = state->target_x;
    pos = object->transform.t[0];
    delta = target - pos;
    if ((sint32)delta < 0)
        delta = -delta;
    const sint32 distance_signed = distance;
    if ((sint32)delta < distance_signed)
    {
        target = state->target_z;
        pos = object->transform.t[2];
        delta = target - pos;
        if ((sint32)delta < 0)
            delta = -delta;
        if ((sint32)delta < distance_signed)
        {
            if (state->status > 0)
            {
                idx = state->idx;
                table = state->points;
                idx += 1u;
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
    target = state->target_x;
    pos = object->transform.t[0];
    vector.v[0] = (target - pos);
    vector.v[1] = 0;
    target = state->target_z;
    pos = object->transform.t[2];
    vector.v[2] = (target - pos);
    matrix_inverse_rotate_long(&object->transform.sdk, vector.v, vector.v);
    angle = (sint32)((uint32)ratan2(vector.v[0], vector.v[2]) << 20) >> 20;
    return angle;
}

uint32 navigation_world_heading(const OBJECT *object, NAV_PATH_STATE *state, uint32 step)
{
    uint32 target_x;
    uint32 object_x;
    uint32 target_z;
    uint32 object_z;
    uint32 delta_x;
    uint32 delta_z;
    sint32 absolute_x;
    sint32 absolute_z;
    uint32 angle;
    FUNCTION_MARKER(0x800430A0, "SLUS_005.10");
    target_x = state->target_x;
    object_x = object->transform.t[0];
    target_z = state->target_z;
    object_z = object->transform.t[2];
    delta_x = target_x - object_x;
    delta_z = target_z - object_z;
    absolute_x = (sint32)delta_x < 0 ? -delta_x : delta_x;
    absolute_z = (sint32)delta_z < 0 ? -delta_z : delta_z;
    const sint32 step_signed = step;
    if (absolute_x < step_signed && absolute_z < step_signed)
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
    angle = ratan2(delta_x, delta_z);
    return (sint32)(angle << 20) >> 20;
}
