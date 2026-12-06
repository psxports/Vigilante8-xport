#include "game.h"

OBJECT *object_find_static_id_except(sint32 kind, const OBJECT *excluded)
{
    OBJECT_TREE *tree;
    FUNCTION_MARKER(0x80021830, "SLUS_005.10");
    tree = object_tree;
    return object_tree_find_id(tree, kind, excluded);
}

uint32 object_find_effect_template(const OBJECT *object)
{
    const RESOURCE *resource;
    uint32 type;
    uint32 idx;
    const OBJECT_TEMPLATE *entry;
    FUNCTION_MARKER(0x8003FBC8, "SLUS_005.10");
    resource = object->resource;
    type = object->template_idx;
    entry = &resource->templates[type];
    idx = entry->child;
    while (idx != 0xFFFF)
    {
        uint32 code;
        entry = &resource->templates[idx];
        code = entry->model;
        if ((code >> 8) == 255 && code != 0xFFFF)
            return idx;
        idx = entry->next;
    }
    return 0;
}
