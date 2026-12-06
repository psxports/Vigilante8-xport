#include "game.h"
#include "object_registry.h"

enum
{
    OBJECT_NODE_CAPACITY = 1023
};

OBJECT_LIST object_active, object_srcs, object_updating;
OBJECT_LIST object_animated, object_scheduled, object_persistent_effects;

static OBJECT_LIST free_nodes;
static OBJECT_NODE node_pool[OBJECT_NODE_CAPACITY];

void object_list_init(OBJECT_LIST *list)
{
    list->head.next = &list->tail;
    list->head.prev = NULL;
    list->tail.next = NULL;
    list->tail.prev = &list->head;
}

void object_lists_reset(void)
{
    uint32 idx;
    OBJECT_NODE *node, *prev;
    object_list_init(&free_nodes);
    for (idx = 0; idx < OBJECT_NODE_CAPACITY; ++idx)
    {
        node = &node_pool[idx];
        prev = free_nodes.head.next;
        free_nodes.head.next = node;
        prev->prev = node;
        node->next = prev;
        node->prev = &free_nodes.head;
    }
    object_list_init(&object_srcs);
    object_list_init(&object_active);
    object_list_init(&object_animated);
    object_list_init(&object_updating);
    object_list_init(&object_scheduled);
    object_list_init(&object_persistent_effects);
}

OBJECT_NODE *object_node_take(OBJECT *object)
{
    OBJECT_NODE *node, *next;
    FUNCTION_MARKER(0x80022C54, "SLUS_005.10");
    node = free_nodes.head.next;
    XASSERT(node != &free_nodes.tail);
    if (node == &free_nodes.tail)
        game_fatal("Object registry node pool exhausted");
    next = node->next;
    next->prev = &free_nodes.head;
    free_nodes.head.next = next;
    node->object = object;
    return node;
}

void object_node_recycle(OBJECT_NODE *node)
{
    OBJECT_NODE *prev, *next, *tail;
    FUNCTION_MARKER(0x80022C78, "SLUS_005.10");
    prev = node->prev;
    next = node->next;
    next->prev = prev;
    prev->next = next;
    tail = free_nodes.tail.prev;
    free_nodes.tail.prev = node;
    tail->next = node;
    node->prev = tail;
    node->next = &free_nodes.tail;
    node->object = NULL;
}

OBJECT_NODE *object_list_add(OBJECT_LIST *list, OBJECT *object)
{
    OBJECT_NODE *node, *tail;
    FUNCTION_MARKER(0x8001FE50, "SLUS_005.10");
    node = object_node_take(object);
    tail = list->tail.prev;
    list->tail.prev = node;
    tail->next = node;
    node->prev = tail;
    node->next = &list->tail;
    return node;
}

uint32 object_list_remove(OBJECT_LIST *list, OBJECT *object)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    FUNCTION_MARKER(0x8001FE8C, "SLUS_005.10");
    while (next != NULL)
    {
        if (node->object == object)
        {
            object_node_recycle(node);
            return 1u;
        }
        node = next;
        next = node->next;
    }
    return 0u;
}

OBJECT_NODE *object_list_clear(OBJECT_LIST *list)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x8001FDE8, "SLUS_005.10");
    while (list->tail.prev != &list->head)
    {
        node = list->head.next;
        object_node_recycle(node);
    }
    return &list->head;
}

OBJECT_NODE *object_list_release(OBJECT_LIST *list)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x80020658, "SLUS_005.10");
    while (list->tail.prev != &list->head)
    {
        node = list->head.next;
        object_free_active(node->object);
        object_node_recycle(node);
    }
    return &list->head;
}

OBJECT_NODE *object_list_find(const OBJECT_LIST *list, const OBJECT *object)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    FUNCTION_MARKER(0x8001FF0C, "SLUS_005.10");
    while (next != NULL)
    {
        if (node->object == object)
            return node;
        node = next;
        next = node->next;
    }
    return NULL;
}

OBJECT_NODE *object_list_find_id(const OBJECT_LIST *list, uint32 kind, const OBJECT *excluded)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    OBJECT *object;
    FUNCTION_MARKER(0x8001FF58, "SLUS_005.10");
    while (next != NULL)
    {
        object = node->object;
        if (object != excluded && (uint32)(sint32)object->id == kind)
            return node;
        node = next;
        next = node->next;
    }
    return NULL;
}

OBJECT *object_list_get_id(const OBJECT_LIST *list, sint32 kind, const OBJECT *excluded)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x80020000, "SLUS_005.10");
    node = object_list_find_id(list, kind, excluded);
    return node != NULL ? node->object : NULL;
}

OBJECT *object_list_get_id_first(const OBJECT_LIST *list, uint32 kind)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x8001FFD4, "SLUS_005.10");
    node = object_list_find_id(list, kind, NULL);
    return node != NULL ? node->object : NULL;
}

