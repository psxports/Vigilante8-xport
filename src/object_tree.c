#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "game_text.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "game.h"
#include "object_tree.h"
#include "psx_gpu.h"

OBJECT_TREE *object_tree;

void object_tree_release(OBJECT_TREE *tree)
{
    FUNCTION_MARKER(0x80020968, "SLUS_005.10");
    if (tree == NULL)
        return;
    if (tree->kind == 0)
        (void)object_list_release(&tree->objects);
    else
    {
        object_tree_release(tree->branch.child[0]);
        object_tree_release(tree->branch.child[1]);
    }
    free(tree);
}

OBJECT_NODE *object_tree_find_node(OBJECT_TREE *tree, const OBJECT *object)
{
    OBJECT_NODE *result;
    uint32 kind;
    FUNCTION_MARKER(0x800210A4, "SLUS_005.10");
    for (;;)
    {
        kind = tree->kind;
        if (kind == 0)
            return object_list_find(&tree->objects, object);
        if (kind >= 3)
            return NULL;
        result = object_tree_find_node(tree->branch.child[0], object);
        if (result != NULL)
            return result;
        tree = tree->branch.child[1];
    }
}

OBJECT *object_tree_find_id(OBJECT_TREE *tree, sint32 kind, const OBJECT *excluded)
{
    OBJECT *result;
    uint32 type;
    FUNCTION_MARKER(0x8002111C, "SLUS_005.10");
    for (;;)
    {
        type = tree->kind;
        if (type == 0)
            return object_list_get_id(&tree->objects, kind, excluded);
        if (type >= 3)
            return NULL;
        result = object_tree_find_id(tree->branch.child[0], kind, excluded);
        if (result != NULL)
            return result;
        tree = tree->branch.child[1];
    }
}

void object_tree_insert(OBJECT_TREE *tree, OBJECT_NODE *node)
{
    OBJECT_NODE *prev;
    OBJECT *object;
    uint32 kind;
    sint32 threshold;
    sint32 coord;
    FUNCTION_MARKER(0x000001EC, "LOAD.DLL");
    kind = tree->kind;
    if (kind == 0)
    {
        prev = tree->objects.tail.prev;
        tree->objects.tail.prev = node;
        prev->next = node;
        node->prev = prev;
        node->next = &tree->objects.tail;
    }
    else if (kind == 1 || kind == 2)
    {
        object = node->object;
        coord = object->pos.v[kind == 1 ? 0 : 2];
        threshold = tree->branch.split;
        tree = tree->branch.child[threshold < coord ? 1 : 0];
        object_tree_insert(tree, node);
    }
}

static uint32 object_tree_send_event(const OBJECT_TREE *tree, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 kind, result;
    OBJECT_TREE *child;
    FUNCTION_MARKER(0x800211A4u, "SLUS_005.10");
    kind = tree->kind;
    if (kind == 0u)
        return object_list_send_event(&tree->objects, mode, event, kind);
    if (kind >= 3u)
        return 0u;
    child = tree->branch.child[0];
    result = object_tree_send_event(child, mode, event);
    if (result != 0u)
        return 1u;
    child = tree->branch.child[1];
    return object_tree_send_event(child, mode, event) != 0u;
}

uint32 object_tree_visit(const OBJECT_TREE *tree, OBJECT_NODE_VISITOR callback, void *context)
{
    uint32 kind, result;
    FUNCTION_MARKER(0x8002123C, "SLUS_005.10");
    kind = tree->kind;
    if (kind == 0)
        return object_list_visit(&tree->objects, callback, context, 0);
    if (kind >= 3)
        return 0;
    result = object_tree_visit(tree->branch.child[0], callback, context);
    if (result != 0)
        return result;
    return object_tree_visit(tree->branch.child[1], callback, context);
}

uint32 object_send_event_everywhere(uint32 mode, const OBJECT_EVENT *event, uint32 initial_result)
{
    uint32 result;
    OBJECT_TREE *tree;
    FUNCTION_MARKER(0x80021924u, "SLUS_005.10");
    result = object_list_send_event(&object_active, mode, event, initial_result);
    if (result != 0u)
        return result;
    tree = object_tree;
    return object_tree_send_event(tree, mode, event);
}

uint32 object_tree_broadcast_event(uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT_TREE *tree;
    FUNCTION_MARKER(0x8002185C, "SLUS_005.10");
    tree = object_tree;
    return object_tree_send_event(tree, mode, event);
}

OBJECT *object_find_id(sint32 kind)
{
    OBJECT *result;
    FUNCTION_MARKER(0x80021888, "SLUS_005.10");
    result = object_list_get_id(&object_active, kind, 0);
    if (result == 0)
    {
        OBJECT_TREE *tree = object_tree;
        return object_tree_find_id(tree, kind, 0);
    }
    return result;
}

OBJECT *object_find_static_id(sint32 kind)
{
    OBJECT_TREE *tree;
    FUNCTION_MARKER(0x80021808, "SLUS_005.10");
    tree = object_tree;
    return object_tree_find_id(tree, kind, 0);
}

OBJECT_NODE *object_find_static_node(const OBJECT *object)
{
    FUNCTION_MARKER(0x800217E0, "SLUS_005.10");
    return object_tree_find_node(object_tree, object);
}

void object_tree_draw_bounds(OBJECT_TREE *node, sint32 min_x, sint32 max_x, sint32 min_z, sint32 max_z)
{
    uint32 kind = node->kind;
    sint32 split;
    FUNCTION_MARKER(0x800209CC, "SLUS_005.10");
    if (kind == 0)
    {
        object_list_draw(&node->objects);
    }
    else if (kind == 1 || kind == 2)
    {
        split = node->branch.split;
        if ((kind == 1 ? min_x : min_z) < split)
            object_tree_draw_bounds(node->branch.child[0], min_x, max_x, min_z, max_z);
        if (split < (kind == 1 ? max_x : max_z))
            object_tree_draw_bounds(node->branch.child[1], min_x, max_x, min_z, max_z);
    }
}
