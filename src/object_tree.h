#ifndef OBJECT_TREE_H
#define OBJECT_TREE_H
#include "object_registry.h"

typedef struct OBJECT_TREE
{
    uint32 kind;

    union
    {
        OBJECT_LIST objects;

        struct
        {
            uint32 split;
            struct OBJECT_TREE *child[2];
        } branch;
    };
} OBJECT_TREE;

extern OBJECT_TREE *object_tree;
OBJECT *object_find_id(sint32 kind);
OBJECT *object_find_static_id(sint32 kind);

uint32 object_tree_visit(const OBJECT_TREE *tree, OBJECT_NODE_VISITOR callback, void *context);
uint32 object_send_event_everywhere(uint32 mode, const OBJECT_EVENT *event, uint32 initial_result);
uint32 object_tree_broadcast_event(uint32 mode, const OBJECT_EVENT *event);
void object_tree_release(OBJECT_TREE *tree);
OBJECT_NODE *object_tree_find_node(OBJECT_TREE *tree, const OBJECT *object);
OBJECT *object_tree_find_id(OBJECT_TREE *tree, sint32 kind, const OBJECT *excluded);
void object_tree_insert(OBJECT_TREE *tree, OBJECT_NODE *node);

void object_tree_draw_bounds(OBJECT_TREE *node, sint32 min_x, sint32 max_x, sint32 min_z, sint32 max_z);

OBJECT_NODE *object_find_static_node(const OBJECT *object);

OBJECT *object_find_static_id_except(sint32 kind, const OBJECT *excluded);
OBJECT *object_tree_find_in_area(OBJECT_TREE *tree, sint32 minimum, sint32 maximum, const sint32 *bounds);

#endif