uint32 object_list_count_eligible(const OBJECT_LIST *list, uint32 mask)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    OBJECT *object;
    uint32 count = 0, flags;
    FUNCTION_MARKER(0x80020120, "SLUS_005.10");
    while (next != NULL)
    {
        object = node->object;
        if (object->id >= 32)
        {
            flags = object->flags;
            if ((flags & mask) != 0u && (flags & 0x8002u) == 0u)
                ++count;
        }
        node = next;
        next = node->next;
    }
    return count;
}

OBJECT *object_list_nth_eligible(const OBJECT_LIST *list, uint32 mask, uint32 idx)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    OBJECT *object;
    uint32 flags;
    FUNCTION_MARKER(0x80020190, "SLUS_005.10");
    while (next != NULL)
    {
        object = node->object;
        if (object->id >= 32)
        {
            flags = object->flags;
            if ((flags & mask) != 0u && (flags & 0x8002u) == 0u && --idx == 0xFFFFFFFFu)
                return object;
        }
        node = next;
        next = node->next;
    }
    return NULL;
}

uint32 object_list_count(const OBJECT_LIST *list)
{
    OBJECT_NODE *node = list->head.next;
    uint32 count = 0;
    while (node->next != NULL)
    {
        ++count;
        node = node->next;
    }
    return count;
}

OBJECT_NODE *object_schedule(OBJECT *object, uint32 delay)
{
    OBJECT_NODE *node, *next, *pos, *prev;
    uint32 deadline, ticks;
    FUNCTION_MARKER(0x80020890, "SLUS_005.10");
    if ((object->flags & 1u) != 0u)
        (void)object_list_remove(&object_scheduled, object);
    node = object_node_take(object);
    ticks = game_clock.sim_tick;
    deadline = delay + ticks;
    object->flags |= 1u;
    node->deadline = deadline;
    pos = object_scheduled.head.next;
    next = pos->next;
    while (next != NULL && pos->deadline < deadline)
    {
        pos = next;
        next = pos->next;
    }
    prev = pos->prev;
    prev->next = node;
    pos->prev = node;
    node->next = pos;
    node->prev = prev;
    return prev;
}

void object_run_scheduled(uint32 time)
{
    OBJECT_NODE *node;
    OBJECT *object;
    const OBJECT_HANDLER *callback;
    FUNCTION_MARKER(0x80021394, "SLUS_005.10");
    while (object_scheduled.tail.prev != &object_scheduled.head)
    {
        node = object_scheduled.head.next;
        if (time < node->deadline)
            return;
        object = node->object;
        object->flags &= ~1u;
        object_node_recycle(node);
        callback = object->handler;
        if (callback != NULL)
        {
            OBJECT_EVENT event = {0};
            (void)object_event(callback, object, 2, &event);
        }
    }
}

OBJECT_NODE *object_find_registered_node(const OBJECT *object)
{
    OBJECT_NODE *node;
    FUNCTION_MARKER(0x8002179C, "SLUS_005.10");
    node = object_list_find(&object_active, object);
    return node != 0 ? node : object_tree_find_node(object_tree, object);
}

void object_run_updates(uint32 ticks)
{
    OBJECT_NODE *node = object_updating.head.next, *next = node->next;
    OBJECT *object;
    const OBJECT_HANDLER *callback;
    OBJECT_EVENT event = {0};
    FUNCTION_MARKER(0x8002131C, "SLUS_005.10");
    event.val.scalar = ticks;
    while (next != NULL)
    {
        object = node->object;
        if (object == NULL)
            break;
        callback = object->handler;
        if (callback != NULL)
            (void)object_event(callback, object, 0, &event);
        node = next;
        next = node->next;
    }
}

intptr object_list_send_event(const OBJECT_LIST *list, uint32 mode, const OBJECT_EVENT *event, intptr initial_result)
{
    OBJECT_NODE *node, *next;
    OBJECT *object;
    const OBJECT_HANDLER *callback;
    intptr result = initial_result;
    FUNCTION_MARKER(0x8002002Cu, "SLUS_005.10");
    node = list->head.next;
    next = node->next;
    while (next != 0u)
    {
        object = node->object;
        callback = object->handler;
        result = callback != NULL ? object_event(callback, object, mode, event) : 0u;
        if (result != 0u)
            break;
        node = next;
        next = next->next;
    }
    return result;
}

uint32 object_list_visit(const OBJECT_LIST *list, OBJECT_NODE_VISITOR callback, void *context, uint32 initial_result)
{
    OBJECT_NODE *node = list->head.next, *next = node->next;
    uint32 result = initial_result;
    FUNCTION_MARKER(0x800200B8, "SLUS_005.10");
    while (next != NULL)
    {
        result = callback(node, context);
        if (result != 0)
            break;
        node = next;
        next = next->next;
    }
    return result;
}
