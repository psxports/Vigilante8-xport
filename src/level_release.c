#include <stdlib.h>

#include "object_lifecycle.h"
#include "game.h"

uint32 level_release(void)
{
    RESOURCE *resource, *cur, *prev;
    OBJECT_NODE *node;
    sint32 idx;
    FUNCTION_MARKER(0x80022A1C, "SLUS_005.10");
    object_destroy_tree(level_objects.sun_lens_flare);
    OBJECT *controller = level_objects.controller;
    if (controller != NULL)
        object_dispose(object_deactivate(controller));
    navigation_release_map();
    object_list_release(&object_srcs);
    object_list_release(&object_active);
    object_tree_release(object_tree);
    object_tree = NULL;
    while (object_scheduled.tail.prev != &object_scheduled.head)
    {
        node = object_scheduled.head.next;
        object_free_active(node->object);
    }
    level_areas_release();
    cur = resource_library[17u];
    prev = resource_library[16u];
    if (cur == prev)
        resource_library[17] = NULL;
    idx = 0;
    do
    {
        resource = resource_library[idx];
        if (resource != NULL)
            resource_destroy(resource);
        ++idx;
    } while (idx < RESOURCE_LIBRARY_CAPACITY);
    return tex_release(&fallback_tex);
}
